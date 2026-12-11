// [0.8.0 7.8] specs/features/0.8.0-addon-code.md
#include "InstallJournal.h"
#include "Constants.h"
#include "Events.h"
#include "Manifest.h"
#include "PluginOrder.h"
#include "RecordFile.h"
#include "SourceRecord.h"
#include <kgc/addon/Errors.h>
#include <kgc/addon/ModuleId.h>
#include <kgc/app/log/Log.h>
#include <kgc/app/scheduler/Timeout.h>
#include <kgc/app/util/Files.h>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <utility>
namespace kgc::addon {
namespace {
using kgc::app::errors::Result;
const QString kJournalFile = QStringLiteral("journal.json");
constexpr auto kSwapTreeFilter = QDir::AllEntries | QDir::System | QDir::Hidden | QDir::NoDotAndDotDot;

bool swapStaged(JournalOp op) { return op == JournalOp::Install || op == JournalOp::Update; }

// L·S·P·R·T와 T 안의 세 자리, journal.json의 경로예요.
struct SwapPaths { QString live, staging, previous, records, trash, trashLive, trashPrevious, trashRecords, journal; };

SwapPaths swapPaths(const QString& pluginsDir, const QString& recordsDir, const Journal& journal)
{
    const QDir plugins(pluginsDir);
    const QDir records(recordsDir);
    const QString trash = records.filePath(journal.trash);
    return {plugins.filePath(journal.id), records.filePath(journal.staging), records.filePath(journal.id + QStringLiteral("/previous")),
            records.filePath(journal.id), trash, trash + QStringLiteral("/live"), trash + QStringLiteral("/previous"),
            trash + QStringLiteral("/records"), records.filePath(kJournalFile)};
}

// 깨진 링크도 그 자리에 있는 것이에요.
bool swapPresent(const QString& path)
{
    const QFileInfo info(path);
    return info.exists() || info.isSymLink();
}

bool plainFolder(const QString& path)
{
    const QFileInfo info(path);
    return info.isDir() && !info.isSymLink() && !info.isJunction() && !info.isShortcut();
}

std::pair<QString, QString> moveEnds(SwapMove move, const SwapPaths& p)
{
    switch (move) {
    case SwapMove::StagingToLive: return {p.staging, p.live};
    case SwapMove::LiveToPrevious: return {p.live, p.previous};
    case SwapMove::PreviousToLive: return {p.previous, p.live};
    case SwapMove::LiveToTrash: return {p.live, p.trashLive};
    case SwapMove::PreviousToTrash: return {p.previous, p.trashPrevious};
    case SwapMove::TrashLiveToLive: return {p.trashLive, p.live};
    case SwapMove::TrashPreviousToPrevious: return {p.trashPrevious, p.previous};
    case SwapMove::RecordsToTrash: return {p.records, p.trashRecords};
    }
    return {};
}

QByteArray swapFileBytes(const QString& path, qint64 limit = -1)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return {};
    return limit < 0 ? file.readAll() : file.read(limit);
}

SwapFacts swapFacts(const Journal& journal, const SwapPaths& paths)
{
    SwapFacts facts;
    facts.live = swapPresent(paths.live);
    facts.staging = swapStaged(journal.op) && QFileInfo(paths.staging).isDir();
    facts.previous = QFileInfo(paths.previous).isDir();
    facts.trashLive = swapPresent(paths.trashLive);
    facts.trashPrevious = swapPresent(paths.trashPrevious);
    facts.trashRecords = swapPresent(paths.trashRecords);
    // 기록 폴더 R은 플러그인 id 규칙(§6.2)에 맞는 이름일 때만 그 플러그인의 것이에요(order.json 같은 기록 파일이 아님).
    facts.records = pluginIdAllowed(journal.id) && plainFolder(paths.records);
    if (swapStaged(journal.op)) {
        const auto manifest = parseManifest(swapFileBytes(paths.live + QStringLiteral("/plugin.json"), kManifestMaxBytes + 1));
        facts.liveMatches = manifest && manifest->id == journal.id
            && manifest->version == journal.source.value(QStringLiteral("pluginVersion")).toString();
    }
    return facts;
}

bool removeIfPresent(const QString& path) { return !QFile::exists(path) || QFile::remove(path); }

// 업데이트의 기록: previous.json(계획대로), 그다음 source.json = journal.source. 두 번 해도 같아요.
bool writeUpdateRecords(const Journal& journal, const QString& records, PreviousRecord previous)
{
    const QByteArray fresh = QJsonDocument(journal.source).toJson(QJsonDocument::Compact);
    const auto now = parseSource(swapFileBytes(records + QStringLiteral("/source.json")));
    const auto wanted = parseSource(fresh);
    // source.json이 이미 새 것(커밋·ref·설치 시각이 같음)이면 previous.json은 앞서 썼으니 다시 쓰지 않아요.
    const bool done = now && wanted && now->commit == wanted->commit && now->ref == wanted->ref
        && now->installedAt == wanted->installedAt;
    const QString previousPath = records + QStringLiteral("/previous.json");
    if (!done && previous == PreviousRecord::Write) {
        if (now) {
            SourceRecord kept = *now;
            kept.keptAt = QDateTime::currentDateTime();
            if (!kgc::app::util::writeWhole(previousPath, writeSource(kept))) return false;
        } else if (!removeIfPresent(previousPath)) {
            return false;
        }
    }
    if (!done && previous == PreviousRecord::Remove && !removeIfPresent(previousPath)) return false;
    return kgc::app::util::writeWhole(records + QStringLiteral("/source.json"), fresh);
}

// 설치·업데이트·되돌리기의 기록 쓰기예요(§7.8 표의 "기록").
bool writeSwapRecords(const Journal& journal, const SwapPaths& paths, PreviousRecord previous)
{
    if (!QDir().mkpath(paths.records)) return false;
    const QString sourcePath = paths.records + QStringLiteral("/source.json");
    if (journal.op == JournalOp::Install)
        return kgc::app::util::writeWhole(sourcePath, QJsonDocument(journal.source).toJson(QJsonDocument::Compact));
    if (journal.op == JournalOp::Update) return writeUpdateRecords(journal, paths.records, previous);
    // 되돌리기: previous.json이 없으면 이미 한 것이에요.
    const QString previousPath = paths.records + QStringLiteral("/previous.json");
    if (!QFile::exists(previousPath)) return true;
    QJsonObject kept = QJsonDocument::fromJson(swapFileBytes(previousPath)).object();
    kept.remove(QStringLiteral("keptAt"));
    return kgc::app::util::writeWhole(sourcePath, QJsonDocument(kept).toJson(QJsonDocument::Compact))
        && QFile::remove(previousPath);
}

// 지우기의 기록: order.json에서 그 이름을 차례·끄기 둘 다에서 빼요(§6.1의 판 규칙대로).
bool forgetInOrder(const QString& recordsDir, const QString& id)
{
    const QString path = QDir(recordsDir).filePath(QStringLiteral("order.json"));
    QFile file(path);
    QByteArray bytes;
    RecordVersion found = RecordVersion::Readable;
    if (file.exists()) {
        found = file.open(QIODevice::ReadOnly) ? recordVersion(bytes = file.readAll()) : RecordVersion::Unreadable;
        file.close();
    }
    if (found != RecordVersion::Readable) {
        KGC_LOG_WARN(kCategory, AddonEvent::RecordFailed, "Plugin record failed: %1, %2", QStringLiteral("order.json"),
                     found == RecordVersion::Newer ? QStringLiteral("newer") : QStringLiteral("unreadable"));
    }
    // 새 판의 기록은 새 앱이 다뤄요: 쓰지 않고 된 것으로 봐요(폴더가 없는 이름은 목록에 보이지 않아요).
    if (found == RecordVersion::Newer) return true;
    OrderRecord order = found == RecordVersion::Readable ? parseOrder(bytes) : OrderRecord{};
    order.order = forget(order.order, id);
    order.off = forget(order.off, id);
    return writeRecord(path, writeOrder(order), found);
}

// 아무것도 옮기기 전에 L을 봐요: 설치는 L이 없어야, 업데이트·되돌리기는 L이 보통 폴더여야, 지우기는 L이 있어야 해요.
std::optional<AddonError> liveRefusal(JournalOp op, const QString& live)
{
    switch (op) {
    case JournalOp::Install: return swapPresent(live) ? std::optional(AddonError::AlreadyInstalled) : std::nullopt;
    case JournalOp::Update:
    case JournalOp::Rollback: return plainFolder(live) ? std::nullopt : std::optional(AddonError::SwapFailed);
    case JournalOp::Remove: return swapPresent(live) ? std::nullopt : std::optional(AddonError::SwapFailed);
    }
    return std::nullopt;
}

// 읽을 수 없는 journal.json은 비켜 두고, 새 판의 것은 지우지도 고치지도 않아요.
void setAsideJournal(const QString& path, JournalRead read)
{
    if (read == JournalRead::Corrupt) {
        const QString kept = path + QStringLiteral(".unreadable");
        QFile::remove(kept);
        QFile::rename(path, kept);
    }
    KGC_LOG_WARN(kCategory, AddonEvent::RecordFailed, "Plugin record failed: %1, %2", kJournalFile,
                 read == JournalRead::Newer ? QStringLiteral("newer") : QStringLiteral("unreadable"));
}
}

