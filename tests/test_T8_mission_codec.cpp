// [0.7.0 5.4 T8] specs/features/0.7.0-mission-code.md
// [0.7.0 7.8.1 7.8.2 7.8.5 T8] specs/features/0.7.0-mission-code.md
#include "test_T8_mission_codec.h"
#include <kgc/mission/Errors.h>
using kgc::mission::MissionError;
namespace {
// 7.8.1의 기대값이에요(첫 항목만 current 1).
Wires expectedA(std::uint8_t autopilot)
{
    Wires wires = autopilot == kAp
        ? wiresText(QStringLiteral(
              "0 16 f0 [0, 0, 0, 0] 351587000, 1291604000, 3 / 1 22 f3 [0, 0, 0, 0] 351587000, 1291604000, 30.002 / "
              "2 16 f0 [5, 0, 0, 0] 351591658, 1291611946, 60.002 / 3 178 f2 [1, 5, -1, 0] 0, 0, 0 / "
              "4 177 f2 [2, 1, 0, 0] 0, 0, 0 / 5 20 f2 [0, 0, 0, 0] 0, 0, 0"))
        : wiresText(QStringLiteral(
              "0 22 f3 [0, 0, 0, nan] 351587000, 1291604000, 30 / 1 16 f0 [5, 0, 0, nan] 351591658, 1291611946, 60 / "
              "2 178 f2 [1, 5, -1, 0] 0, 0, 0 / 3 177 f2 [1, 1, 0, 0] 0, 0, 0 / 4 20 f2 [0, 0, 0, 0] 0, 0, 0"));
    wires[0].current = 1;
    return wires;
}
Wires encoded(std::uint8_t autopilot, const MissionPlan& plan)
{
    const auto wires = encodeMission(rulesFor(autopilot), plan);
    if (!wires) qFatal("Unexpected refusal");
    return *wires;
}
struct FormCase { const char* name; std::uint8_t autopilot; const char* item; const char* wire; };
// 7.8.2: plan(항목 하나)의 마지막 선 항목("f틀 [p1, p2, p3, p4] x, y, z")이에요.
const FormCase kForms[] = {
    {"AP 50", kAp, "16 f3 [0, 0, 0, nan] 35.1591658, 129.1611946, 50", "f3 [0, 0, 0, 0] 351591658, 1291611946, 50.002"},
    {"AP 30.25", kAp, "16 f3 [0, 0, 0, nan] 35.1591658, 129.1611946, 30.25", "f3 [0, 0, 0, 0] 351591658, 1291611946, 30.252"},
    {"AP 50.004", kAp, "16 f3 [0, 0, 0, nan] 35.1591658, 129.1611946, 50.004", "f3 [0, 0, 0, 0] 351591658, 1291611946, 50.002"},
    {"AP 50.006", kAp, "16 f3 [0, 0, 0, nan] 35.1591658, 129.1611946, 50.006", "f3 [0, 0, 0, 0] 351591658, 1291611946, 50.012"},
    {"AP -5.5", kAp, "16 f3 [0, 0, 0, nan] 35.1591658, 129.1611946, -5.5", "f3 [0, 0, 0, 0] 351591658, 1291611946, -5.502"},
    {"AP 0", kAp, "16 f3 [0, 0, 0, nan] 35.1591658, 129.1611946, 0", "f3 [0, 0, 0, 0] 351591658, 1291611946, 0.002"},
    {"AP 0.5", kAp, "16 f3 [0, 0, 0, nan] 35.1591658, 129.1611946, 0.5", "f3 [0, 0, 0, 0] 351591658, 1291611946, 0.502"},
    {"AP 6000", kAp, "16 f3 [0, 0, 0, nan] 35.1591658, 129.1611946, 6000", "f3 [0, 0, 0, 0] 351591658, 1291611946, 6000.002"},
    {"PX4 50.004", kPx4, "16 f3 [0, 0, 0, nan] 35.1591658, 129.1611946, 50.004", "f3 [0, 0, 0, nan] 351591658, 1291611946, 50.004"},
    {"PX4 0.5", kPx4, "16 f3 [0, 0, 0, nan] 35.1591658, 129.1611946, 0.5", "f3 [0, 0, 0, nan] 351591658, 1291611946, 0.5"},
    {"PX4 6000", kPx4, "16 f3 [0, 0, 0, nan] 35.1591658, 129.1611946, 6000", "f3 [0, 0, 0, nan] 351591658, 1291611946, 6000"},
    {"AP f11", kAp, "16 f11 [0, 0, 0, 0] 35.1591658, 129.1611946, 50", "f10 [0, 0, 0, 0] 351591658, 1291611946, 50.002"},
    {"AP 17 f6", kAp, "17 f6 [0, 0, -30.5, nan] -33.8688197, -70.6692655, 50", "f3 [0, 0, -30.5, 0] -338688197, -706692655, 50.002"},
    {"AP 82 f5", kAp, "82 f5 [1, nan, 0, 0] 35.1591658, 129.1611946, 50", "f0 [1, 0, 0, 0] 351591658, 1291611946, 50.002"},
    {"AP 178 f3", kAp, "178 f3 [1, 5, -1, nan] 9, 9, 9", "f2 [1, 5, -1, 0] 9, 9, 9"},
    {"PX4 178 f3", kPx4, "178 f3 [1, 5, -1, 0] 0, 0, 0", "f2 [1, 5, -1, 0] 0, 0, 0"},
    {"PX4 16 f6", kPx4, "16 f6 [0, 0, 0, 90] 35.1591658, 129.1611946, 50", "f3 [0, 0, 0, 90] 351591658, 1291611946, 50"},
};
// 7.8.5의 한 칸: 오류가 있으면 그 오류와 줄, 없으면 성공과 항목 수예요.
struct Outcome { std::optional<MissionError> error; int value; };
struct RefusalCase { const char* name; void (*change)(MissionPlan&); Outcome ap, px4, generic; };
void setItem(MissionPlan& plan, qsizetype index, const char* text)
{
    plan.entries[index].item = itemText(QString::fromLatin1(text));
    plan.places[index].known = knownPlace(plan.entries[index].item.param5, plan.entries[index].item.param6);
    plan.places[index].latDeg = plan.entries[index].item.param5;
    plan.places[index].lonDeg = plan.entries[index].item.param6;
}
constexpr auto kLocked = MissionError::LockedItem;
constexpr auto kNoTakeoff = MissionError::NoTakeoffPoint;
constexpr auto kNoPosition = MissionError::NoPosition;
constexpr auto kJump = MissionError::JumpTarget;
const RefusalCase kRefusals[] = {
    {"N1", [](MissionPlan& p) { p.entries[1].locked = true; }, {kLocked, 2}, {kLocked, 2}, {kLocked, 2}},
    {"N2", [](MissionPlan& p) { setAutomatic(p, 0, kNaN, kNaN); }, {{}, 6}, {kNoTakeoff, 1}, {kNoTakeoff, 1}},
    {"N3", [](MissionPlan& p) { setItem(p, 1, "16 f0 [5, 0, 0, nan] 0, 0, 60"); }, {{}, 6}, {kNoPosition, 2}, {kNoPosition, 2}},
    {"N4", [](MissionPlan& p) { setItem(p, 1, "16 f0 [5, 0, 0, nan] nan, 129.1611946, 60"); }, {{}, 6}, {kNoPosition, 2}, {kNoPosition, 2}},
    {"N5", [](MissionPlan& p) { setItem(p, 1, "16 f0 [5, 0, 0, nan] 35.1591658, 129.1611946, nan"); }, {kNoPosition, 2}, {kNoPosition, 2}, {kNoPosition, 2}},
    {"N6", [](MissionPlan& p) { p.entries[3].jumpTarget = 0; }, {kJump, 4}, {kJump, 4}, {kJump, 4}},
    {"N7", [](MissionPlan& p) { p.entries[3].jumpTarget = kMissingId; }, {kJump, 4}, {kJump, 4}, {kJump, 4}},
    {"N8", [](MissionPlan& p) { setItem(p, 4, "85 f3 [0, 0, 0, nan] nan, nan, 0"); }, {{}, 6}, {kNoPosition, 5}, {kNoPosition, 5}},
    {"N9", [](MissionPlan& p) { setItem(p, 4, "21 f3 [0, 0, 0, nan] nan, nan, 0"); setAutomatic(p, 4, kNaN, kNaN); }, {{}, 6}, {kNoPosition, 5}, {kNoPosition, 5}},
    {"N10", [](MissionPlan& p) { setItem(p, 4, "195 f3 [0, 0, 0, 0] 0, 0, 0"); }, {{}, 6}, {{}, 5}, {{}, 5}},
    {"N11", [](MissionPlan& p) { setItem(p, 2, "16 f10 [0, 0, 0, nan] 35.1591658, 129.1611946, nan"); }, {kNoPosition, 3}, {kNoPosition, 3}, {kNoPosition, 3}},
    {"N12", [](MissionPlan& p) { setItem(p, 2, "178 f2 [1, 5, -1, 0] 0, 0, nan"); }, {{}, 6}, {{}, 5}, {{}, 5}},
    {"N13", [](MissionPlan& p) { setItem(p, 1, "16 f0 [5, 0, 0, nan] 35.1591658, 129.1611946, nan"); p.entries[2].locked = true; },
     {kNoPosition, 2}, {kNoPosition, 2}, {kNoPosition, 2}},
    {"N14", [](MissionPlan& p) { p.entries[1].item.param7 = 0.5; p.entries[0].item.param7 = 9000; }, {{}, 6}, {{}, 5}, {{}, 5}},
    {"N15", [](MissionPlan& p) { p = planOf({}); }, {{}, 1}, {{}, 0}, {{}, 0}},
    // 표에 없는 규칙: 1번 줄로 가는 점프도 대상이 있으니 막지 않아요(§5.4 E4 "0이거나 없는 id"만 JumpTarget).
    {"E4-row1", [](MissionPlan& p) { p.entries[3].jumpTarget = p.entries[0].id; }, {{}, 6}, {{}, 5}, {{}, 5}},
    // 표에 없는 규칙: 자리를 모르는 84도 NoTakeoffPoint예요(§5.4 E8 "22·84").
    {"E8-84", [](MissionPlan& p) { setItem(p, 0, "84 f3 [0, 0, 0, nan] nan, nan, 30"); setAutomatic(p, 0, kNaN, kNaN); },
     {{}, 6}, {kNoTakeoff, 1}, {kNoTakeoff, 1}},
    // 표에 없는 규칙: 자리를 모르는 17·19·31도 NoPosition이에요(§5.4 E8 "16·17·19·21·31·85").
    {"E8-17", [](MissionPlan& p) { setItem(p, 1, "17 f0 [0, 0, 0, nan] nan, nan, 60"); }, {{}, 6}, {kNoPosition, 2}, {kNoPosition, 2}},
    {"E8-19", [](MissionPlan& p) { setItem(p, 1, "19 f0 [5, 0, 0, nan] nan, nan, 60"); }, {{}, 6}, {kNoPosition, 2}, {kNoPosition, 2}},
    {"E8-31", [](MissionPlan& p) { setItem(p, 1, "31 f0 [1, 0, 0, nan] nan, nan, 60"); }, {{}, 6}, {kNoPosition, 2}, {kNoPosition, 2}},
    // 표에 없는 규칙: 한 줄 안에서는 E8이 E9보다 먼저라, 자리도 고도도 모르는 이륙은 NoTakeoffPoint예요(홈이 항목인 펌웨어는 E9)(§5.4 차례).
    {"E8-E9", [](MissionPlan& p) { setItem(p, 0, "22 f3 [0, 0, 0, nan] nan, nan, nan"); setAutomatic(p, 0, kNaN, kNaN); },
     {kNoPosition, 1}, {kNoTakeoff, 1}, {kNoTakeoff, 1}},
    // 표에 없는 규칙: 틀이 도가 아닌(2) 자리 명령은 자리 항목이 아니라 (0, 0)이어도 나가요(§5.4 "자리 항목" = 틀이 usesDegrees).
    {"E8-frame2", [](MissionPlan& p) { setItem(p, 1, "16 f2 [5, 0, 0, nan] 0, 0, 60"); }, {{}, 6}, {{}, 5}, {{}, 5}},
};
}
class MissionCodecTest : public QObject {
    Q_OBJECT
private slots:
    /** T8: 목록 A의 선 항목 — 홈 항목(ArduPilot), seq 차례, 첫 항목만 current, 점프의 기체 번호, 0.002 보정, 자동 자리(E1 E2 E4 E5 E6 E7, §7.8.1). */
    void test_T8_encode_list_a()
    {
        for (const std::uint8_t autopilot : {kAp, kPx4, kGeneric}) {
            const Wires got = encoded(autopilot, listA());
            const Wires want = expectedA(autopilot == kGeneric ? kPx4 : autopilot);
            QVERIFY2(sameWires(got, want), qPrintable(wiresDescribe(got)));
        }
    }
    /** T8: ArduPilot 홈 항목 0은 H를 모르면 0·0·0, 고도만 알면 0·0·고도, 고도만 모르면 자리·0이에요(E1, §7.8.1). */
    void test_T8_encode_home()
    {
        const struct { PlanPlace home; std::int32_t x, y; float z; } cases[] = {
            {{kNaN, kNaN, kNaN}, 0, 0, 0}, {{kNaN, kNaN, 12.5}, 0, 0, 12.5F}, {{35.1587, 129.1604, kNaN}, 351587000, 1291604000, 0},
        };
        for (const auto& c : cases) {
            MissionPlan plan = listA();
            plan.home = c.home;
            Wires want = expectedA(kAp);
            want[0].x = c.x;
            want[0].y = c.y;
            want[0].z = c.z;
            const Wires got = encoded(kAp, plan);
            QVERIFY2(sameWires(got, want), qPrintable(wiresDescribe(got)));
        }
    }
    /** T8: 점프의 param1은 대상 줄의 기체 번호이고, 대상 줄이 사라지면 JumpTarget과 그 줄이에요(E4, §7.8.1 점프). */
    void test_T8_encode_jump()
    {
        MissionPlan plan = listA();
        plan.entries.insert(1, MissionEntry{});
        plan.entries[1].id = 6;
        plan.entries[1].item = itemText(QStringLiteral("16 f3 [0, 0, 0, nan] 35.159, 129.16, 50"));
        plan.places.insert(1, RowPlace{true, 35.159, 129.16, kNaN, false, false, false});
        const Wires ap = encoded(kAp, plan);
        QCOMPARE(int(ap.at(5).command), 177);
        QCOMPARE(ap.at(5).param1, 3.0F);
        const Wires px4 = encoded(kPx4, plan);
        QCOMPARE(int(px4.at(4).command), 177);
        QCOMPARE(px4.at(4).param1, 2.0F);
        plan.entries.removeAt(2);
        plan.places.removeAt(2);
        for (const std::uint8_t autopilot : {kAp, kPx4}) {
            const auto refused = encodeMission(rulesFor(autopilot), plan);
            QVERIFY(!refused);
            QCOMPARE(refused.error().error, kgc::mission::make(MissionError::JumpTarget));
            QCOMPARE(refused.error().row, 4);
        }
    }
    void test_T8_wire_form_data() { addRows(kForms); }
    /** T8: 보내는 꼴은 틀을 맞추고 ArduPilot은 NaN을 0으로, 고도를 cm로 반올림해 0.002를 더하며 PX4는 수를 바꾸지 않아요(E6 E7, §7.8.2). */
    void test_T8_wire_form()
    {
        QFETCH(int, index);
        const FormCase& c = kForms[index];
        const Item item = itemText(QString::fromLatin1(c.item));
        const Wires got = encoded(c.autopilot, planOf({item}));
        MissionWire want = wireText(QStringLiteral("%1 %2 %3").arg(got.size() - 1).arg(item.command).arg(QString::fromLatin1(c.wire)));
        want.current = got.size() == 1 ? 1 : 0;
        QVERIFY2(sameWire(got.last(), want), qPrintable(wireDescribe(got.last())));
    }
    /** T8: 줄의 autocontinue가 그대로 가고, 자동인데 모르는 자리는 item의 값, 틀이 도가 아니면 자동 자리를 넣지 않아요(E5 E7, §7.8.2 끝 문단). */
    void test_T8_wire_form_rows()
    {
        MissionPlan plan = listA();
        plan.entries[1].item.autocontinue = false;
        QCOMPARE(int(encoded(kPx4, plan).at(1).autocontinue), 0);
        plan = listA();
        setAutomatic(plan, 0, kNaN, kNaN);
        plan.entries[0].item.param5 = 35.16;
        plan.entries[0].item.param6 = 129.17;
        QCOMPARE(encoded(kAp, plan).at(1).x, 351600000);
        QCOMPARE(encoded(kAp, plan).at(1).y, 1291700000);
        plan.entries[0].item.param5 = 0;
        plan.entries[0].item.param6 = 0;
        QCOMPARE(encoded(kAp, plan).at(1).x, 0);
        QCOMPARE(encoded(kAp, plan).at(1).y, 0);
        plan = listA();
        plan.entries[0].item = itemText(QStringLiteral("22 f2 [0, 0, 0, 0] 0, 0, 30"));
        const MissionWire wire = encoded(kAp, plan).at(1);
        QCOMPARE(int(wire.frame), 2);
        QCOMPARE(wire.x, 0);
        QCOMPARE(wire.y, 0);
        QCOMPARE(wire.z, 30.0F);
    }
    void test_T8_refusals_data() { addRows(kRefusals); }
    /** T8: 보낼 수 없는 줄 — 패턴, 점프 대상, 이륙 자리·위치·고도 모름. 줄 차례로 처음 걸린 줄이 이기고 고도의 크기는 막지 않아요(E3 E8 E9 E10 E11, §7.8.5). */
    void test_T8_refusals()
    {
        QFETCH(int, index);
        const RefusalCase& c = kRefusals[index];
        const std::pair<std::uint8_t, Outcome> firmwares[] = {{kAp, c.ap}, {kPx4, c.px4}, {kGeneric, c.generic}};
        for (const auto& [autopilot, want] : firmwares) {
            MissionPlan plan = listA();
            c.change(plan);
            const auto got = encodeMission(rulesFor(autopilot), plan);
            if (want.error) {
                QVERIFY2(!got, qPrintable(QString::number(autopilot)));
                QCOMPARE(got.error().error, kgc::mission::make(*want.error));
                QCOMPARE(got.error().row, want.value);
            } else {
                QVERIFY2(got, qPrintable(QString::number(autopilot)));
                QCOMPARE(int(got->size()), want.value);
            }
        }
    }
};
QTEST_GUILESS_MAIN(MissionCodecTest)
#include "test_T8_mission_codec.moc"
