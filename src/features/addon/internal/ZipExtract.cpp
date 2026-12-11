// [0.8.0 7.6] specs/features/0.8.0-addon-code.md
#include "ZipExtract.h"
#include "Constants.h"
#include "FolderScan.h"
#include "GithubClient.h"
#include <miniz.h>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QList>
namespace kgc::addon {
namespace {
// miniz 읽기 하나를 감싸 어느 길로 끝나도 닫아요.
class ZipReader {
public:
    explicit ZipReader(const QByteArray& zip)
    {
        mz_zip_zero_struct(&archive_);
        open_ = mz_zip_reader_init_mem(&archive_, zip.constData(), static_cast<size_t>(zip.size()), 0);
    }
    ~ZipReader()
    {
        if (open_) mz_zip_reader_end(&archive_);
    }
    ZipReader(const ZipReader&) = delete;
    ZipReader& operator=(const ZipReader&) = delete;
    bool isOpen() const { return open_; }
    mz_zip_archive* archive() { return &archive_; }
private:
    mz_zip_archive archive_;
    bool open_ = false;
};

// 흘려 쓰는 파일 하나의 상태예요: 선언보다 많이 오거나 모두 합쳐 64 MiB를 넘으려 하면 멈춰요.
struct ZipSink {
    QFile* file = nullptr;
    quint64 declared = 0;
    quint64 written = 0;
    quint64* total = nullptr;
    bool overDeclared = false;
    bool overTotal = false;
    bool writeFailed = false;
};

size_t zipSinkWrite(void* opaque, mz_uint64, const void* buffer, size_t size)
{
    auto* sink = static_cast<ZipSink*>(opaque);
    if (sink->written + size > sink->declared) {
        sink->overDeclared = true;
        return 0;
    }
    if (*sink->total + size > kZipMaxTotalBytes) {
        sink->overTotal = true;
        return 0;
    }
    if (sink->file->write(static_cast<const char*>(buffer), static_cast<qint64>(size)) != static_cast<qint64>(size)) {
        sink->writeFailed = true;
        return 0;
    }
    sink->written += size;
    *sink->total += size;
    return size;
}

// 중앙 디렉터리의 항목들이에요. 이름은 길이를 먼저 받아 다시 읽어요(m_filename은 511바이트에서 잘려요).
std::optional<QList<ZipEntry>> zipEntries(mz_zip_archive* archive)
{
    QList<ZipEntry> entries;
    const mz_uint count = mz_zip_reader_get_num_files(archive);
    for (mz_uint i = 0; i < count; ++i) {
        mz_zip_archive_file_stat stat;
        if (!mz_zip_reader_file_stat(archive, i, &stat)) return std::nullopt;
        const mz_uint length = mz_zip_reader_get_filename(archive, i, nullptr, 0);
        QByteArray name(static_cast<qsizetype>(length), '\0');
        mz_zip_reader_get_filename(archive, i, name.data(), length);
        name.chop(1);
        entries.append(ZipEntry{name, stat.m_version_made_by, stat.m_external_attr, stat.m_method, stat.m_is_encrypted != 0,
                                stat.m_uncomp_size});
    }
    return entries;
}

QByteArray writtenHead(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.read(kQmldirMaxBytes + 1) : QByteArray();
}

// 파일 하나를 새 파일로만 열어 흘려 써요. 어긴 것이 있으면 outcome에 두고 거짓이에요.
bool extractOne(mz_zip_archive* archive, const ZipFile& entry, const QDir& staging, quint64& total, ZipOutcome& outcome)
{
    const QString target = staging.filePath(entry.path);
    if (!QDir().mkpath(QFileInfo(target).absolutePath())) {
        outcome.writeFailed = target;
        return false;
    }
    QFile file(target);
    // 있는 파일·링크를 거쳐 쓰지 않으려고 새 파일로만 열어요.
    if (!file.open(QIODevice::WriteOnly | QIODevice::NewOnly | QIODevice::Unbuffered)) {
        const QFileInfo existing(target);
        // 대소문자 접기가 놓친 같은 이름(NTFS만의 짝 따위)이에요.
        if (existing.exists() || existing.isSymLink()) outcome.fault = ZipFault{ZipRule::Duplicate, entry.path};
        else outcome.writeFailed = target;
        return false;
    }
    ZipSink sink{&file, entry.size, 0, &total};
    const bool done = mz_zip_reader_extract_to_callback(archive, static_cast<mz_uint>(entry.index), zipSinkWrite, &sink, 0);
    file.close();
    if (sink.overDeclared) outcome.fault = ZipFault{ZipRule::SizeMismatch, entry.path};
    else if (sink.overTotal) outcome.fault = ZipFault{ZipRule::TotalTooLarge, QString()};
    else if (sink.writeFailed) outcome.writeFailed = target;
    // 선언보다 짧게 끝난 항목은 miniz도 실패를 돌리지만(UNEXPECTED_DECOMPRESSED_SIZE) 크기 어긋남으로 알려요.
    else if (sink.written != entry.size) outcome.fault = ZipFault{ZipRule::SizeMismatch, entry.path};
    else if (!done) outcome.fault = ZipFault{ZipRule::Crc, entry.path};
    else if (entry.path.section(u'/', -1).compare(QStringLiteral("qmldir"), Qt::CaseInsensitive) == 0
             && qmldirHasPlugin(writtenHead(target)))
        outcome.fault = ZipFault{ZipRule::Native, entry.path};
    return !outcome.fault && outcome.writeFailed.isEmpty();
}

// 계획대로 폴더를 만들고 파일을 차례로 풀어요(파일 앞마다 cancel을 봐요).
void extractPlan(mz_zip_archive* archive, const ZipPlan& plan, const QDir& staging, const std::atomic<bool>& cancel,
                 const std::function<void(int done, int total)>& progress, ZipOutcome& outcome)
{
    for (const QString& folder : plan.folders) {
        if (!staging.mkpath(folder)) {
            outcome.writeFailed = staging.filePath(folder);
            return;
        }
    }
    quint64 total = 0;
    const int count = static_cast<int>(plan.files.size());
    for (int i = 0; i < count; ++i) {
        if (cancel.load()) {
            outcome.cancelled = true;
            return;
        }
        if (!extractOne(archive, plan.files.at(i), staging, total, outcome)) return;
        if (progress) progress(i + 1, count);
    }
}
}

ZipOutcome extractZip(const QByteArray& zip, const QString& stagingDir, const std::atomic<bool>& cancel,
                      const std::function<void(int done, int total)>& progress)
{
    ZipOutcome outcome;
    outcome.commit = parseSha(zipComment(zip)).value_or(QString()).toLatin1();
    ZipReader reader(zip);
    const auto entries = reader.isOpen() ? zipEntries(reader.archive()) : std::nullopt;
    if (!entries) {
        outcome.fault = ZipFault{ZipRule::Crc, QStringLiteral("archive")};
        return outcome;
    }
    const auto plan = planZip(*entries);
    if (!plan) {
        outcome.fault = plan.error();
        return outcome;
    }
    const QDir staging(stagingDir);
    if (!QDir().mkpath(stagingDir)) {
        outcome.writeFailed = stagingDir;
        return outcome;
    }
    extractPlan(reader.archive(), *plan, staging, cancel, progress, outcome);
    // 커밋은 규칙과 풀기를 모두 본 뒤에 봐요: 주석 없는 위험한 zip은 그 규칙으로 보고돼요.
    if (!outcome.fault && outcome.writeFailed.isEmpty() && !outcome.cancelled && outcome.commit.isEmpty())
        outcome.fault = ZipFault{ZipRule::NoCommit, QString()};
    return outcome;
}
}