InstallJournal::InstallJournal(QString pluginsDir, QString recordsDir, QObject* parent)
    : QObject(parent), pluginsDir_(std::move(pluginsDir)), recordsDir_(std::move(recordsDir)),
      retry_(new kgc::app::scheduler::Timeout(QStringLiteral("addonRenameRetry"), this))
{
    connect(retry_, &kgc::app::scheduler::Timeout::expired, this, &InstallJournal::advance);
}

void InstallJournal::setTestHooks(std::function<void(JournalStep step)> afterStep, std::function<void(int failedTry)> beforeRetry)
{
    afterStep_ = std::move(afterStep);
    beforeRetry_ = std::move(beforeRetry);
}

bool InstallJournal::pending() const { return QFileInfo::exists(QDir(recordsDir_).filePath(kJournalFile)); }

void InstallJournal::clean()
{
    const QDir records(recordsDir_);
    for (const QString& name : {QStringLiteral(".staging"), QStringLiteral(".download"), QStringLiteral(".trash")}) {
        const QString folder = records.filePath(name);
        // 그 폴더 자체가 링크면 가리키는 곳을 비우지 않아요.
        if (!plainFolder(folder)) continue;
        for (const QFileInfo& entry : QDir(folder).entryInfoList(kSwapTreeFilter)) removeTree(entry.filePath());
    }
}

