// [0.7.0 5.7 T10] specs/features/0.7.0-mission-code.md
// [0.7.0 7.10 T10] specs/features/0.7.0-mission-code.md
#include "test_T4_mission_rows.h"
#include "MissionWatch.h"
using kgc::mission::CurrentMessage;
using kgc::mission::MissionSyncBundle;
using kgc::mission::MissionWatch;
namespace {
// 넣은 것과 그 뒤의 칸이에요. ret은 돌려준 값(−1 없음, 0 거짓, 1 참)이에요.
struct Line { const char* op; int ret; int row; int total; int state; bool finished; bool rejected; const char* text; bool since; };
struct WatchCase { const char* name; std::uint8_t autopilot; const char* version; QList<Line> lines; };
constexpr bool T = true, F = false;
constexpr const char* kLanding = "Mission rejected: landing missing";
// 넣은 것: "cur s/t/m/i k"(k "-"는 없음), "differs n", "looked n", "uploaded n [keep]", "reached n", "ran", "forget [keep]",
// "text 1|0 글"(afterUpload), "denied 글", "env 홈 모드"(fill의 홈 앎·미션 모드)예요.
const WatchCase kWatches[] = {
    {"W1", kAp, "4.7.2", {{"cur 0/4/2/0 4", 0, 0, 4, 2, F, F, "", F}, {"cur 3/4/3/0 4", 0, 3, 4, 3, F, F, "", F},
                          {"cur 4/4/5/0 4", 0, 4, 4, 5, T, F, "", F}, {"cur 2/4/3/0 4", 0, 2, 4, 3, F, F, "", F},
                          {"cur 4/4/5/0 4", 0, 4, 4, 5, T, F, "", F}}},
    {"W2", kAp, "4.7.2", {{"cur 0/5/2/0 5", 0, 0, 5, 2, F, F, "", F}, {"cur 0/8/2/0 5", 0, 0, 8, 2, F, F, "", F},
                          {"cur 0/8/2/0 5", 1, 0, 8, 2, F, F, "", F}, {"cur 0/8/2/0 -", 0, 0, 8, 2, F, F, "", F},
                          {"looked 0", -1, 0, 8, 2, F, F, "", F}, {"cur 0/8/2/0 8", 0, 0, 8, 2, F, F, "", F},
                          {"cur 0/5/2/0 8", 0, 0, 5, 2, F, F, "", F}, {"cur 0/5/2/0 8", 1, 0, 5, 2, F, F, "", F},
                          {"looked 0", -1, 0, 5, 2, F, F, "", F}, {"cur 0/5/2/0 5", 0, 0, 5, 2, F, F, "", F},
                          {"cur 0/8/2/0 5", 0, 0, 8, 2, F, F, "", F}, {"cur 0/8/2/0 5", 1, 0, 8, 2, F, F, "", F}}},
    {"W3", kAp, "4.4.0", {{"cur 0/0/0/0 4", 0, 0, 0, 0, F, F, "", F}, {"cur 0/0/0/0 4", 1, 0, 0, 0, F, F, "", F},
                          {"looked 0", -1, 0, 0, 0, F, F, "", F}, {"cur 1/0/0/0 4", 0, 0, 0, 0, F, F, "", F},
                          {"cur 2/0/0/0 4", 0, 0, 0, 0, F, F, "", F}, {"cur 3/0/0/0 4", 0, 0, 0, 0, F, F, "", F}}},
    {"W4", kAp, "4.7.2", {{"cur 0/5/2/0 4", 0, 0, 5, 2, F, F, "", F}, {"cur 0/4/2/0 4", 0, 0, 4, 2, F, F, "", F},
                          {"cur 0/5/2/0 4", 0, 0, 5, 2, F, F, "", F}, {"cur 0/5/2/0 -", 0, 0, 5, 2, F, F, "", F},
                          {"cur 0/5/2/0 4", 0, 0, 5, 2, F, F, "", F}, {"cur 0/5/2/0 4", 1, 0, 5, 2, F, F, "", F},
                          {"cur 0/5/2/0 -", 0, 0, 5, 2, F, F, "", F}, {"cur 0/5/2/0 4", 0, 0, 5, 2, F, F, "", F},
                          {"cur 0/5/2/0 4", 0, 0, 5, 2, F, F, "", F}, {"cur 0/6/2/0 4", 1, 0, 6, 2, F, F, "", F}}},
    {"W5", kAp, "4.7.2", {{"cur 3/6/4/0 -", 0, 3, 6, 4, F, F, "", F}, {"cur 4/3/4/0 -", 0, 4, 3, 4, F, F, "", F},
                          {"cur 1/65535/1/0 -", 0, 0, 0, 1, F, F, "", F}, {"cur 0/6/2/0 -", 0, 0, 6, 2, F, F, "", F}}},
    {"W6", kPx4, "1.18.0", {{"looked 11", -1, 0, -1, 0, F, F, "", F}, {"cur 0/5/2/11 5", 0, 1, 5, 2, F, F, "", F},
                            {"cur 0/5/2/12 5", 0, 1, 5, 2, F, F, "", F}, {"cur 0/5/2/12 5", 1, 1, 5, 2, F, F, "", F},
                            {"looked 12", -1, 1, 5, 2, F, F, "", F}, {"cur 0/5/2/12 5", 0, 1, 5, 2, F, F, "", F},
                            {"cur 0/5/2/13 5", 0, 1, 5, 2, F, F, "", F}, {"cur 0/5/2/12 5", 0, 1, 5, 2, F, F, "", F},
                            {"cur 0/5/2/13 5", 0, 1, 5, 2, F, F, "", F}}},
    {"W7", kPx4, "1.18.0", {{"env 1 0", -1, 0, -1, 0, F, F, "", F}, {"uploaded 21", -1, 0, -1, 0, F, F, "", T},
                            {"cur 0/5/1/21 5", 0, 1, 5, 1, F, T, "", T},
                            {"text 1 Mission rejected: takeoff missing", -1, 1, 5, 1, F, T, "Mission rejected: takeoff missing", T},
                            {"env 0 0", -1, 1, 5, 1, F, F, "", T},
                            {"env 1 0", -1, 1, 5, 1, F, T, "Mission rejected: takeoff missing", T},
                            {"cur 0/5/2/21 5", 0, 1, 5, 2, F, F, "", T}, {"cur 0/0/1/0 0", 0, 0, 0, 1, F, F, "", T},
                            {"cur 4/5/5/21 5", 0, 5, 5, 5, T, F, "", T}}},
    {"W8", kPx4, "1.16.2", {{"env 1 1", -1, 0, -1, 0, F, F, "", F}, {"uploaded 31", -1, 0, -1, 0, F, F, "", T},
                            {"cur 4/5/0/31 5", 0, 5, 5, 0, F, F, "", T}, {"reached 4", -1, 5, 5, 0, F, F, "", T},
                            {"env 1 0", -1, 5, 5, 0, T, F, "", T}, {"reached 4", -1, 5, 5, 0, T, F, "", T},
                            {"cur 4/5/0/31 5", 0, 5, 5, 0, T, F, "", T}, {"env 1 1", -1, 5, 5, 0, F, F, "", T},
                            {"cur 0/5/0/31 5", 0, 1, 5, 0, F, F, "", T}, {"env 1 0", -1, 1, 5, 0, F, F, "", T},
                            {"cur 4/5/0/31 5", 0, 5, 5, 0, F, F, "", T}, {"reached 3", -1, 5, 5, 0, F, F, "", T}}},
    {"W9", kPx4, "1.16.2", {{"env 1 0", -1, 0, -1, 0, F, F, "", F}, {"text 0 Geofence violation", -1, 0, -1, 0, F, F, "", F},
                            {"uploaded 41", -1, 0, -1, 0, F, F, "", T}, {"text 1 Mission rejected: landing missing", -1, 0, -1, 0, F, F, kLanding, T},
                            {"cur 0/3/0/41 3", 0, 1, 3, 0, F, F, kLanding, T}, {"text 0 Geofence violation", -1, 1, 3, 0, F, F, kLanding, T},
                            {"forget", -1, 1, 3, 0, F, F, "", T},
                            {"denied Mission start denied! No valid mission", -1, 1, 3, 0, F, F, "Mission start denied! No valid mission", T},
                            {"forget", -1, 1, 3, 0, F, F, "", T}}},
    {"W10", kAp, "4.7.2", {{"uploaded 0", -1, 0, -1, 0, F, F, "", T}, {"cur 0/3/2/0 3", 0, 0, 3, 2, F, F, "", T},
                           {"ran", -1, 0, 3, 2, F, F, "", F}, {"uploaded 0", -1, 0, 3, 2, F, F, "", T}, {"looked 0", -1, 0, 3, 2, F, F, "", T},
                           {"forget", -1, 0, 3, 2, F, F, "", T}, {"ran", -1, 0, 3, 2, F, F, "", F}}},
    {"W11", kGeneric, "", {{"uploaded 0", -1, 0, -1, 0, F, F, "", T}, {"cur 2/3/5/99 3", 0, 3, 3, 5, F, F, "", T},
                           {"reached 2", -1, 3, 3, 5, F, F, "", T}, {"cur 0/3/1/98 3", 0, 1, 3, 1, F, F, "", T},
                           {"cur 0/3/1/98 3", 0, 1, 3, 1, F, F, "", T}}},
    {"W12", kPx4, "", {{"env 1 0", -1, 0, -1, 0, F, F, "", F}, {"cur 2/3/1/7 -", 0, 3, 3, 1, F, F, "", F},
                       {"reached 2", -1, 3, 3, 1, T, F, "", F}, {"forget", -1, 3, 3, 1, F, F, "", F}}},
    {"W13", kPx4, "1.16.2", {{"env 1 0", -1, 0, -1, 0, F, F, "", F}, {"text 0 Mission rejected: no takeoff", -1, 0, -1, 0, F, F, "", F},
                             {"cur 2/3/0/50 -", 0, 3, 3, 0, F, F, "", F}, {"reached 2", -1, 3, 3, 0, T, F, "", F},
                             {"text 1 Mission rejected: landing missing", -1, 3, 3, 0, T, F, kLanding, F},
                             {"uploaded 51 keep", -1, 3, 3, 0, F, F, kLanding, T}, {"looked 51", -1, 3, 3, 0, F, F, kLanding, T},
                             {"forget keep", -1, 3, 3, 0, F, F, kLanding, T}, {"cur 0/3/0/51 3", 0, 1, 3, 0, F, F, kLanding, T},
                             {"reached 0", -1, 1, 3, 0, F, F, kLanding, T}, {"uploaded 52", -1, 1, 3, 0, F, F, "", T}}},
    {"W14", kPx4, "1.18.0", {{"env 1 0", -1, 0, -1, 0, F, F, "", F}, {"text 1 Mission rejected: landing missing", -1, 0, -1, 0, F, F, "", F},
                             {"uploaded 61 keep", -1, 0, -1, 0, F, F, "", T}, {"cur 0/3/1/61 3", 0, 1, 3, 1, F, T, kLanding, T},
                             {"uploaded 62", -1, 1, 3, 1, F, T, "", T}, {"cur 0/3/1/62 3", 0, 1, 3, 1, F, T, "", T}}},
    {"W15", kPx4, "1.16.2", {{"env 1 0", -1, 0, -1, 0, F, F, "", F}, {"uploaded 71", -1, 0, -1, 0, F, F, "", T},
                             {"text 1 Mission rejected: landing missing", -1, 0, -1, 0, F, F, kLanding, T},
                             {"cur 2/3/0/71 -", 0, 3, 3, 0, F, F, kLanding, T}, {"reached 2", -1, 3, 3, 0, T, F, kLanding, T},
                             {"looked 71", -1, 3, 3, 0, T, F, kLanding, T}, {"forget keep", -1, 3, 3, 0, F, F, kLanding, T},
                             {"text 1 Mission rejected: no takeoff", -1, 3, 3, 0, F, F, "Mission rejected: no takeoff", T},
                             {"forget", -1, 3, 3, 0, F, F, "", T}}},
    {"W16", kPx4, "1.16.2", {{"env 1 0", -1, 0, -1, 0, F, F, "", F}, {"uploaded 51", -1, 0, -1, 0, F, F, "", T},
                             {"text 1 Mission rejected: landing missing", -1, 0, -1, 0, F, F, kLanding, T},
                             {"forget", -1, 0, -1, 0, F, F, "", T}, {"uploaded 52 keep", -1, 0, -1, 0, F, F, "", T},
                             {"forget keep", -1, 0, -1, 0, F, F, "", T}}},
    {"W17", kPx4, "1.16.2", {{"differs 5", 0, 0, -1, 0, F, F, "", F}, {"looked 11", -1, 0, -1, 0, F, F, "", F},
                             {"cur 2/5/0/11 -", 0, 3, 5, 0, F, F, "", F}, {"differs 5", 0, 3, 5, 0, F, F, "", F},
                             {"differs 4", 1, 3, 5, 0, F, F, "", F}, {"cur 2/5/0/12 -", 0, 3, 5, 0, F, F, "", F},
                             {"differs 5", 1, 3, 5, 0, F, F, "", F}, {"looked 12", -1, 3, 5, 0, F, F, "", F},
                             {"differs 5", 0, 3, 5, 0, F, F, "", F}}},
    {"W18", kAp, "4.7.2", {{"differs 0", 0, 0, -1, 0, F, F, "", F}, {"cur 0/5/2/9 -", 0, 0, 5, 2, F, F, "", F},
                           {"differs 5", 0, 0, 5, 2, F, F, "", F}, {"differs 6", 1, 0, 5, 2, F, F, "", F},
                           {"cur 1/65535/1/9 -", 0, 0, 0, 1, F, F, "", F}, {"differs 0", 0, 0, 0, 1, F, F, "", F},
                           {"differs 5", 1, 0, 0, 1, F, F, "", F}}},
    // 표에 없는 규칙: 우리 것과 같은 메시지가 해 본 값을 비워, 그 뒤 같은 다른 값이 두 번 오면 다시 받아요(§5.7 C4).
    {"C4-clear", kAp, "4.7.2", {{"cur 0/8/2/0 5", 0, 0, 8, 2, F, F, "", F}, {"cur 0/8/2/0 5", 1, 0, 8, 2, F, F, "", F},
                                {"cur 0/5/2/0 5", 0, 0, 5, 2, F, F, "", F}, {"cur 0/8/2/0 5", 0, 0, 8, 2, F, F, "", F},
                                {"cur 0/8/2/0 5", 1, 0, 8, 2, F, F, "", F}}},
    // 표에 없는 규칙: mission_id가 없는 펌웨어는 해 본 값의 id를 0으로 봐서 id만 다른 메시지로 되풀이하지 않아요(§5.7 C6).
    {"C6-id0", kAp, "4.7.2", {{"cur 0/8/2/1 5", 0, 0, 8, 2, F, F, "", F}, {"cur 0/8/2/1 5", 1, 0, 8, 2, F, F, "", F},
                              {"cur 0/8/2/2 5", 0, 0, 8, 2, F, F, "", F}, {"cur 0/8/2/2 5", 0, 0, 8, 2, F, F, "", F}}},
    // 표에 없는 규칙: 참을 돌려줄 때 다름 셈이 0이 되어, 다른 값 하나만으로는 다시 받지 않아요(§5.7 C7).
    {"C7-reset", kAp, "4.7.2", {{"cur 0/8/2/0 5", 0, 0, 8, 2, F, F, "", F}, {"cur 0/8/2/0 5", 1, 0, 8, 2, F, F, "", F},
                                {"cur 0/9/2/0 5", 0, 0, 9, 2, F, F, "", F}}},
    // 표에 없는 규칙: 거부라고 말하는 동안의 글은 마지막 거부 글이라, 보낸 창 밖에서 온 글도 보여요(§5.7 F4 "rejected면 마지막 거부 글").
    {"F4-text", kPx4, "1.18.0", {{"uploaded 21", -1, 0, -1, 0, F, F, "", T}, {"cur 0/5/1/21 5", 0, 1, 5, 1, F, T, "", T},
                                 {"text 0 Mission rejected: takeoff missing", -1, 1, 5, 1, F, T, "Mission rejected: takeoff missing", T}}},
};
// 넣은 것 하나를 감시에 넣고 돌려준 값(없으면 −1)을 내요. env는 홈 앎·미션 모드를 바꿔요.
int apply(MissionWatch& watch, const QString& op, bool& home, bool& mode)
{
    const QString name = op.section(' ', 0, 0);
    const QString rest = op.section(' ', 1);
    if (name == QLatin1String("cur")) {
        const QStringList values = rest.section(' ', 0, 0).split('/');
        const QString known = rest.section(' ', 1, 1);
        const CurrentMessage message{values.at(0).toInt(), values.at(1).toInt(), values.at(2).toInt(), values.at(3).toUInt()};
        return watch.current(message, known == QLatin1String("-") ? std::nullopt : std::optional<int>(known.toInt())) ? 1 : 0;
    }
    if (name == QLatin1String("differs")) return watch.differs(rest.toInt()) ? 1 : 0;
    const bool keep = rest.endsWith(QLatin1String("keep"));
    if (name == QLatin1String("looked")) watch.looked(rest.toUInt());
    else if (name == QLatin1String("uploaded")) watch.uploaded(rest.section(' ', 0, 0).toUInt(), keep);
    else if (name == QLatin1String("reached")) watch.reached(rest.toInt());
    else if (name == QLatin1String("ran")) watch.ran();
    else if (name == QLatin1String("forget")) watch.forget(keep);
    else if (name == QLatin1String("text")) watch.vehicleText(rest.section(' ', 1), rest.section(' ', 0, 0) == QLatin1String("1"));
    else if (name == QLatin1String("denied")) watch.startDenied(rest);
    else if (name == QLatin1String("env")) {
        home = rest.section(' ', 0, 0) == QLatin1String("1");
        mode = rest.section(' ', 1, 1) == QLatin1String("1");
    } else {
        qFatal("Bad watch op");
    }
    return -1;
}
}
class MissionWatchTest : public QObject {
    Q_OBJECT
private slots:
    void test_T10_watch_data() { addRows(kWatches); }
    /** T10: MISSION_CURRENT의 기억 — 되받기 판단(두 번 잇달아 다르면, 해 본 값은 한 번), 목록과 다름, 끝남·거부, 거부 글의 창, 보낸 뒤 안 남(C1~C9 F1~F4, §7.10). */
    void test_T10_watch()
    {
        QFETCH(int, index);
        const WatchCase& c = kWatches[index];
        MissionWatch watch(rulesFor(c.autopilot));
        bool home = true;
        bool mode = false;
        const QString version = QString::fromLatin1(c.version);
        const MissionSyncBundle first = watch.fill({}, home, mode, version);
        QCOMPARE(first.currentRow, 0);
        QCOMPARE(first.total, -1);
        QVERIFY(!first.finished && !first.rejected && first.rejectText.isEmpty());
        for (const Line& line : c.lines) {
            const QString op = QString::fromLatin1(line.op);
            const int ret = apply(watch, op, home, mode);
            const MissionSyncBundle got = watch.fill({}, home, mode, version);
            const QString where = op + QStringLiteral(" → %1 %2/%3/%4 f%5 r%6 '%7' s%8").arg(ret).arg(got.currentRow).arg(got.total)
                .arg(got.missionState).arg(got.finished).arg(got.rejected).arg(got.rejectText).arg(watch.uploadedSinceRun());
            QVERIFY2(ret == line.ret && got.currentRow == line.row && got.total == line.total && got.missionState == line.state
                         && got.finished == line.finished && got.rejected == line.rejected
                         && got.rejectText == QString::fromLatin1(line.text) && watch.uploadedSinceRun() == line.since,
                     qPrintable(where));
        }
    }
    /** T10: fill은 state·count를 받은 그대로 둬요(§5.7 fill). */
    void test_T10_fill_keeps_state()
    {
        MissionWatch watch(rulesFor(kAp));
        MissionSyncBundle sync;
        sync.state = 2;
        sync.count = 7;
        const MissionSyncBundle got = watch.fill(sync, true, false, QStringLiteral("4.7.2"));
        QCOMPARE(got.state, 2);
        QCOMPARE(got.count, 7);
    }
};
QTEST_GUILESS_MAIN(MissionWatchTest)
#include "test_T10_mission_watch.moc"
