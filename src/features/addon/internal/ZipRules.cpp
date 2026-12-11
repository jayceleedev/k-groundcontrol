// [0.8.0 7.6] specs/features/0.8.0-addon-code.md
#include "ZipRules.h"
#include "Constants.h"
#include "FolderScan.h"
#include <QByteArrayView>
#include <QSet>
#include <QStringDecoder>
#include <algorithm>
namespace kgc::addon {
namespace {
constexpr quint16 kStoredMethod = 0;
constexpr quint16 kDeflateMethod = 8;
constexpr int kEocdBytes = 22;                       // 주석을 뺀 EOCD 기록의 길이
constexpr int kEocdCommentLengthAt = 20;             // EOCD 안의 주석 길이 자리
const QByteArrayView kEocdSignature("PK\x05\x06");

// 이름을 읽은 항목이에요(맨 위 폴더를 떼기 전 경로).
struct NamedEntry { int index = 0; QString path; bool folder = false; quint64 size = 0; };

// Windows는 첫 점 앞에서 끝 공백을 뗀 이름으로 장치를 가려요("nul .txt", "COM1 .qml"도 장치예요).
bool windowsDevice(const QString& segment)
{
    QString base = segment.section(u'.', 0, 0);
    while (base.endsWith(u' ')) base.chop(1);
    base = base.toUpper();
    static const QStringList devices{QStringLiteral("CON"), QStringLiteral("PRN"), QStringLiteral("AUX"),
        QStringLiteral("NUL"), QStringLiteral("CONIN$"), QStringLiteral("CONOUT$")};
    if (devices.contains(base)) return true;
    if (base.size() != 4 || !(base.startsWith(QStringLiteral("COM")) || base.startsWith(QStringLiteral("LPT")))) return false;
    const QChar last = base.at(3);
    return (last >= u'0' && last <= u'9') || last == u'\u00B9' || last == u'\u00B2' || last == u'\u00B3';
}

// 경로가 Linux·Windows 어디에 풀어도 그 자리에 머무는 이름인지 봐요(길이는 떼어 낸 뒤 따로 봐요).
bool zipNameAllowed(const QString& path)
{
    if (path.isEmpty() || path.startsWith(u'/')) return false;
    static const QString forbidden = QStringLiteral("\\:<>\"|?*");
    const bool badChar = std::ranges::any_of(path, [](QChar c) {
        return c.unicode() < 0x20 || c.unicode() == 0x7F || forbidden.contains(c);
    });
    if (badChar) return false;
    const QStringList segments = path.split(u'/');
    return std::ranges::none_of(segments, [](const QString& segment) {
        return segment.isEmpty() || segment == u"." || segment == u".." || segment.endsWith(u'.') || segment.endsWith(u' ')
            || windowsDevice(segment);
    });
}

// 항목 하나를 §7.6 2의 ⓐ~ⓖ 차례로 봐요.
std::expected<NamedEntry, ZipFault> readEntry(const ZipEntry& entry, int index)
{
    // 상태를 남기지 않는 디코더라야 끝에서 잘린 다바이트 글자도 오류예요(상태가 있으면 다음 입력을 기다리며 조용히 빠져요).
    QStringDecoder decoder(QStringDecoder::Utf8, QStringDecoder::Flag::Stateless);
    const QString name = decoder.decode(entry.name);
    // 비트 11과 상관없이 UTF-8로만 읽어요(너무 긴 꼴과 대리 코드도 오류예요).
    if (decoder.hasError()) return std::unexpected(ZipFault{ZipRule::NotUtf8, u'#' + QString::number(index)});
    const bool folder = name.endsWith(u'/');
    const QString path = folder ? name.chopped(1) : name;
    if (!zipNameAllowed(path)) return std::unexpected(ZipFault{ZipRule::BadName, path});
    const quint32 mode = (entry.externalAttr >> 16) & kZipModeMask;
    if (mode != 0 && mode != kZipModeFile && mode != kZipModeFolder) return std::unexpected(ZipFault{ZipRule::Special, path});
    if (entry.encrypted) return std::unexpected(ZipFault{ZipRule::Encrypted, path});
    if (entry.method != kStoredMethod && entry.method != kDeflateMethod) return std::unexpected(ZipFault{ZipRule::Method, path});
    if (!folder && entry.size > kZipMaxFileBytes) return std::unexpected(ZipFault{ZipRule::TooLarge, path});
    return NamedEntry{index, path, folder, entry.size};
}

bool zipNameTooLong(const QString& path)
{
    if (path.size() > kZipMaxPath) return true;
    const QStringList segments = path.split(u'/');
    return std::ranges::any_of(segments, [](const QString& segment) {
        return segment.size() > kZipMaxSegment || segment.toUtf8().size() > kZipMaxSegmentBytes;
    });
}

// 맨 위 폴더를 떼고 plugin.json이 맨 위에 있는지 봐요(§7.6 3).
std::expected<QList<NamedEntry>, ZipFault> zipLayout(QList<NamedEntry> named)
{
    QSet<QString> firsts;
    bool topFile = false;
    for (const NamedEntry& entry : named) {
        firsts.insert(entry.path.section(u'/', 0, 0));
        topFile |= !entry.folder && !entry.path.contains(u'/');
    }
    // GitHub zip의 맨 위 폴더(<repo>-<ref> 따위)는 이름을 보지 않고 떼요. 그 폴더의 자기 항목은 버려요.
    if (firsts.size() == 1 && !topFile) {
        const QString top = *firsts.cbegin();
        named.removeIf([&top](const NamedEntry& entry) { return entry.path == top; });
        for (NamedEntry& entry : named) entry.path = entry.path.mid(top.size() + 1);
    }
    const bool manifest = std::ranges::any_of(named, [](const NamedEntry& entry) {
        return !entry.folder && entry.path == u"plugin.json";
    });
    if (manifest) return named;
    const bool layout = !topFile && firsts.size() >= 2;
    return std::unexpected(ZipFault{layout ? ZipRule::Layout : ZipRule::NoManifest, QString()});
}

// 이름의 제어 글자는 \xNN(대문자 16진)으로 보여요.
QString shownName(const QString& name)
{
    QString shown;
    for (const QChar c : name) {
        if (c.unicode() < 0x20 || c.unicode() == 0x7F)
            shown += QStringLiteral("\\x") + QStringLiteral("%1").arg(static_cast<uint>(c.unicode()), 2, 16, QChar(u'0')).toUpper();
        else
            shown += c;
    }
    return shown;
}
}

std::expected<ZipPlan, ZipFault> planZip(const QList<ZipEntry>& entries)
{
    if (entries.size() > kZipMaxEntries) return std::unexpected(ZipFault{ZipRule::TooMany, QString::number(entries.size())});
    QList<NamedEntry> named;
    for (qsizetype i = 0; i < entries.size(); ++i) {
        auto entry = readEntry(entries.at(i), static_cast<int>(i));
        if (!entry) return std::unexpected(entry.error());
        named.append(*entry);
    }
    auto kept = zipLayout(std::move(named));
    if (!kept) return std::unexpected(kept.error());
    QSet<QString> seen;
    quint64 total = 0;
    ZipPlan plan;
    for (const NamedEntry& entry : *kept) {
        if (zipNameTooLong(entry.path)) return std::unexpected(ZipFault{ZipRule::LongName, entry.path});
        // 대소문자만 다른 이름은 Windows·macOS에서 한 자리라서 같은 이름으로 봐요(파일과 폴더 사이도).
        const QString folded = entry.path.toCaseFolded();
        if (seen.contains(folded)) return std::unexpected(ZipFault{ZipRule::Duplicate, entry.path});
        seen.insert(folded);
        if (!entry.folder && isNativeLibrary(entry.path.section(u'/', -1)))
            return std::unexpected(ZipFault{ZipRule::Native, entry.path});
        if (entry.folder) {
            plan.folders.append(entry.path);
        } else {
            plan.files.append(ZipFile{entry.index, entry.path, entry.size});
            total += entry.size;
        }
    }
    if (total > kZipMaxTotalBytes) return std::unexpected(ZipFault{ZipRule::TotalTooLarge, QString()});
    return plan;
}

QByteArray zipComment(const QByteArray& zip)
{
    const qsizetype last = zip.size() - kEocdBytes;
    if (last < 0) return {};
    const qsizetype first = std::max<qsizetype>(0, last - kZipCommentMax);
    // 주석 안의 "PK\5\6"에 속지 않게, 길이 칸이 파일 끝에 닿는 기록만 EOCD로 봐요.
    for (qsizetype at = last; at >= first; --at) {
        if (QByteArrayView(zip).sliced(at, kEocdSignature.size()) != kEocdSignature) continue;
        const auto low = static_cast<uchar>(zip.at(at + kEocdCommentLengthAt));
        const auto high = static_cast<uchar>(zip.at(at + kEocdCommentLengthAt + 1));
        const qsizetype length = low | (high << 8);
        if (at + kEocdBytes + length == zip.size()) return zip.mid(at + kEocdBytes, length);
    }
    return {};
}

QString zipFaultText(const ZipFault& fault)
{
    const QString name = shownName(fault.name);
    switch (fault.rule) {
    case ZipRule::TooMany: return QStringLiteral("more than 2000 entries (%1)").arg(name);
    // 이름 자리는 "#<번호>"이고 글에는 번호만 넣어요.
    case ZipRule::NotUtf8: return QStringLiteral("name is not UTF-8: entry %1").arg(name.mid(1));
    case ZipRule::BadName: return QStringLiteral("name not allowed: %1").arg(name);
    case ZipRule::LongName: return QStringLiteral("name too long: %1").arg(name);
    case ZipRule::Special: return QStringLiteral("link or special file: %1").arg(name);
    case ZipRule::Encrypted: return QStringLiteral("encrypted: %1").arg(name);
    case ZipRule::Method: return QStringLiteral("compression not supported: %1").arg(name);
    case ZipRule::Layout: return QStringLiteral("more than one top folder");
    case ZipRule::NoManifest: return QStringLiteral("no plugin.json");
    case ZipRule::Duplicate: return QStringLiteral("same name twice: %1").arg(name);
    case ZipRule::TooLarge: return QStringLiteral("file larger than 16 MiB: %1").arg(name);
    case ZipRule::TotalTooLarge: return QStringLiteral("files larger than 64 MiB in total");
    case ZipRule::Native: return QStringLiteral("native code: %1").arg(name);
    case ZipRule::Crc: return QStringLiteral("damaged: %1").arg(name);
    case ZipRule::SizeMismatch: return QStringLiteral("size differs from the zip: %1").arg(name);
    case ZipRule::NoCommit: return QStringLiteral("no commit in the zip comment");
    }
    return {};
}
}
