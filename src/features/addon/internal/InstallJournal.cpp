// [0.8.0 7.8] specs/features/0.8.0-addon-code.md
#include "InstallJournal.h"
#include "RecordFile.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QRegularExpression>
#include <array>
#include <utility>
namespace kgc::addon {
namespace {
constexpr auto kTreeFilter = QDir::AllEntries | QDir::System | QDir::Hidden | QDir::NoDotAndDotDot;
constexpr std::array<std::pair<JournalOp, const char*>, 4> kOpNames{{{JournalOp::Install, "install"},
    {JournalOp::Update, "update"}, {JournalOp::Rollback, "rollback"}, {JournalOp::Remove, "remove"}}};
constexpr std::array<std::pair<JournalStep, const char*>, 5> kStepNames{{{JournalStep::Begin, "begin"},
    {JournalStep::PreviousTrashed, "previousTrashed"}, {JournalStep::LiveMoved, "liveMoved"},
    {JournalStep::NewPlaced, "newPlaced"}, {JournalStep::RecordsTrashed, "recordsTrashed"}}};

template<class Value, std::size_t Size>
QString journalWord(const std::array<std::pair<Value, const char*>, Size>& names, Value value)
{
    for (const auto& [known, word] : names) {
        if (known == value) return QString::fromLatin1(word);
    }
    return {};
}

template<class Value, std::size_t Size>
std::optional<Value> journalValue(const std::array<std::pair<Value, const char*>, Size>& names, const QString& word)
{
    for (const auto& [known, text] : names) {
        if (word == QLatin1StringView(text)) return known;
    }
    return std::nullopt;
}

bool stagedOp(JournalOp op) { return op == JournalOp::Install || op == JournalOp::Update; }

// 업데이트의 기록 쓰기가 previous.json에 할 일이에요: P가 있으면 씀, T/previous만 있으면 되돌려 두고 그대로, 둘 다 없으면 지움.
void plannedPrevious(const SwapFacts& facts, Recovery& plan)
{
    if (facts.previous) {
        plan.previous = PreviousRecord::Write;
    } else if (facts.trashPrevious) {
        plan.moves.append(SwapMove::TrashPreviousToPrevious);
        plan.previous = PreviousRecord::Keep;
    } else {
        plan.previous = PreviousRecord::Remove;
    }
}

Recovery updatePlan(const Journal& journal, const SwapFacts& facts)
{
    Recovery plan;
    if (!facts.live && facts.staging) {
        plan.moves.append(SwapMove::StagingToLive);
        plannedPrevious(facts, plan);
        plan.writeRecords = true;
        return plan;
    }
    // step만으로 가리지 않아요: 걸음 사이의 step 쓰기 실패는 무시하므로 S → L 뒤에도 step이 previousTrashed일 수 있어요.
    // P가 없으면 L은 옛 판이에요(S를 잃은 뒤 복구가 P → L을 하고 죽은 경우).
    if (facts.live && !facts.staging && facts.previous && (facts.liveMatches || journal.step >= JournalStep::LiveMoved)) {
        plan.writeRecords = true;
        plannedPrevious(facts, plan);
        return plan;
    }
    plan.undone = true;
    if (!facts.live && !facts.staging && facts.previous) plan.moves.append(SwapMove::PreviousToLive);
    if (facts.trashPrevious && (!facts.previous || !facts.live)) plan.moves.append(SwapMove::TrashPreviousToPrevious);
    return plan;
}
}

Recovery recoveryPlan(const Journal& journal, const SwapFacts& facts)
{
    Recovery plan;
    switch (journal.op) {
    case JournalOp::Install:
        // S → L 바로 뒤에 죽으면 step은 begin이지만 L이 새 판이에요.
        plan.writeRecords = facts.live && !facts.staging && (journal.step == JournalStep::NewPlaced || facts.liveMatches);
        plan.undone = !plan.writeRecords;
        return plan;
    case JournalOp::Update: return updatePlan(journal, facts);
    case JournalOp::Rollback:
        plan.writeRecords = facts.live && !facts.previous && facts.trashLive;
        if (!facts.live && facts.trashLive) plan.moves.append(SwapMove::TrashLiveToLive);
        plan.undone = !plan.writeRecords;
        return plan;
    case JournalOp::Remove:
        // L이 남았으면 지우기가 일어나지 않은 것이에요.
        plan.undone = facts.live;
        if (!facts.live && facts.records) plan.moves.append(SwapMove::RecordsToTrash);
        plan.forgetOrder = !facts.live;
        return plan;
    }
    return plan;
}

bool removeTree(const QString& path)
{
    const QFileInfo info(path);
    if (info.isSymLink() || info.isJunction() || info.isShortcut()) {
        // 링크는 그 항목만 지우고 안으로 들어가지 않아요(Windows의 폴더 링크·정션은 rmdir로만 지워져요).
        return QFile::remove(path) || QDir().rmdir(path);
    }
    if (!info.exists()) return true;
    if (info.isDir()) {
        bool all = true;
        for (const QFileInfo& entry : QDir(path).entryInfoList(kTreeFilter)) all = removeTree(entry.filePath()) && all;
        return QDir().rmdir(path) && all;
    }
    if (QFile::remove(path)) return true;
    // Windows는 읽기 전용 속성의 파일을 지우지 않아요(Git for Windows의 .git/objects): 쓰기 권한을 더해 한 번 더 지워요.
    const QFile::Permissions permissions = QFile::permissions(path);
    if (permissions & QFile::WriteUser) return false;
    return QFile::setPermissions(path, permissions | QFile::WriteUser) && QFile::remove(path);
}

std::expected<Journal, JournalRead> parseJournal(const QByteArray& json)
{
    const RecordVersion version = recordVersion(json);
    if (version != RecordVersion::Readable)
        return std::unexpected(version == RecordVersion::Newer ? JournalRead::Newer : JournalRead::Corrupt);
    const QJsonObject object = QJsonDocument::fromJson(json).object();
    const QJsonValue opValue = object.value(QStringLiteral("op"));
    const QJsonValue stepValue = object.value(QStringLiteral("step"));
    if (!opValue.isString() || !stepValue.isString()) return std::unexpected(JournalRead::Corrupt);
    const auto op = journalValue(kOpNames, opValue.toString());
    const auto step = journalValue(kStepNames, stepValue.toString());
    // 이 판이 모르는 낱말은 새 판의 앱이 쓴 교체라 손대지 않아요.
    if (!op || !step) return std::unexpected(JournalRead::Newer);
    Journal journal{*op, object.value(QStringLiteral("id")).toString(), *step, {}, {}, {}};
    static const QRegularExpression staging(QRegularExpression::anchoredPattern(QStringLiteral("\\.staging/[0-9a-f]{32}")));
    static const QRegularExpression trash(QRegularExpression::anchoredPattern(QStringLiteral("\\.trash/[0-9a-f]{32}")));
    const QJsonValue stagingValue = object.value(QStringLiteral("staging"));
    const QJsonValue trashValue = object.value(QStringLiteral("trash"));
    // Windows에서는 \ 와 : 도 경로를 나눠요(a\..\..\x는 plugins/ 밖이에요).
    const bool badId = !object.value(QStringLiteral("id")).isString() || journal.id.isEmpty() || journal.id.contains(u'/')
        || journal.id.contains(u'\\') || journal.id.contains(u':') || journal.id.startsWith(u'.');
    const bool badStaging = (stagedOp(*op) || object.contains(QStringLiteral("staging")))
        && !(stagingValue.isString() && staging.match(stagingValue.toString()).hasMatch());
    const bool badTrash = !trashValue.isString() || !trash.match(trashValue.toString()).hasMatch();
    const bool badSource = stagedOp(*op) && !object.value(QStringLiteral("source")).isObject();
    if (badId || badStaging || badTrash || badSource) return std::unexpected(JournalRead::Corrupt);
    journal.staging = stagingValue.toString();
    journal.trash = trashValue.toString();
    if (stagedOp(*op)) journal.source = object.value(QStringLiteral("source")).toObject();
    return journal;
}

QByteArray writeJournal(const Journal& journal)
{
    QJsonObject object{{QStringLiteral("id"), journal.id}, {QStringLiteral("op"), journalWord(kOpNames, journal.op)},
                       {QStringLiteral("step"), journalWord(kStepNames, journal.step)},
                       {QStringLiteral("trash"), journal.trash}, {QStringLiteral("version"), 1}};
    if (stagedOp(journal.op)) {
        object.insert(QStringLiteral("staging"), journal.staging);
        object.insert(QStringLiteral("source"), journal.source);
    }
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}
}
