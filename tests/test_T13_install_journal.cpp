// [0.8.0 T13] specs/features/0.8.0-addon-code.md
#include "test_T13_install_journal.h"
#ifdef Q_OS_WIN
#include <QProcess>
#endif
#include <functional>
using namespace t13;
namespace {
// (가) 한 줄: op, 보관 판 없는 첫 업데이트인지, 손으로 마친 걸음 수, 복구 결과, 끝 상태, 새 것인지.
struct CrashRow { const char* name; JournalOp op; bool first; int done; Recovered result; const char* state; bool isNew; };
const QList<CrashRow> kCrashRows{
    {"K1", JournalOp::Install, false, 0, Recovered::NoJournal, "S R src=- prev=-", false},
    {"K2", JournalOp::Install, false, 1, Recovered::Undone, "R src=- prev=-", false},
    {"K3", JournalOp::Install, false, 2, Recovered::Finished, "L R src=new prev=-", true},
    {"K4", JournalOp::Install, false, 3, Recovered::Finished, "L R src=new prev=-", true},
    {"K5", JournalOp::Install, false, 4, Recovered::Finished, "L R src=new prev=-", true},
    {"K6", JournalOp::Update, false, 0, Recovered::NoJournal, "L S P R src=old prev=older", false},
    {"K7", JournalOp::Update, false, 1, Recovered::Undone, "L P R src=old prev=older", false},
    {"K8", JournalOp::Update, false, 2, Recovered::Undone, "L P R src=old prev=older", false},
    {"K9", JournalOp::Update, false, 3, Recovered::Undone, "L P R src=old prev=older", false},
    {"K10", JournalOp::Update, false, 4, Recovered::Finished, "L P R src=new prev=old", true},
    {"K11", JournalOp::Update, false, 5, Recovered::Finished, "L P R src=new prev=old", true},
    {"K12", JournalOp::Update, false, 6, Recovered::Finished, "L P R src=new prev=old", true},
    {"K13", JournalOp::Update, false, 7, Recovered::Finished, "L P R src=new prev=old", true},
    {"K14", JournalOp::Update, false, 8, Recovered::Finished, "L P R src=new prev=old", true},
    {"K15", JournalOp::Update, false, 9, Recovered::Finished, "L P R src=new prev=old", true},
    {"K16", JournalOp::Update, true, 0, Recovered::NoJournal, "L S R src=old prev=-", false},
    {"K17", JournalOp::Update, true, 1, Recovered::Undone, "L R src=old prev=-", false},
    {"K18", JournalOp::Update, true, 2, Recovered::Undone, "L R src=old prev=-", false},
    {"K19", JournalOp::Update, true, 3, Recovered::Finished, "L P R src=new prev=old", true},
    {"K20", JournalOp::Update, true, 4, Recovered::Finished, "L P R src=new prev=old", true},
    {"K21", JournalOp::Update, true, 5, Recovered::Finished, "L P R src=new prev=old", true},
    {"K22", JournalOp::Update, true, 6, Recovered::Finished, "L P R src=new prev=old", true},
    {"K23", JournalOp::Update, true, 7, Recovered::Finished, "L P R src=new prev=old", true},
    {"K24", JournalOp::Update, true, 8, Recovered::Finished, "L P R src=new prev=old", true},
    {"K25", JournalOp::Rollback, false, 0, Recovered::NoJournal, "L P R src=new prev=old", false},
    {"K26", JournalOp::Rollback, false, 1, Recovered::Undone, "L P R src=new prev=old", false},
    {"K27", JournalOp::Rollback, false, 2, Recovered::Undone, "L P R src=new prev=old", false},
    {"K28", JournalOp::Rollback, false, 3, Recovered::Undone, "L P R src=new prev=old", false},
    {"K29", JournalOp::Rollback, false, 4, Recovered::Finished, "L R src=old prev=-", true},
    {"K30", JournalOp::Rollback, false, 5, Recovered::Finished, "L R src=old prev=-", true},
    {"K31", JournalOp::Rollback, false, 6, Recovered::Finished, "L R src=old prev=-", true},
    {"K32", JournalOp::Rollback, false, 7, Recovered::Finished, "L R src=old prev=-", true},
    {"K33", JournalOp::Remove, false, 0, Recovered::NoJournal, "L P R src=new prev=old", false},
    {"K34", JournalOp::Remove, false, 1, Recovered::Undone, "L P R src=new prev=old", false},
    {"K35", JournalOp::Remove, false, 2, Recovered::Finished, " src=- prev=-", true},
    {"K36", JournalOp::Remove, false, 3, Recovered::Finished, " src=- prev=-", true},
    {"K37", JournalOp::Remove, false, 4, Recovered::Finished, " src=- prev=-", true},
    {"K38", JournalOp::Remove, false, 5, Recovered::Finished, " src=- prev=-", true},
};
// 그 op의 걸음을 run과 같은 차례로 손으로 해요(§7.8 표).
QList<std::function<void()>> handSteps(const SwapRoom& room, Journal& journal, JournalOp op, bool first)
{
    const auto step = [&room, &journal](JournalStep value) {
        return std::function<void()>([&room, &journal, value] {
            journal.step = value;
            writeFile(room.journal(), writeJournal(journal));
        });
    };
    const auto move = [](const QString& from, const QString& to) { return std::function<void()>([from, to] { QVERIFY(QDir().rename(from, to)); }); };
    const QString source = room.recordsOf() + "/source.json";
    const QString previous = room.recordsOf() + "/previous.json";
    const auto begin = step(JournalStep::Begin);
    QList<std::function<void()>> steps{[&room, begin] {
        QDir().mkpath(room.trash());
        begin();
    }};
    if (op == JournalOp::Install) return steps << move(room.staging(), room.live()) << step(JournalStep::NewPlaced)
                                                << [source] { writeSourceFile(source, kNew); };
    if (op == JournalOp::Update) {
        if (!first) steps << move(room.previous(), room.trash() + "/previous");
        return steps << step(JournalStep::PreviousTrashed) << move(room.live(), room.previous()) << step(JournalStep::LiveMoved)
                     << move(room.staging(), room.live()) << step(JournalStep::NewPlaced)
                     << [previous] { writeSourceFile(previous, kOld, true); } << [source] { writeSourceFile(source, kNew); };
    }
    steps << move(room.live(), room.trash() + "/live") << step(JournalStep::LiveMoved);
    if (op == JournalOp::Rollback)
        return steps << move(room.previous(), room.live()) << step(JournalStep::NewPlaced)
                     << [source] { writeSourceFile(source, kOld); } << [previous] { QVERIFY(QFile::remove(previous)); };
    return steps << move(room.recordsOf(), room.trash() + "/records") << step(JournalStep::RecordsTrashed);
}

QString stateText(const SwapRoom& room)
{
    QStringList parts;
    const QFileInfo live(room.live());
    if (live.exists() || live.isSymLink()) parts << "L";
    if (!QDir(room.records() + "/.staging").entryList(QDir::AllEntries | QDir::NoDotAndDotDot).isEmpty()) parts << "S";
    if (QFileInfo(room.previous()).isDir()) parts << "P";
    if (QFileInfo(room.recordsOf()).isDir()) parts << "R";
    return parts.join(u' ') + " src=" + recordName(room.recordsOf() + "/source.json") + " prev="
        + recordName(room.recordsOf() + "/previous.json");
}

// 끝 상태의 L·P 판: 새 것이면 그 op를 끝낸 것, 옛 것이면 시작 전과 같아요.
std::pair<QString, QString> expectedVersions(const CrashRow& row)
{
    switch (row.op) {
    case JournalOp::Install: return {row.isNew ? kNew : "-", "-"};
    case JournalOp::Update: return {row.isNew ? kNew : kOld, row.isNew ? kOld : row.first ? "-" : kOlder};
    case JournalOp::Rollback: return {row.isNew ? kOld : kNew, row.isNew ? "-" : kOld};
    case JournalOp::Remove: return {row.isNew ? "-" : kNew, row.isNew ? "-" : kOld};
    }
    return {};
}

// (나) 한 줄: 사실은 "L0 S1 P1 T/live0 T/prev1 R1 M0" 꼴(적지 않은 것은 0)이에요.
struct PlanRow { const char* name; JournalOp op; const char* facts; JournalStep step; const char* recovery; };
const QList<PlanRow> kPlanRows{
    {"K39", JournalOp::Update, "L0 S0 P1 T/prev1 R1", JournalStep::LiveMoved, "P→L, T/previous→P, undone"},
    {"K40", JournalOp::Update, "L0 S0 P1 T/prev0 R1", JournalStep::LiveMoved, "P→L, undone"},
    {"K41", JournalOp::Update, "L1 S1 P0 T/prev1 R1", JournalStep::PreviousTrashed, "T/previous→P, undone"},
    {"K42", JournalOp::Update, "L0 S1 P1 T/prev1 R1", JournalStep::LiveMoved, "S→L, write records, finished"},
    {"K43", JournalOp::Rollback, "L0 P1 T/live1", JournalStep::LiveMoved, "T/live→L, undone"},
    {"K44", JournalOp::Install, "L0 S1", JournalStep::Begin, "undone"},
    {"K45", JournalOp::Remove, "L1", JournalStep::Begin, "undone"},
    {"K46", JournalOp::Update, "L1 S0 P0 T/prev1 R1 M0", JournalStep::PreviousTrashed, "T/previous→P, undone"},
    {"K47", JournalOp::Update, "L0 S1 P0 T/prev1 R1", JournalStep::Begin, "S→L, T/previous→P, write records (previous.json kept), finished"},
    {"K48", JournalOp::Update, "L0 S1 P0 T/prev0 R1", JournalStep::Begin, "S→L, write records (previous.json removed), finished"},
    {"K49", JournalOp::Install, "L1 S0 M0", JournalStep::Begin, "undone"},
    {"K50", JournalOp::Install, "L1 S0 M0", JournalStep::NewPlaced, "write records, finished"},
    {"K51", JournalOp::Update, "L1 S0 P1 M0", JournalStep::LiveMoved, "write records, finished"},
    {"K52", JournalOp::Remove, "L0 R0", JournalStep::LiveMoved, "forget in order.json, finished"},
    {"K53", JournalOp::Update, "L1 S0 P1 T/prev1 R1 M1", JournalStep::PreviousTrashed, "write records, finished"},
    {"K54", JournalOp::Update, "L1 S0 P0 T/prev1 R1 M0", JournalStep::LiveMoved, "T/previous→P, undone"},
    {"K55", JournalOp::Update, "L1 S0 P0 T/prev0 R1 M0", JournalStep::LiveMoved, "undone"},
};

SwapFacts factsOf(const QString& text)
{
    const QStringList tokens = text.split(u' ');
    const auto has = [&tokens](const QString& name) { return tokens.contains(name + "1"); };
    return {has("L"), has("S"), has("P"), has("T/live"), has("T/prev"), has("R"), false, has("M")};
}

QString planText(const Recovery& plan, JournalOp op)
{
    static const QStringList moves{"S→L", "L→P", "P→L", "L→T/live", "P→T/previous", "T/live→L", "T/previous→P", "R→T/records"};
    QStringList parts;
    for (const SwapMove move : plan.moves) parts << moves.at(static_cast<int>(move));
    if (plan.writeRecords) {
        const bool update = op == JournalOp::Update;
        parts << QStringLiteral("write records") + (update && plan.previous == PreviousRecord::Keep ? " (previous.json kept)"
                                                   : update && plan.previous == PreviousRecord::Remove ? " (previous.json removed)" : "");
    }
    if (plan.forgetOrder) parts << "forget in order.json";
    parts << (plan.undone ? "undone" : "finished");
    return parts.join(", ");
}

const QByteArray kJournalBytes(R"({"id":"rtk-status","op":"update","source":{"commit":"bbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbbb",)"
                               R"("installedAt":"2026-12-04T09:30:00+09:00","kind":"release","owner":"gnss-tools","pluginVersion":"2.1.0",)"
                               R"("ref":"v2.1.0","repo":"kgc-rtk","url":"https://github.com/gnss-tools/kgc-rtk","version":1},)"
                               R"("staging":".staging/0123456789abcdef0123456789abcdef","step":"liveMoved",)"
                               R"("trash":".trash/fedcba9876543210fedcba9876543210","version":1})");
QByteArray journalWith(const QString& key, const QJsonValue& value)
{
    QJsonObject object = QJsonDocument::fromJson(kJournalBytes).object();
    object.insert(key, value);
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}
}
class InstallJournalTest : public QObject {
    Q_OBJECT
private slots:
    void test_T13_crash_recovery_data();
    void test_T13_crash_recovery();
    void test_T13_recovery_plan_data();
    void test_T13_recovery_plan();
    void test_T13_parse_journal_data();
    void test_T13_parse_journal();
    void test_T13_remove_tree_data();
    void test_T13_remove_tree();
    void test_T13_junction();
    void test_T13_rollback_source_bytes();
    void test_T13_recover_previous_data();
    void test_T13_recover_previous();
};
void InstallJournalTest::test_T13_crash_recovery_data()
{
    QTest::addColumn<int>("row");
    for (int i = 0; i < kCrashRows.size(); ++i) QTest::newRow(kCrashRows.at(i).name) << i;
}
/** T13 (가): op 넷의 걸음마다 끊긴 상태에서 recover()와 clean()이 늘 옛 것이나 새 것 하나로만 끝내요(섞인 것 없음). */
void InstallJournalTest::test_T13_crash_recovery()
{
    QFETCH(int, row);
    const CrashRow& crash = kCrashRows.at(row);
    SwapRoom room;
    QVERIFY(room.dir.isValid());
    makeBefore(room, crash.op, crash.first);
    Journal journal = journalFor(crash.op);
    const auto steps = handSteps(room, journal, crash.op, crash.first);
    for (int i = 0; i < crash.done; ++i) steps.at(i)();
    InstallJournal swap(room.plugins(), room.records(), nullptr);
    const Recovered result = swap.recover();
    QCOMPARE(result, crash.result);
    // 교체 기록이 없는 줄(K1·K6·K16)의 표 상태는 recover() 바로 뒤의 것이에요(남은 S는 clean()이 지워요).
    if (result == Recovered::NoJournal) QCOMPARE(stateText(room), QString::fromUtf8(crash.state));
    swap.clean();
    if (result != Recovered::NoJournal) QCOMPARE(stateText(room), QString::fromUtf8(crash.state));
    QCOMPARE(leftOver(room), QStringLiteral("nothing"));
    QVERIFY(!swap.pending());
    const auto [live, previous] = expectedVersions(crash);
    QCOMPARE(QFileInfo::exists(room.live()) ? pluginVersion(room.live()) : QStringLiteral("-"), live);
    QCOMPARE(QFileInfo::exists(room.previous()) ? pluginVersion(room.previous()) : QStringLiteral("-"), previous);
    if (crash.op == JournalOp::Remove) {
        const OrderRecord order = parseOrder(readFile(room.records() + "/order.json"));
        QCOMPARE(order.order, crash.isNew ? QStringList({"y"}) : QStringList({"xyz", "y"}));
        QCOMPARE(order.off, crash.isNew ? QStringList() : QStringList({"xyz"}));
    }
}
void InstallJournalTest::test_T13_recovery_plan_data()
{
    QTest::addColumn<int>("row");
    for (int i = 0; i < kPlanRows.size(); ++i) QTest::newRow(kPlanRows.at(i).name) << i;
}
/** T13 (나): 손으로 지우거나 바꾼 폴더와 폴더보다 늦은 step에서도 recoveryPlan이 사실(L·S·P·T·R·liveMatches)과 step으로 옛 것·새 것을 골라요. */
void InstallJournalTest::test_T13_recovery_plan()
{
    QFETCH(int, row);
    const PlanRow& plan = kPlanRows.at(row);
    Journal journal = journalFor(plan.op);
    journal.step = plan.step;
    QCOMPARE(planText(recoveryPlan(journal, factsOf(QString::fromUtf8(plan.facts))), plan.op), QString::fromUtf8(plan.recovery));
}
void InstallJournalTest::test_T13_parse_journal_data()
{
    QTest::addColumn<QByteArray>("json");
    QTest::addColumn<QString>("read");
    QTest::newRow("the journal above") << kJournalBytes << "ok";
    QTest::newRow("op upgrade") << journalWith("op", "upgrade") << "Newer";
    QTest::newRow("step halfway") << journalWith("step", "halfway") << "Newer";
    QTest::newRow("version 2") << journalWith("version", 2) << "Newer";
    QTest::newRow("not JSON") << QByteArray("not json") << "Corrupt";
    QTest::newRow("staging ../../etc") << journalWith("staging", "../../etc") << "Corrupt";
    QTest::newRow("id ../x") << journalWith("id", "../x") << "Corrupt";
    QTest::newRow("id a\\..\\..\\x") << journalWith("id", "a\\..\\..\\x") << "Corrupt";
    QTest::newRow("id C:x") << journalWith("id", "C:x") << "Corrupt";
    // 점으로 시작하는 id는 .staging·.trash 같은 기록 폴더를 가리킬 수 있어요(PM 메모 16).
    QTest::newRow("id .x") << journalWith("id", ".x") << "Corrupt";
    QTest::newRow("remove of folder Gimbal Pad")
        << QByteArray(R"({"id":"Gimbal Pad","op":"remove","step":"begin","trash":".trash/fedcba9876543210fedcba9876543210","version":1})")
        << "ok";
}
/** T13: journal.json은 writeJournal이 쓴 그대로 읽혀요. 새 판(version 2, 모르는 op·step)은 Newer, 망가지거나 경로를 벗어나는 id·staging은 Corrupt예요. */
void InstallJournalTest::test_T13_parse_journal()
{
    QFETCH(QByteArray, json);
    QFETCH(QString, read);
    const auto journal = parseJournal(json);
    QCOMPARE(journal ? QStringLiteral("ok") : journal.error() == JournalRead::Newer ? QStringLiteral("Newer") : QStringLiteral("Corrupt"), read);
    if (journal) QCOMPARE(writeJournal(*journal), json);
}
void InstallJournalTest::test_T13_remove_tree_data()
{
    QTest::addColumn<int>("made");
    QTest::addColumn<bool>("startAtLink");
    for (int i = 1; i <= 4; ++i) QTest::addRow("L%d", i) << i << (i == 2);
}
/** T13 (다): removeTree는 링크(가리키는 폴더·파일, 깨진 링크)를 따라가지 않고 그 항목만 지워요 — outside/의 두 파일이 남아요. */
void InstallJournalTest::test_T13_remove_tree()
{
#ifndef Q_OS_LINUX
    QSKIP("Linux 파일 시스템에서만 돌아요(Windows는 test_T13_junction).");
#endif
    QFETCH(int, made);
    QFETCH(bool, startAtLink);
    SwapRoom room;
    const QString outside = room.dir.filePath("outside");
    writeFile(outside + "/a.txt", "a");
    writeFile(outside + "/b.txt", "b");
    const QString live = room.trash() + "/live";
    QDir().mkpath(made <= 2 ? room.trash() : live);
    if (made <= 2) QVERIFY(QFile::link(outside, live));
    if (made == 3) QVERIFY(QFile::link(outside, live + "/inner") && QFile::link(outside + "/a.txt", live + "/f.qml"));
    if (made == 4) QVERIFY(QFile::link(room.dir.filePath("nowhere"), live + "/gone.qml"));
    QVERIFY(removeTree(startAtLink ? live : room.trash()));
    QCOMPARE(QFileInfo::exists(room.trash()), startAtLink);
    if (startAtLink) QCOMPARE(listing(room.trash()), QString());
    QCOMPARE(listing(outside), QStringLiteral("a.txt b.txt"));
}
/** T13 (Windows): 정션을 따라가지 않고, 읽기 전용 속성의 파일(.git/objects)은 쓰기 권한을 더해 한 번 더 지워요. */
void InstallJournalTest::test_T13_junction()
{
#ifndef Q_OS_WIN
    QSKIP("Windows에서만 돌아요(windows.yml).");
#else
    SwapRoom room;
    const QString outside = room.dir.filePath("outside");
    writeFile(outside + "/a.txt", "a");
    writeFile(outside + "/b.txt", "b");
    QDir().mkpath(room.trash());
    const int made = QProcess::execute(QStringLiteral("cmd"), {QStringLiteral("/c"), QStringLiteral("mklink"), QStringLiteral("/J"),
                                       QDir::toNativeSeparators(room.trash() + "/live"), QDir::toNativeSeparators(outside)});
    if (made != 0) QSKIP("mklink /J를 만들지 못했어요.");
    QVERIFY(removeTree(room.trash()));
    QVERIFY(!QFileInfo::exists(room.trash()));
    QCOMPARE(listing(outside), QStringLiteral("a.txt b.txt"));
    const QString object = room.trash() + "/live/.git/objects/ab/cd";
    writeFile(object, "x");
    QVERIFY(QFile::setPermissions(object, QFile::ReadOwner | QFile::ReadUser));
    QVERIFY(removeTree(room.trash()));
    QVERIFY(!QFileInfo::exists(room.trash()));
#endif
}
/** T13: 되돌리기 run은 source.json을 previous.json에서 keptAt만 뺀 바이트로 쓰고 previous.json을 지워요(PM 메모 18). */
void InstallJournalTest::test_T13_rollback_source_bytes()
{
    SwapRoom room;
    QVERIFY(room.dir.isValid());
    makeBefore(room, JournalOp::Rollback, false);
    InstallJournal swap(room.plugins(), room.records(), nullptr);
    std::optional<kgc::app::errors::Result<void>> done;
    swap.run(journalFor(JournalOp::Rollback), [&done](kgc::app::errors::Result<void> value) { done = value; });
    QTRY_VERIFY_WITH_TIMEOUT(done.has_value(), 5000);
    QVERIFY(done->has_value());
    QCOMPARE(readFile(room.recordsOf() + "/source.json"), writeSource(sourceFor(kOld)));
    QVERIFY(!QFileInfo::exists(room.recordsOf() + "/previous.json"));
}
void InstallJournalTest::test_T13_recover_previous_data()
{
    QTest::addColumn<bool>("trashPrevious");
    QTest::addColumn<QString>("state");
    QTest::newRow("K47 previous.json kept") << true << "L 1.1.0, P 0.9.0, src 1.1.0, prev 0.9.0";
    QTest::newRow("K48 previous.json removed") << false << "L 1.1.0, P -, src 1.1.0, prev -";
}
/** T13: K47·K48의 상태를 recover()로 마쳐요 — T/previous만 있으면 P로 되돌리고 previous.json은 바이트 그대로, 둘 다 없으면 previous.json을 지워요(PM 메모 18). */
void InstallJournalTest::test_T13_recover_previous()
{
    QFETCH(bool, trashPrevious);
    QFETCH(QString, state);
    SwapRoom room;
    QVERIFY(room.dir.isValid());
    makeBefore(room, JournalOp::Update, false);
    const QByteArray previousBytes = readFile(room.recordsOf() + "/previous.json");
    QVERIFY(removeTree(room.live()));
    QDir().mkpath(room.trash());
    if (trashPrevious) QVERIFY(QDir().rename(room.previous(), room.trash() + "/previous"));
    else QVERIFY(removeTree(room.previous()));
    writeFile(room.journal(), writeJournal(journalFor(JournalOp::Update)));
    InstallJournal swap(room.plugins(), room.records(), nullptr);
    QCOMPARE(swap.recover(), Recovered::Finished);
    swap.clean();
    QCOMPARE(finalState(room), state);
    QCOMPARE(readFile(room.recordsOf() + "/previous.json"), trashPrevious ? previousBytes : QByteArray());
    QCOMPARE(leftOver(room), QStringLiteral("nothing"));
}
QTEST_GUILESS_MAIN(InstallJournalTest)
#include "test_T13_install_journal.moc"
