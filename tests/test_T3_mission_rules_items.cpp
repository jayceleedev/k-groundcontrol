// [0.7.0 7.3.4 7.3.5 7.3.8 T3] specs/features/0.7.0-mission-code.md
#include "test_T3_mission_rules.h"
using kgc::vehicle::firmware::usesDegrees;
namespace {
// 표의 P예요(선 위의 x·y).
constexpr std::int64_t kX = 351591658, kY = 1291611946;
constexpr std::int64_t kMaxInt = std::numeric_limits<std::int32_t>::max(), kMinInt = std::numeric_limits<std::int32_t>::min();
// roundTrips가 거짓인 줄은 되받아 다시 보내면 달라져요.
struct Wire { const char* name; std::uint8_t autopilot; Item item; Item want; bool roundTrips = true; };
struct Received { const char* name; std::uint8_t autopilot; std::uint16_t command; std::uint8_t frame; std::array<double, 4> params;
                  std::int64_t x; std::int64_t y; double z; Item want; };
// 항목은 {명령, 틀, param1~4, param5·6, param7(, autocontinue)}예요.
const Wire kWires[] = {
    {"w1", kAp, {16, 3, 5, 0, 0, N, kLat, kLon, 50}, {16, 3, 5, 0, 0, 0, kLat, kLon, 50.002}},
    {"w2", kAp, {16, 6, 5, 0, 0, N, kLat, kLon, 50}, {16, 3, 5, 0, 0, 0, kLat, kLon, 50.002}},
    {"w3", kAp, {16, 0, 5, 0, 0, N, kLat, kLon, 50}, {16, 0, 5, 0, 0, 0, kLat, kLon, 50.002}},
    {"w4", kAp, {16, 5, 5, 0, 0, N, kLat, kLon, 50}, {16, 0, 5, 0, 0, 0, kLat, kLon, 50.002}},
    {"w5", kAp, {16, 10, 5, 0, 0, N, kLat, kLon, 50}, {16, 10, 5, 0, 0, 0, kLat, kLon, 50.002}},
    {"w6", kAp, {16, 11, 5, 0, 0, N, kLat, kLon, 50}, {16, 10, 5, 0, 0, 0, kLat, kLon, 50.002}},
    {"w7", kAp, {16, 3, 0, 0, 0, N, kLat, kLon, 1.05}, {16, 3, 0, 0, 0, 0, kLat, kLon, 1.052}},
    {"w8", kAp, {16, 3, 0, 0, 0, N, kLat, kLon, 1.054}, {16, 3, 0, 0, 0, 0, kLat, kLon, 1.052}},
    {"w9", kAp, {16, 0, 0, 0, 0, N, kLat, kLon, -12.3}, {16, 0, 0, 0, 0, 0, kLat, kLon, -12.302}},
    {"w10", kAp, {16, 3, 0, 0, 0, N, kLat, kLon, 5000}, {16, 3, 0, 0, 0, 0, kLat, kLon, 5000.002}},
    {"w11", kAp, {16, 3, 0, 0, 0, N, kLat, kLon, 30.5, false}, {16, 3, 0, 0, 0, 0, kLat, kLon, 30.502, false}},
    {"w12", kAp, {21, 3, 0, 0, 0, N, kLat, kLon, 0}, {21, 3, 0, 0, 0, 0, kLat, kLon, 0.002}},
    {"w13", kAp, {22, 3, 15, N, N, N, N, N, 50}, {22, 3, 15, 0, 0, 0, 0, 0, 50.002}},
    {"w14", kAp, {30, 3, 1, 0, 0, 0, 0, 0, 100}, {30, 3, 1, 0, 0, 0, 0, 0, 100.002}},
    {"w15", kAp, {178, 3, 1, 5.5, -1, 0, 0, 0, 0}, {178, 2, 1, 5.5, -1, 0, 0, 0, 0}},
    {"w16", kAp, {178, 2, 1, 5, N, N, N, N, N}, {178, 2, 1, 5, 0, 0, 0, 0, 0}},
    {"w17", kAp, {189, 2, 0, 0, 0, 0, 0, 0, 0}, {189, 2, 0, 0, 0, 0, 0, 0, 0}},
    {"w18", kAp, {16, 2, 0, 0, 0, 0, 351591658, 1291611946, 30.05}, {16, 2, 0, 0, 0, 0, 351591658, 1291611946, 30.05}},
    {"w19", kAp, {42702, 2, 5, 10, 20, 1.5, 7, 8, 0}, {42702, 2, 5, 10, 20, 1.5, 7, 8, 0}},
    {"w20", kAp, {4501, 3, 0, 0, 0, 0, 47.3977, 8.5456, 50}, {4501, 2, 0, 0, 0, 0, 47.3977, 8.5456, 50}},
    {"w21", kPx4, {16, 3, 5, 0, 0, N, kLat, kLon, 50}, {16, 3, 5, 0, 0, N, kLat, kLon, 50}},
    {"w22", kPx4, {16, 6, 5, 0, 0, N, kLat, kLon, 50}, {16, 3, 5, 0, 0, N, kLat, kLon, 50}},
    {"w23", kPx4, {16, 0, 5, 0, 0, N, kLat, kLon, 50}, {16, 0, 5, 0, 0, N, kLat, kLon, 50}},
    {"w24", kPx4, {16, 5, 5, 0, 0, N, kLat, kLon, 50}, {16, 0, 5, 0, 0, N, kLat, kLon, 50}},
    {"w25", kPx4, {16, 10, 5, 0, 0, N, kLat, kLon, 50}, {16, 10, 5, 0, 0, N, kLat, kLon, 50}},
    {"w26", kPx4, {16, 11, 5, 0, 0, N, kLat, kLon, 50}, {16, 10, 5, 0, 0, N, kLat, kLon, 50}},
    {"w27", kPx4, {16, 3, 0, 0, 0, 90, kLat, kLon, 1.05}, {16, 3, 0, 0, 0, 90, kLat, kLon, 1.05}},
    {"w28", kPx4, {22, 3, 15, 0, 0, N, 35.1587, 129.1604, 50}, {22, 3, 15, 0, 0, N, 35.1587, 129.1604, 50}},
    {"w29", kPx4, {4501, 3, 0, 0, 0, 0, 47.3977, 8.5456, 50}, {4501, 3, 0, 0, 0, 0, 47.3977, 8.5456, 50}},
    {"w30", kPx4, {30, 3, 1, 0, 0, 0, 0, 0, 100}, {30, 2, 1, 0, 0, 0, 0, 0, 100}},
    {"w31", kPx4, {187, 2, 0.5, N, N, N, N, N, N}, {187, 2, 0.5, N, N, N, N, N, N}},
    {"w32", kPx4, {178, 3, 1, 5.5, -1, 0, 0, 0, 0}, {178, 2, 1, 5.5, -1, 0, 0, 0, 0}},
    {"w33", kPx4, {189, 3, 0, 0, 0, 0, 47.3977, 8.5456, 0}, {189, 2, 0, 0, 0, 0, 47.3977, 8.5456, 0}},
    {"w34", kGeneric, {16, 6, 5, 0, 0, N, kLat, kLon, 1.05}, {16, 3, 5, 0, 0, N, kLat, kLon, 1.05}},
    {"w35", kGeneric, {30, 3, 1, 0, 0, 0, 0, 0, 100}, {30, 2, 1, 0, 0, 0, 0, 0, 100}},
    {"w36", kAp, {178, 1, 1, 5, -1, 0, 0, 0, 0}, {178, 1, 1, 5, -1, 0, 0, 0, 0}, false},
    {"w37", kPx4, {178, 1, 1, 5, -1, 0, 0, 0, 0}, {178, 1, 1, 5, -1, 0, 0, 0, 0}},
    // 표의 벡터가 보지 않는 줄: 칸마다 NaN → 0, 반올림은 0에서 먼 쪽, 보정의 부호는 cm의 부호, cm 보정은 틀 0·3·10뿐이고
    // autocontinue는 펌웨어와 상관없이 그대로예요(§3.7).
    {"3.7 all NaN", kAp, {16, 3, N, N, N, N, N, N, N}, {16, 3, 0, 0, 0, 0, 0, 0, 0.002}},
    {"3.7 round half", kAp, {16, 3, 0, 0, 0, 0, kLat, kLon, 0.125}, {16, 3, 0, 0, 0, 0, kLat, kLon, 0.132}},
    {"3.7 round half below 0", kAp, {16, 3, 0, 0, 0, 0, kLat, kLon, -0.125}, {16, 3, 0, 0, 0, 0, kLat, kLon, -0.132}},
    {"3.7 sign of cm", kAp, {16, 3, 0, 0, 0, 0, kLat, kLon, -0.004}, {16, 3, 0, 0, 0, 0, kLat, kLon, 0.002}},
    {"3.7 place in frame 1", kAp, {16, 1, 0, 0, 0, 0, 1, 2, 3}, {16, 1, 0, 0, 0, 0, 1, 2, 3}},
    {"3.7 place in frame 2", kAp, {16, 2, 0, 0, 0, 0, 351591658, 1291611946, 30.056}, {16, 2, 0, 0, 0, 0, 351591658, 1291611946, 30.056}, false},
    {"3.7 PX4 autocontinue", kPx4, {16, 6, 0, 0, 0, N, kLat, kLon, 50, false}, {16, 3, 0, 0, 0, N, kLat, kLon, 50, false}},
};
const Received kReceived[] = {
    {"r1", kAp, 16, 3, {5, 0, 0, 0}, kX, kY, 50, {16, 3, 5, 0, 0, N, kLat, kLon, 50}},
    {"r2", kAp, 16, 0, {5, 0, 0, 0}, kX, kY, 50.002, {16, 0, 5, 0, 0, N, kLat, kLon, 50}},
    {"r3", kAp, 16, 3, {0, 0, 0, 0}, kX, kY, 1.05, {16, 3, 0, 0, 0, N, kLat, kLon, 1.05}},
    {"r4", kAp, 16, 10, {0, 0, 0, 0}, kX, kY, 121.92, {16, 10, 0, 0, 0, N, kLat, kLon, 121.92}},
    {"r5", kAp, 16, 6, {0, 0, 0, 0}, kX, kY, 30, {16, 3, 0, 0, 0, N, kLat, kLon, 30}},
    {"r6", kAp, 16, 5, {0, 0, 0, 0}, kX, kY, -12.3, {16, 0, 0, 0, 0, N, kLat, kLon, -12.3}},
    {"r7", kAp, 16, 11, {0, 0, 0, 0}, kX, kY, 30, {16, 10, 0, 0, 0, N, kLat, kLon, 30}},
    {"r8", kAp, 17, 3, {0, 0, -30, 0}, kX, kY, 30, {17, 3, 0, 0, -30, N, kLat, kLon, 30}},
    {"r9", kAp, 21, 3, {25, 0, 0, 1}, kX, kY, 5.5, {21, 3, 25, 0, 0, N, kLat, kLon, 5.5}},
    {"r10", kAp, 22, 3, {15, 0, 0, 0}, 0, 0, 20.25, {22, 3, 15, 0, 0, N, 0, 0, 20.25}},
    {"r11", kAp, 84, 3, {0, 0, 0, 0}, 0, 0, 30, {84, 3, 0, 0, 0, N, 0, 0, 30}},
    {"r12", kAp, 85, 3, {1, 0, 0, 0}, kX, kY, 0, {85, 3, 1, 0, 0, N, kLat, kLon, 0}},
    {"r13", kAp, 18, 3, {2, 0, 250, 1}, kX, kY, 30, {18, 3, 2, 0, 250, 1, kLat, kLon, 30}},
    {"r14", kAp, 19, 3, {3, 0, -1, 1}, kX, kY, 30, {19, 3, 3, 0, -1, 1, kLat, kLon, 30}},
    {"r15", kAp, 20, 0, {0, 0, 0, 0}, 0, 0, 0, {20, 2, 0, 0, 0, 0, 0, 0, 0}},
    {"r16", kAp, 178, 0, {1, 5, -1, 0}, 0, 0, 0, {178, 2, 1, 5, -1, 0, 0, 0, 0}},
    {"r17", kAp, 189, 0, {0, 0, 0, 0}, 0, 0, 0, {189, 0, 0, 0, 0, 0, 0, 0, 0}},
    {"r18", kAp, 42702, 0, {5, 10, 20, 1.5}, 7, 8, 0, {42702, 2, 5, 10, 20, 1.5, 7, 8, 0}},
    {"r19", kPx4, 16, 6, {5, 0, 0, 90}, kX, kY, 1.05, {16, 3, 5, 0, 0, 90, kLat, kLon, 1.0499999523162842}},
    {"r20", kPx4, 16, 5, {5, 0, 0, N}, kX, kY, 50, {16, 0, 5, 0, 0, N, kLat, kLon, 50}},
    {"r21", kPx4, 21, 6, {0, 2, 0, N}, kX, kY, 0, {21, 3, 0, 2, 0, N, kLat, kLon, 0}},
    {"r22", kPx4, 4501, 6, {0, 0, 0, 0}, 473977000, 85456000, 50, {4501, 3, 0, 0, 0, 0, 47.3977, 8.5456, 50}},
    {"r23", kPx4, 187, 2, {0.5, N, N, N}, kMaxInt, kMinInt, N, {187, 2, 0.5, N, N, N, N, N, N}},
    {"r24", kPx4, 16, 3, {0, 0, 0, 0}, kMaxInt, kMinInt, 50, {16, 3, 0, 0, 0, 0, N, N, 50}},
    {"r25", kGeneric, 16, 6, {5, 0, 0, 0}, kX, kY, 1.05, {16, 3, 5, 0, 0, 0, kLat, kLon, 1.0499999523162842}},
    // 표의 벡터가 보지 않는 줄: 자리가 아닌 명령은 온 틀이 무엇이든 2이고 고도를 cm로 맞추지 않으며,
    // 자리 명령의 고도는 틀 2에서도 cm로 맞추고 반은 0에서 먼 쪽으로 올려요(§3.7).
    {"3.7 frame 1", kAp, 178, 1, {1, 5, -1, 0}, 0, 0, 0, {178, 2, 1, 5, -1, 0, 0, 0, 0}},
    {"3.7 param7 of 42702", kAp, 42702, 0, {5, 10, 20, 1.5}, 7, 8, 1.234, {42702, 2, 5, 10, 20, 1.5, 7, 8, 1.2339999675750732}},
    {"3.7 round half cm", kAp, 16, 3, {0, 0, 0, 0}, kX, kY, 0.125, {16, 3, 0, 0, 0, N, kLat, kLon, 0.13}},
    {"3.7 frame 2 cm", kAp, 16, 2, {0, 0, 0, 0}, kX, kY, 30.056, {16, 2, 0, 0, 0, N, 351591658, 1291611946, 30.06}},
};
// 항목 비교: param1~6은 ==, param7은 tolerance 안이에요.
bool sameItem(const Item& a, const Item& b, double tolerance)
{
    return sameHead(a, b) && same(a.param1, b.param1) && same(a.param2, b.param2) && same(a.param3, b.param3)
        && same(a.param4, b.param4) && same(a.param5, b.param5) && same(a.param6, b.param6) && same(a.param7, b.param7, tolerance);
}
// 선 위의 값으로 항목을 만들어요(§3.7 받을 때): 틀은 receivedForm이 낼 틀로 보고 x·y를 옮겨요.
Item fromWire(const MissionRules& rules, const Received& row)
{
    const auto widened = [](double value) { return static_cast<double>(static_cast<float>(value)); };
    Item item{row.command, row.frame, widened(row.params[0]), widened(row.params[1]), widened(row.params[2]), widened(row.params[3]),
              0, 0, widened(row.z)};
    const bool degrees = usesDegrees(rules.receivedForm(item).frame);
    const auto place = [degrees](std::int64_t value) {
        if (value == kMaxInt || value == kMinInt) return N;
        return degrees ? static_cast<double>(value) / 1e7 : static_cast<double>(value);
    };
    item.param5 = place(row.x);
    item.param6 = place(row.y);
    return item;
}
}
class MissionRulesItemsTest : public QObject {
    Q_OBJECT
private slots:
    void test_T3_wire_form_data() { addRows(kWires); }
    /** T3 w1~w37과 §3.7의 나머지: 보내는 꼴은 틀을 맞추고, ArduPilot만 NaN을 0으로 바꾸고 고도에 cm 보정을 더해요. */
    void test_T3_wire_form()
    {
        QFETCH(int, index);
        const auto got = rulesOf(kWires[index].autopilot).wireForm(kWires[index].item);
        QVERIFY2(sameItem(got, kWires[index].want, kTolerance), qPrintable(text(got)));
    }
    void test_T3_wire_round_trip_data()
    {
        QTest::addColumn<int>("index");
        for (std::size_t i = 0; i < std::size(kWires); ++i)
            if (kWires[i].roundTrips) QTest::newRow(kWires[i].name) << int(i);
    }
    /** T3 w1~w37(w36 빼고)과 §3.7의 나머지: 보낸 꼴을 되받아 다시 보내도 같아요(기체가 틀을 저장하지 않는 w36과 cm가 아닌 틀 2의 고도는 빼요). */
    void test_T3_wire_round_trip()
    {
        QFETCH(int, index);
        const auto& rules = rulesOf(kWires[index].autopilot);
        const auto wire = rules.wireForm(kWires[index].item);
        const auto again = rules.wireForm(rules.receivedForm(wire));
        QVERIFY2(sameValue(again, wire, 0), qPrintable(text(again)));
    }
    void test_T3_received_form_data() { addRows(kReceived); }
    /** T3 r1~r25와 §3.7의 나머지: 되읽은 항목을 들고 있을 꼴로 바꾸고, 한 번 더 바꿔도 같아요. */
    void test_T3_received_form()
    {
        QFETCH(int, index);
        const auto& rules = rulesOf(kReceived[index].autopilot);
        const auto got = rules.receivedForm(fromWire(rules, kReceived[index]));
        QVERIFY2(sameItem(got, kReceived[index].want, kTolerance), qPrintable(text(got)));
        const auto again = rules.receivedForm(got);
        QVERIFY2(sameItem(again, got, 0), qPrintable(text(again)));
    }
    /** T3 §3.7: 0~255의 모든 틀에서 5·6·11만 바뀌고 자리가 아닌 명령의 전역 틀은 2예요. 되읽은 ArduPilot의 자리 아닌 명령은 늘 2예요. */
    void test_T3_every_frame()
    {
        for (int frame = 0; frame <= 255; ++frame) {
            const int aligned = frame == 5 ? 0 : frame == 6 ? 3 : frame == 11 ? 10 : frame;
            const int plain = QList{0, 3, 10}.contains(aligned) ? 2 : aligned;
            const Item place{16, static_cast<std::uint8_t>(frame)};
            const Item other{178, static_cast<std::uint8_t>(frame)};
            for (const auto autopilot : kAutopilots) {
                const auto& rules = rulesOf(autopilot);
                QCOMPARE(int(rules.wireForm(place).frame), aligned);
                QCOMPARE(int(rules.receivedForm(place).frame), aligned);
                QCOMPARE(int(rules.wireForm(other).frame), plain);
                QCOMPARE(int(rules.receivedForm(other).frame), autopilot == kAp ? 2 : plain);
            }
        }
    }
    /** T3 §3.7: 0~65535의 명령 가운데 되읽은 param4가 NaN이 되는 것과 고도를 cm로 맞추는 것이에요. PX4·범용은 수와 autocontinue가 그대로예요. */
    void test_T3_received_commands()
    {
        const auto received = [](std::uint8_t autopilot, std::uint16_t command) {
            return rulesOf(autopilot).receivedForm({command, 0, 0, 0, 0, 1, 0, 0, 1.234, false});
        };
        QCOMPARE(commandsWhere([&](std::uint16_t command) { return std::isnan(received(kAp, command).param4); }),
                 (Numbers{16, 17, 21, 22, 84, 85}));
        QCOMPARE(commandsWhere([&](std::uint16_t command) { return received(kAp, command).param7 == 1.23; }),
                 commandsWhere([](std::uint16_t command) { return rulesOf(kAp).isPlace(command); }));
        for (const auto autopilot : kAutopilots)
            QVERIFY(commandsWhere([&](std::uint16_t command) { return received(autopilot, command).autocontinue; }).isEmpty());
        for (const auto autopilot : {kPx4, kGeneric}) {
            const auto changed = [&](std::uint16_t command) {
                const auto item = received(autopilot, command);
                return item.param4 != 1 || item.param7 != 1.234;
            };
            QVERIFY(commandsWhere(changed).isEmpty());
        }
    }
    /** T3 7.3.8: −600.00~5000.00 m의 모든 cm가 기체의 자르는 셈 뒤에도 남고, 되읽어 다시 보내도 같은 float32예요. */
    void test_T3_altitude_centimetres()
    {
        const auto& rules = rulesOf(kAp);
        int kept = 0;
        int repeated = 0;
        for (int centimetres = -60000; centimetres <= 500000; ++centimetres) {
            Item item{16, 3, 0, 0, 0, N, kLat, kLon, centimetres / 100.0};
            const auto z = static_cast<float>(rules.wireForm(item).param7);
            kept += static_cast<int>(z * 100.0F) == centimetres;
            item.param7 = static_cast<double>(static_cast<float>(centimetres) * 0.01F);
            repeated += static_cast<float>(rules.wireForm(rules.receivedForm(item)).param7) == z;
        }
        QCOMPARE(kept, 560001);
        QCOMPARE(repeated, 560001);
    }
};
QTEST_GUILESS_MAIN(MissionRulesItemsTest)
#include "test_T3_mission_rules_items.moc"
