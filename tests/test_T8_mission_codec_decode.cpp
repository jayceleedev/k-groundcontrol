// [0.7.0 7.8.3 7.8.4 T8] specs/features/0.7.0-mission-code.md
#include "test_T8_mission_codec.h"
#include <set>
using kgc::mission::DecodedMission;
namespace {
struct ReceivedCase { const char* name; std::uint8_t autopilot; const char* wire; const char* item; };
// 7.8.3 받은 꼴: ArduPilot은 W-AP의 홈 뒤 seq 1, 자리는 모두 x 351591658, y 1291611946이에요.
const ReceivedCase kReceived[] = {
    {"AP z 1.05", kAp, "1 16 f3 [0, 0, 0, 0] 351591658, 1291611946, 1.04999995",
     "16 f3 [0, 0, 0, nan] 35.1591658, 129.1611946, 1.05"},
    {"AP 21", kAp, "1 21 f3 [25, 0, 0, 1] 351591658, 1291611946, 5.5", "21 f3 [25, 0, 0, nan] 35.1591658, 129.1611946, 5.5"},
    {"AP f6", kAp, "1 16 f6 [0, 0, 0, 0] 351591658, 1291611946, 50", "16 f3 [0, 0, 0, nan] 35.1591658, 129.1611946, 50"},
    {"AP f11", kAp, "1 16 f11 [0, 0, 0, 0] 351591658, 1291611946, 50", "16 f10 [0, 0, 0, nan] 35.1591658, 129.1611946, 50 ac0"},
    {"AP f5", kAp, "1 16 f5 [0, 0, 0, 0] 351591658, 1291611946, 50", "16 f0 [0, 0, 0, nan] 35.1591658, 129.1611946, 50"},
    {"PX4 f6", kPx4, "0 16 f6 [0, 0, 0, 90] 351591658, 1291611946, 1.04999995", "16 f3 [0, 0, 0, 90] 35.1591658, 129.1611946, 1.05"},
    {"PX4 20 f3", kPx4, "0 20 f3 [0, 0, 0, 0] 5, 6, 0", "20 f2 [0, 0, 0, 0] 5, 6, 0"},
};
struct RoundCase { const char* name; std::uint8_t autopilot; const char* wire; int frame; const char* params; const char* sent; };
// 7.8.4: 온 선 항목 → 푼 틀 → .plan의 일곱 값(NaN은 null) → 다시 보낸 선 항목이에요.
const RoundCase kRounds[] = {
    {"AP 30", kAp, "30 f3 [1, 0, 0, 0] 0, 0, 100", 3, "1 0 0 0 0 0 100", "f3 [1, 0, 0, 0] 0, 0, 100.002"},
    {"PX4 4501", kPx4, "4501 f3 [0, 0, 0, 0] 473977000, 85455940, 30", 3, "0 0 0 0 47.3977 8.545594 30",
     "f3 [0, 0, 0, 0] 473977000, 85455940, 30"},
    {"PX4 187 unset", kPx4, "187 f2 [0.5, nan, nan, nan] 2147483647, 2147483647, 0", 2, "0.5 nan nan nan nan nan 0",
     "f2 [0.5, nan, nan, nan] 2147483647, 2147483647, 0"},
    {"PX4 187 lowest", kPx4, "187 f2 [0.5, nan, nan, nan] -2147483648, -1, 0", 2, "0.5 nan nan nan nan -1 0",
     "f2 [0.5, nan, nan, nan] 2147483647, -1, 0"},
    {"AP 42702", kAp, "42702 f0 [1, 2, 0, 0] 7, 0, 0", 2, "1 2 0 0 7 0 0", "f2 [1, 2, 0, 0] 7, 0, 0"},
    {"PX4 195", kPx4, "195 f3 [0, 0, 0, 0] 2147483647, 85455940, 0", 3, "0 0 0 0 nan 8.545594 0",
     "f3 [0, 0, 0, 0] 2147483647, 85455940, 0"},
};
// 기체의 선 항목 하나를 풀어요. ArduPilot은 W-AP의 홈(seq 0) 뒤에 둬요.
DecodedMission decodeOne(std::uint8_t autopilot, MissionWire wire)
{
    Wires wires;
    if (autopilot == kAp) wires << wiresAp().first();
    wire.seq = std::uint16_t(wires.size());
    wires << wire;
    return decodeMission(rulesFor(autopilot), wires);
}
}
class MissionCodecDecodeTest : public QObject {
    Q_OBJECT
private slots:
    /** T8: W-AP를 ArduPilot으로 풀면 홈을 빼고 다섯 줄, 기체에서 온 자기 자리 줄, 새 id, 점프 대상은 2번 줄이에요(D1 D2 D3 D4 D5, §7.8.3). */
    void test_T8_decode_ap()
    {
        const DecodedMission got = decodeMission(rulesFor(kAp), wiresAp());
        const QList<Item> want = {itemText(QStringLiteral("22 f3 [0, 0, 0, nan] 35.1587, 129.1604, 30")),
                                  itemText(QStringLiteral("16 f0 [5, 0, 0, nan] 35.1591658, 129.1611946, 60")),
                                  itemText(QStringLiteral("178 f2 [1, 5, -1, 0] 0, 0, 0")),
                                  itemText(QStringLiteral("177 f2 [2, 1, 0, 0] 0, 0, 0")), itemText(QStringLiteral("20 f2 [0, 0, 0, 0] 0, 0, 0"))};
        QCOMPARE(got.entries.size(), want.size());
        std::set<int> ids;
        for (qsizetype i = 0; i < want.size(); ++i) {
            const MissionEntry& entry = got.entries.at(i);
            QVERIFY2(sameDecoded(entry.item, want.at(i)), qPrintable(describe(entry.item)));
            QVERIFY(entry.fromVehicle && entry.ownPlace && entry.item.autocontinue && entry.id > 0);
            ids.insert(entry.id);
            QCOMPARE(entry.jumpTarget, i == 3 ? got.entries.at(1).id : 0);
        }
        QCOMPARE(ids.size(), std::size_t(want.size()));
        QVERIFY(same(got.home.latDeg, 35.1586999, 5e-9) && same(got.home.lonDeg, 129.1603999, 5e-9) && same(got.home.altAmslM, 3.09, 1e-3));
        QVERIFY(got.home.known());
    }
    /** T8: W-PX를 PX4로 풀면 4번 줄의 param1이 1인 것만 다르고 홈은 모르는 자리예요(D1 D5, §7.8.3). */
    void test_T8_decode_px4()
    {
        const DecodedMission got = decodeMission(rulesFor(kPx4), wiresPx());
        const DecodedMission ap = decodeMission(rulesFor(kAp), wiresAp());
        QCOMPARE(got.entries.size(), ap.entries.size());
        for (qsizetype i = 0; i < got.entries.size(); ++i) {
            Item want = ap.entries.at(i).item;
            if (i == 3) want.param1 = 1;
            QVERIFY2(sameDecoded(got.entries.at(i).item, want), qPrintable(describe(got.entries.at(i).item)));
            QVERIFY(got.entries.at(i).fromVehicle && got.entries.at(i).ownPlace);
        }
        QCOMPARE(got.entries.at(3).jumpTarget, got.entries.at(1).id);
        QVERIFY(!got.home.known());
    }
    /** T8: 점프의 param1이 줄 밖이거나 ArduPilot의 홈(0)이면 대상이 없고, PX4의 0은 1번 줄이에요(D5, §7.8.3). */
    void test_T8_decode_jumps()
    {
        const struct { std::uint8_t autopilot; qsizetype seq; float param1; int targetRow; } cases[] = {
            {kAp, 4, 9, 0}, {kAp, 4, 0, 0}, {kPx4, 3, 5, 0}, {kPx4, 3, 0, 1},
        };
        for (const auto& c : cases) {
            Wires wires = c.autopilot == kAp ? wiresAp() : wiresPx();
            wires[c.seq].param1 = c.param1;
            const DecodedMission got = decodeMission(rulesFor(c.autopilot), wires);
            const MissionEntry& jump = got.entries.at(3);
            QCOMPARE(jump.jumpTarget, c.targetRow ? got.entries.at(c.targetRow - 1).id : 0);
            QCOMPARE(jump.item.param1, double(c.param1));
        }
    }
    /** T8: 홈 하나(0, 0)뿐이거나 항목이 없으면 줄이 없고 홈은 모르는 자리예요(D1, §7.8.3 빈 목록). */
    void test_T8_decode_empty()
    {
        const DecodedMission homeOnly = decodeMission(rulesFor(kAp), wiresText(QStringLiteral("0 16 f0 [0, 0, 0, 0] 0, 0, 0")));
        QVERIFY(homeOnly.entries.isEmpty());
        QVERIFY(!homeOnly.home.known());
        const DecodedMission none = decodeMission(rulesFor(kAp), {});
        QVERIFY(none.entries.isEmpty());
        QVERIFY(!none.home.known());
    }
    void test_T8_received_form_data() { addRows(kReceived); }
    /** T8: 받은 틀을 먼저 정해 x·y를 바꾸고 receivedForm으로 맞춰요 — ArduPilot은 p4 NaN·cm 되돌림, PX4는 수 그대로(D3 D4, §7.8.3 받은 꼴). */
    void test_T8_received_form()
    {
        QFETCH(int, index);
        const ReceivedCase& c = kReceived[index];
        MissionWire wire = wireText(QString::fromLatin1(c.wire));
        const Item want = itemText(QString::fromLatin1(c.item));
        if (!want.autocontinue) wire.autocontinue = 0;
        const DecodedMission got = decodeOne(c.autopilot, wire);
        QCOMPARE(got.entries.size(), 1);
        QVERIFY2(sameDecoded(got.entries.first().item, want), qPrintable(describe(got.entries.first().item)));
    }
    void test_T8_coordinates_data() { addRows(kRounds); }
    /** T8: x·y는 틀이 도이면 ÷1e7, 아니면 수 그대로이고 INT32_MAX·INT32_MIN은 NaN이며, 다시 보내면 NaN은 INT32_MAX예요(§3.7, §7.8.4). */
    void test_T8_coordinates()
    {
        QFETCH(int, index);
        const RoundCase& c = kRounds[index];
        const DecodedMission got = decodeOne(c.autopilot, wireText(QStringLiteral("0 ") + QString::fromLatin1(c.wire)));
        QCOMPARE(got.entries.size(), 1);
        const Item item = got.entries.first().item;
        QCOMPARE(int(item.frame), c.frame);
        const QStringList params = QString::fromLatin1(c.params).split(' ');
        const double values[] = {item.param1, item.param2, item.param3, item.param4, item.param5, item.param6, item.param7};
        // 허용 오차는 §7.8의 것이에요: param1~4는 ±1e-6, x·y(param5·6)는 ±5e-9, z(param7, float32)는 ±1e-3.
        const double tolerances[] = {1e-6, 1e-6, 1e-6, 1e-6, 5e-9, 5e-9, 1e-3};
        for (qsizetype i = 0; i < 7; ++i) QVERIFY2(same(values[i], number(params.at(i)), tolerances[i]), qPrintable(describe(item)));
        Item fromFile = item;
        fromFile.param5 = number(params.at(4));
        fromFile.param6 = number(params.at(5));
        for (const Item& send : {item, fromFile}) {
            const auto wires = encodeMission(rulesFor(c.autopilot), planOf({send}));
            QVERIFY(wires);
            const MissionWire want = wireText(QStringLiteral("%1 %2 %3").arg(wires->size() - 1).arg(send.command).arg(QString::fromLatin1(c.sent)),
                                              wires->size() == 1 ? 1 : 0);
            QVERIFY2(sameWire(wires->last(), want), qPrintable(wireDescribe(wires->last())));
        }
    }
};
QTEST_GUILESS_MAIN(MissionCodecDecodeTest)
#include "test_T8_mission_codec_decode.moc"