void InstallJournal::run(Journal journal, std::function<void(Result<void> result)> done)
{
    journal_ = std::move(journal);
    done_ = std::move(done);
    active_ = true;
    // recover()가 읽지 못할 journal(빈 id, 모양이 틀린 staging·trash)로는 옮기지 않아요: 빈 경로는 plugins/·plugin-records/ 자체가 돼요.
    if (!parseJournal(writeJournal(journal_))) {
        finishRun(std::unexpected(make(AddonError::RecordFailed)));
        return;
    }
    const SwapPaths paths = swapPaths(pluginsDir_, recordsDir_, journal_);
    if (const auto refused = liveRefusal(journal_.op, paths.live)) {
        finishRun(std::unexpected(make(*refused)));
        return;
    }
    // T와 begin을 쓰지 못하면 아무것도 옮기지 않아요(만든 빈 T는 치워요).
    const bool trashMade = QDir().mkpath(paths.trash);
    journal_.step = JournalStep::Begin;
    const bool begun = trashMade && kgc::app::util::writeWhole(paths.journal, writeJournal(journal_));
    if (trashMade && afterStep_) afterStep_(JournalStep::Begin);
    if (!begun) {
        if (trashMade) QDir().rmdir(paths.trash);
        finishRun(std::unexpected(make(AddonError::RecordFailed)));
        return;
    }
    planSteps();
    advance();
}

void InstallJournal::planSteps()
{
    const SwapPaths p = swapPaths(pluginsDir_, recordsDir_, journal_);
    next_ = 0;
    failedTries_ = 0;
    switch (journal_.op) {
    case JournalOp::Install: steps_ = {{p.staging, p.live, {}}, {{}, {}, JournalStep::NewPlaced}}; return;
    case JournalOp::Update:
        steps_.clear();
        if (swapPresent(p.previous)) steps_.append({p.previous, p.trashPrevious, {}});
        steps_ += {{{}, {}, JournalStep::PreviousTrashed}, {p.live, p.previous, {}}, {{}, {}, JournalStep::LiveMoved},
                   {p.staging, p.live, {}}, {{}, {}, JournalStep::NewPlaced}};
        return;
    case JournalOp::Rollback:
        steps_ = {{p.live, p.trashLive, {}}, {{}, {}, JournalStep::LiveMoved}, {p.previous, p.live, {}},
                  {{}, {}, JournalStep::NewPlaced}};
        return;
    case JournalOp::Remove:
        steps_ = {{p.live, p.trashLive, {}}, {{}, {}, JournalStep::LiveMoved}};
        if (pluginIdAllowed(journal_.id) && plainFolder(p.records))
            steps_ += {{p.records, p.trashRecords, {}}, {{}, {}, JournalStep::RecordsTrashed}};
        return;
    }
}

