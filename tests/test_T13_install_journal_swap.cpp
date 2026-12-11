// [0.8.0 T13] specs/features/0.8.0-addon-code.md
#include "test_T13_install_journal.h"
#include <kgc/addon/Errors.h>
#ifdef Q_OS_LINUX
#include <unistd.h>
#endif
using namespace t13;
using kgc::app::errors::Result;
namespace {
// (다)는 chmod로 이름 바꾸기·쓰기를 실패시켜요: Linux에서 root가 아닐 때만 돌아요.
bool chmodUnavailable()
{
#ifdef Q_OS_LINUX
    return ::geteuid() == 0;
#else
    return true;
#endif
}

QFile::Permissions folderPermissions(bool writable)
{
    QFile::Permissions permissions = QFile::ReadOwner | QFile::ExeOwner | QFile::ReadUser | QFile::ExeUser | QFile::ReadGroup
        | QFile::ExeGroup | QFile::ReadOther | QFile::ExeOther;
    if (writable) permissions |= QFile::WriteOwner | QFile::WriteUser;
    return permissions;
}

// 바꾼 폴더를 시험 끝에 다시 쓸 수 있게 해 둬요(그래야 임시 폴더가 지워져요). SwapRoom 뒤에 만들어 먼저 사라지게 해요.
struct ReadOnlyFolders {
    QStringList folders;
    void set(const QString& folder, bool readOnly)
    {
        QVERIFY(QFile::setPermissions(folder, folderPermissions(!readOnly)));
        if (readOnly) folders << folder;
    }
    ~ReadOnlyFolders()
    {
        for (const QString& folder : folders) QFile::setPermissions(folder, folderPermissions(true));
    }
};

QString resultName(const std::optional<Result<void>>& result)
{
    if (!result) return QStringLiteral("none");
    if (result->has_value()) return QStringLiteral("Ok");
    for (const auto& [error, name] : {std::pair{AddonError::SwapFailed, "SwapFailed"}, {AddonError::RecordFailed, "RecordFailed"},
                                      {AddonError::AlreadyInstalled, "AlreadyInstalled"}}) {
        if (result->error() == make(error)) return QString::fromLatin1(name);
    }
    return QStringLiteral("other");
}

// run 하나를 이벤트 고리를 돌려 끝날 때까지 기다리고 작업 끝의 치우기를 해요(이름 바꾸기의 기다림이 Timeout이에요).
void runSwap(InstallJournal& swap, const SwapRoom& room, Journal journal, QString& result)
{
    std::optional<Result<void>> done;
    swap.run(std::move(journal), [&done](Result<void> value) { done = value; });
    QTRY_VERIFY_WITH_TIMEOUT(done.has_value(), 5000);
    result = resultName(done);
    endJob(swap, room);
}

QString diskStep(const SwapRoom& room)
{
    const auto journal = parseJournal(readFile(room.journal()));
    if (!QFileInfo::exists(room.journal())) return QStringLiteral("none");
    static const QStringList steps{"begin", "previousTrashed", "liveMoved", "newPlaced", "recordsTrashed"};
    return journal ? steps.at(static_cast<int>(journal->step)) : QStringLiteral("unreadable");
}

// 다음 시작이에요: 새 InstallJournal의 recover()와, NotDone이 아니면 clean().
QString nextStart(const SwapRoom& room)
{
    InstallJournal start(room.plugins(), room.records(), nullptr);
    const Recovered result = start.recover();
    if (result != Recovered::NotDone) start.clean();
    static const QStringList names{"NoJournal", "Finished", "Undone", "NotDone"};
    return names.at(static_cast<int>(result));
}

const QString kNewState = QStringLiteral("L 1.1.0, P 1.0.0, src 1.1.0, prev 1.0.0");
const QString kOldUpdate = QStringLiteral("L 1.0.0, P 0.9.0, src 1.0.0, prev 0.9.0");
const QString kStagingLeft = QStringLiteral(".staging/0123…: Panel.qml plugin.json");
const QString kPreviousLeft = QStringLiteral(".trash/fedc…: previous/ previous/Panel.qml previous/plugin.json");
}
class InstallJournalSwapTest : public QObject {
    Q_OBJECT
private slots:
    void init();
    void test_T13_rollback_folder_in_use();
    void test_T13_update_folder_in_use();
    void test_T13_left_journal_blocks_jobs();
    void test_T13_update_finished_in_session();
    void test_T13_record_failures();
    void test_T13_live_checked_first();
    void test_T13_newer_and_unreadable_journal();
    void test_T13_remove_records();
    void test_T13_late_step_writes();
};
void InstallJournalSwapTest::init()
{
    if (chmodUnavailable()) QSKIP("chmod로 실패를 만드는 줄은 Linux에서 root가 아닐 때만 돌아요.");
}
/** T13 L5: 되돌리기에서 P → L이 다섯 번 실패하고 이 세션의 복구도 못 하면 SwapFailed, journal·T가 남고 다음 시작이 되돌려요(옛 것). */
void InstallJournalSwapTest::test_T13_rollback_folder_in_use()
{
    SwapRoom room;
    ReadOnlyFolders locked;
    makeBefore(room, JournalOp::Rollback, false);
    InstallJournal swap(room.plugins(), room.records(), nullptr);
    QList<int> tries;
    swap.setTestHooks([&](JournalStep step) { if (step == JournalStep::LiveMoved) locked.set(room.plugins(), true); },
                      [&tries](int failed) { tries << failed; });
    QString result;
    runSwap(swap, room, journalFor(JournalOp::Rollback), result);
    QCOMPARE(result, QStringLiteral("SwapFailed"));
    QCOMPARE(tries, (QList<int>{1, 2, 3, 4, 5}));
    QCOMPARE(diskStep(room), QStringLiteral("liveMoved"));
    QCOMPARE(leftOver(room), QStringLiteral(".trash/fedc…: live/ live/Panel.qml live/plugin.json"));
    locked.set(room.plugins(), false);
    QCOMPARE(nextStart(room), QStringLiteral("Undone"));
    QCOMPARE(finalState(room), kNewState);
    QCOMPARE(leftOver(room), QStringLiteral("nothing"));
}
// L6의 업데이트예요: L → P 뒤 plugins/를 읽기 전용으로 해 S → L과 이 세션의 S → L이 실패해요.
static void failedUpdate(const SwapRoom& room, ReadOnlyFolders& locked)
{
    makeBefore(room, JournalOp::Update, false);
    InstallJournal swap(room.plugins(), room.records(), nullptr);
    swap.setTestHooks([&](JournalStep step) { if (step == JournalStep::LiveMoved) locked.set(room.plugins(), true); }, {});
    QString result;
    runSwap(swap, room, journalFor(JournalOp::Update), result);
    QCOMPARE(result, QStringLiteral("SwapFailed"));
    QCOMPARE(diskStep(room), QStringLiteral("liveMoved"));
    QCOMPARE(leftOver(room), kStagingLeft + QStringLiteral("; ") + kPreviousLeft);
}
/** T13 L6: 업데이트의 S → L이 끝내 실패하면 SwapFailed이고 S·T가 남아요. 다음 시작이 마쳐 새 것이 돼요. */
void InstallJournalSwapTest::test_T13_update_folder_in_use()
{
    SwapRoom room;
    ReadOnlyFolders locked;
    failedUpdate(room, locked);
    locked.set(room.plugins(), false);
    QCOMPARE(nextStart(room), QStringLiteral("Finished"));
    QCOMPARE(finalState(room), kNewState);
    QCOMPARE(leftOver(room), QStringLiteral("nothing"));
}
/** T13 L7: journal이 남은 동안 새 작업은 앞에서 recover()를 다시 해 보고 그래도 남으면 JobRunning, 마치면 그 플러그인을 다시 읽고 시작해요. */
void InstallJournalSwapTest::test_T13_left_journal_blocks_jobs()
{
    SwapRoom room;
    ReadOnlyFolders locked;
    failedUpdate(room, locked);
    InstallJournal next(room.plugins(), room.records(), nullptr);
    QCOMPARE(next.recover(), Recovered::NotDone);
    QVERIFY(next.pending());
    locked.set(room.plugins(), false);
    Journal recovered;
    QCOMPARE(next.recover(&recovered), Recovered::Finished);
    QCOMPARE(recovered.id, QStringLiteral("xyz"));
    QCOMPARE(recovered.op, JournalOp::Update);
    QCOMPARE(pluginVersion(room.live()), kNew);
    QVERIFY(!next.pending());
    QCOMPARE(finalState(room), kNewState);
}
/** T13 L8: 다섯째 실패 뒤 이 세션의 recover()가 마치면 작업은 성공이고 남는 것이 없어요. */
void InstallJournalSwapTest::test_T13_update_finished_in_session()
{
    SwapRoom room;
    ReadOnlyFolders locked;
    makeBefore(room, JournalOp::Update, false);
    InstallJournal swap(room.plugins(), room.records(), nullptr);
    swap.setTestHooks([&](JournalStep step) { if (step == JournalStep::LiveMoved) locked.set(room.plugins(), true); },
                      [&](int failed) { if (failed == 5) locked.set(room.plugins(), false); });
    QString result;
    runSwap(swap, room, journalFor(JournalOp::Update), result);
    QCOMPARE(result, QStringLiteral("Ok"));
    QCOMPARE(diskStep(room), QStringLiteral("none"));
    QCOMPARE(leftOver(room), QStringLiteral("nothing"));
    QCOMPARE(nextStart(room), QStringLiteral("NoJournal"));
    QCOMPARE(finalState(room), kNewState);
}
/** T13 L9·L10: 기록을 쓰지 못하면 RecordFailed — 설치의 source.json이면 journal이 남아 다음 시작이 쓰고, begin 전이면 아무것도 옮기지 않아요. */
void InstallJournalSwapTest::test_T13_record_failures()
{
    QString result;
    {
        SwapRoom room;
        ReadOnlyFolders locked;
        makeBefore(room, JournalOp::Install, false);
        locked.set(room.recordsOf(), true);
        InstallJournal swap(room.plugins(), room.records(), nullptr);
        runSwap(swap, room, journalFor(JournalOp::Install), result);
        QCOMPARE(result, QStringLiteral("RecordFailed"));
        QCOMPARE(diskStep(room), QStringLiteral("newPlaced"));
        QCOMPARE(leftOver(room), QStringLiteral(".trash/fedc…: (empty)"));
        locked.set(room.recordsOf(), false);
        QCOMPARE(nextStart(room), QStringLiteral("Finished"));
        QCOMPARE(finalState(room), QStringLiteral("L 1.1.0, P -, src 1.1.0, prev -"));
        QCOMPARE(leftOver(room), QStringLiteral("nothing"));
    }
    SwapRoom room;
    ReadOnlyFolders locked;
    makeBefore(room, JournalOp::Update, false);
    locked.set(room.records(), true);
    InstallJournal swap(room.plugins(), room.records(), nullptr);
    runSwap(swap, room, journalFor(JournalOp::Update), result);
    QCOMPARE(result, QStringLiteral("RecordFailed"));
    QCOMPARE(diskStep(room), QStringLiteral("none"));
    QCOMPARE(leftOver(room), QStringLiteral("nothing"));
    locked.set(room.records(), false);
    QCOMPARE(nextStart(room), QStringLiteral("NoJournal"));
    QCOMPARE(finalState(room), kOldUpdate);
}
/** T13 L11·L12: run은 아무것도 옮기기 전에 L을 봐요 — 업데이트에 L이 없으면 SwapFailed, 설치에 L이 있으면 AlreadyInstalled(L은 그대로). */
void InstallJournalSwapTest::test_T13_live_checked_first()
{
    SwapRoom update;
    makeBefore(update, JournalOp::Update, false);
    QVERIFY(removeTree(update.live()));
    InstallJournal updateSwap(update.plugins(), update.records(), nullptr);
    QString result;
    runSwap(updateSwap, update, journalFor(JournalOp::Update), result);
    QCOMPARE(result, QStringLiteral("SwapFailed"));
    QCOMPARE(diskStep(update), QStringLiteral("none"));
    QCOMPARE(leftOver(update), QStringLiteral("nothing"));
    QCOMPARE(nextStart(update), QStringLiteral("NoJournal"));
    QCOMPARE(finalState(update), QStringLiteral("L -, P 0.9.0, src 1.0.0, prev 0.9.0"));

    SwapRoom install;
    makeBefore(install, JournalOp::Install, false);
    makePlugin(install.live(), QStringLiteral("2.0.0"));
    InstallJournal installSwap(install.plugins(), install.records(), nullptr);
    runSwap(installSwap, install, journalFor(JournalOp::Install), result);
    QCOMPARE(result, QStringLiteral("AlreadyInstalled"));
    QCOMPARE(leftOver(install), QStringLiteral("nothing"));
    QCOMPARE(nextStart(install), QStringLiteral("NoJournal"));
    QCOMPARE(finalState(install), QStringLiteral("L 2.0.0, P -, src -, prev -"));
}
/** T13 L13·L14: 새 판의 journal.json은 바이트 그대로 두고 S도 지우지 않아요(새 작업은 JobRunning). 읽을 수 없는 것은 .unreadable로 비켜 두고 그 시작은 비우지 않아요. */
void InstallJournalSwapTest::test_T13_newer_and_unreadable_journal()
{
    for (const bool newer : {true, false}) {
        SwapRoom room;
        makeBefore(room, JournalOp::Update, false);
        QJsonObject object = QJsonDocument::fromJson(writeJournal(journalFor(JournalOp::Update))).object();
        object.insert("version", 2);
        const QByteArray bytes = newer ? QJsonDocument(object).toJson(QJsonDocument::Compact) : QByteArray("not json");
        writeFile(room.journal(), bytes);
        QCOMPARE(nextStart(room), QStringLiteral("NotDone"));
        QCOMPARE(readFile(room.journal()), newer ? bytes : QByteArray());
        QCOMPARE(readFile(room.journal() + ".unreadable"), newer ? QByteArray() : bytes);
        QCOMPARE(leftOver(room), kStagingLeft);
        InstallJournal job(room.plugins(), room.records(), nullptr);
        QCOMPARE(job.recover(), newer ? Recovered::NotDone : Recovered::NoJournal);
        QCOMPARE(job.pending(), newer);
        QCOMPARE(nextStart(room), newer ? QStringLiteral("NotDone") : QStringLiteral("NoJournal"));
        QCOMPARE(leftOver(room), newer ? kStagingLeft : QStringLiteral("nothing"));
        QCOMPARE(finalState(room), kOldUpdate);
    }
}
/** T13 L15·L17·L18: 지우기의 order.json 쓰기는 판 규칙을 따라요(새 판은 그대로, 읽을 수 없으면 .unreadable과 빈 기록). id가 아닌 폴더의 R은 기록 파일이라 옮기지 않아요. */
void InstallJournalSwapTest::test_T13_remove_records()
{
    struct Case { const char* row; QString id; QByteArray order; QByteArray after; QByteArray unreadable; };
    const QByteArray newer(R"({"order":["xyz"],"version":2})");
    const QList<Case> cases{
        {"L15", "order.json", R"({"off":[],"order":["order.json","y"],"version":1})", R"({"off":[],"order":["y"],"version":1})", {}},
        {"L17", "xyz", newer, newer, {}},
        {"L18", "xyz", "garbage", R"({"off":[],"order":[],"version":1})", "garbage"},
    };
    for (const Case& item : cases) {
        SwapRoom room;
        makeBefore(room, JournalOp::Remove, false);
        const QString live = room.plugins() + u'/' + item.id;
        if (item.id != u"xyz") QVERIFY(QDir().rename(room.live(), live));
        writeFile(room.records() + "/order.json", item.order);
        InstallJournal swap(room.plugins(), room.records(), nullptr);
        QString result;
        runSwap(swap, room, journalFor(JournalOp::Remove, item.id), result);
        QVERIFY2(result == u"Ok", item.row);
        QVERIFY2(!swap.pending() && leftOver(room) == u"nothing", item.row);
        QVERIFY2(!QFileInfo::exists(live), item.row);
        QVERIFY2(readFile(room.records() + "/order.json") == item.after, item.row);
        QVERIFY2(readFile(room.records() + "/order.json.unreadable") == item.unreadable, item.row);
    }
}
/** T13 L16: 걸음 사이의 step 쓰기 실패는 무시해서 디스크의 step이 폴더보다 늦어도(previousTrashed), 다음 시작이 L의 판으로 새 것을 알아보고 기록을 써요. */
void InstallJournalSwapTest::test_T13_late_step_writes()
{
    SwapRoom room;
    ReadOnlyFolders locked;
    makeBefore(room, JournalOp::Update, false);
    InstallJournal swap(room.plugins(), room.records(), nullptr);
    swap.setTestHooks(
        [&](JournalStep step) {
            if (step == JournalStep::PreviousTrashed) locked.set(room.records(), true);
            if (step == JournalStep::NewPlaced) locked.set(room.recordsOf(), true);
        },
        {});
    QString result;
    runSwap(swap, room, journalFor(JournalOp::Update), result);
    QCOMPARE(result, QStringLiteral("RecordFailed"));
    QCOMPARE(diskStep(room), QStringLiteral("previousTrashed"));
    QCOMPARE(leftOver(room), kPreviousLeft);
    QCOMPARE(finalState(room), QStringLiteral("L 1.1.0, P 1.0.0, src 1.0.0, prev 0.9.0"));
    locked.set(room.recordsOf(), false);
    locked.set(room.records(), false);
    QCOMPARE(nextStart(room), QStringLiteral("Finished"));
    QCOMPARE(finalState(room), kNewState);
    QCOMPARE(leftOver(room), QStringLiteral("nothing"));
}
QTEST_GUILESS_MAIN(InstallJournalSwapTest)
#include "test_T13_install_journal_swap.moc"