void InstallJournal::advance()
{
    if (!active_) return;
    while (next_ < steps_.size()) {
        const SwapStep step = steps_.at(next_);
        if (step.step) {
            writeStep(*step.step);
        } else if (!QDir().rename(step.from, step.to)) {
            renameFailed();
            return;
        }
        failedTries_ = 0;
        ++next_;
    }
    finishRecords();
}

void InstallJournal::renameFailed()
{
    ++failedTries_;
    if (beforeRetry_) beforeRetry_(failedTries_);
    // Windows에서는 열린 파일·바이러스 검사기가 폴더를 잠시 잡아서 시간을 두고 다시 해 봐요.
    if (failedTries_ < kRenameTries) {
        retry_->start(kRenameRetry);
        return;
    }
    // 그래도 안 되면 이 세션에서 한 번 마치거나 되돌려 봐요: 마치면 성공, 되돌렸거나 못 했으면 폴더 사용 중이에요.
    if (recover() == Recovered::Finished) finishRun({});
    else finishRun(std::unexpected(make(AddonError::SwapFailed)));
}

void InstallJournal::writeStep(JournalStep step)
{
    journal_.step = step;
    // 걸음 사이의 step 쓰기 실패는 무시해요: 복구는 디스크의 사실로 정해요.
    static_cast<void>(kgc::app::util::writeWhole(swapPaths(pluginsDir_, recordsDir_, journal_).journal, writeJournal(journal_)));
    if (afterStep_) afterStep_(step);
}

void InstallJournal::finishRecords()
{
    const SwapPaths paths = swapPaths(pluginsDir_, recordsDir_, journal_);
    const bool written = journal_.op == JournalOp::Remove ? forgetInOrder(recordsDir_, journal_.id)
                                                          : writeSwapRecords(journal_, paths, PreviousRecord::Write);
    // 기록을 쓰지 못하면 journal.json과 S·T를 남겨요: 다음 recover()가 기록 쓰기를 다시 해요.
    if (!written) {
        finishRun(std::unexpected(make(AddonError::RecordFailed)));
        return;
    }
    // journal.json을 지우지 못해도 작업은 성공이에요(다음 recover()가 같은 기록을 다시 쓴 뒤 지워요).
    if (QFile::remove(paths.journal)) removeTree(paths.trash);
    finishRun({});
}

void InstallJournal::finishRun(Result<void> result)
{
    active_ = false;
    steps_.clear();
    auto done = std::exchange(done_, nullptr);
    // done은 이벤트 고리에서 불러요: 부르는 쪽이 run 안에서 다시 들어오지 않게요.
    QMetaObject::invokeMethod(this, [done = std::move(done), result] {
        if (done) done(result);
    }, Qt::QueuedConnection);
}

Recovered InstallJournal::recover(Journal* recovered)
{
    const QString path = QDir(recordsDir_).filePath(kJournalFile);
    QFile file(path);
    if (!file.exists()) return Recovered::NoJournal;
    if (!file.open(QIODevice::ReadOnly)) return Recovered::NotDone;
    const QByteArray bytes = file.readAll();
    file.close();
    const auto journal = parseJournal(bytes);
    if (!journal) {
        setAsideJournal(path, journal.error());
        return Recovered::NotDone;
    }
    const SwapPaths paths = swapPaths(pluginsDir_, recordsDir_, *journal);
    const Recovery plan = recoveryPlan(*journal, swapFacts(*journal, paths));
    for (const SwapMove move : plan.moves) {
        const auto [from, to] = moveEnds(move, paths);
        if (!QDir().rename(from, to)) return Recovered::NotDone;
    }
    if (plan.writeRecords && !writeSwapRecords(*journal, paths, plan.previous)) return Recovered::NotDone;
    if (plan.forgetOrder && !forgetInOrder(recordsDir_, journal->id)) return Recovered::NotDone;
    if (!QFile::remove(path)) return Recovered::NotDone;
    const QString step = QJsonDocument::fromJson(bytes).object().value(QStringLiteral("step")).toString();
    KGC_LOG_WARN(kCategory, AddonEvent::JournalRecovered, "Plugin swap recovered: %1, %2", journal->id, step);
    if (recovered) *recovered = *journal;
    return plan.undone ? Recovered::Undone : Recovered::Finished;
}
}
