// [0.7.0 4.5 T5] specs/features/0.7.0-mission-code.md
// [0.7.0 7.5.3 T5] specs/features/0.7.0-mission-code.md
#include "test_T4_mission_rows.h"
#include "MissionPlaces.h"
#include "MissionRows.h"
using kgc::mission::PlaceInput;
using kgc::mission::missionRows;
using kgc::mission::rowPlaces;
namespace {
// 자리는 정수(도 × 1e7)이고 위도 0은 "없음"이에요. 높이는 ±1e-9, 모르는 높이는 NaN이에요.
struct Want { std::int64_t lat = 0, lon = 0; double height = kNaN; bool path = false, drag = false, automatic = false; };
struct PlaceCase {
    const char* name; std::uint8_t autopilot; VehicleClass vehicleClass; const char* rows;
    PlanPlace home; PlanPlace takeoffHome; double heading; QList<Want> want;
};
const PlanPlace h{35.1587, 129.1604, 3};
const PlanPlace h2{35.1591496, 129.1604, 3};   // h에서 북쪽 50 m
const PlanPlace far{35.17, 129.17, 3};
const PlanPlace high{35.1587, 129.1604, 500};
const PlanPlace noAltitude{35.1587, 129.1604, kNaN};
const PlanPlace unknown{};
constexpr std::int64_t nLat = 351591658, nLon = 1291611946, hLat = 351587000, hLon = 1291604000;
const Want none{};
// 자동 자리이지만 H를 몰라 자리가 없는 줄이에요.
const Want automaticNone{0, 0, kNaN, false, false, true};
const PlaceCase kPlaces[] = {
    {"P1", kPx4, kMc, "22a:30 16 20", h, h, kNaN, {{hLat, hLon, 30, true, true, true}, {nLat, nLon, 50, true, true}, none}},
    {"P2", kPx4, kVt, "84a:30 16", h, h, kNaN, {{351592240, 1291612940, 30, true, true, true}, {nLat, nLon, 50, true, true}}},
    {"P3", kPx4, kFw, "22a 16@35.165,129.1604", h, h, kNaN,
     {{351613980, hLon, 50, true, true, true}, {351650000, hLon, 50, true, true}}},
    {"P4", kPx4, kFw, "22a 16@35.15905,129.1604", h, h, kNaN,
     {{351595993, hLon, 50, true, true, true}, {351590500, hLon, 50, true, true}}},
    {"P5", kPx4, kFw, "22@35.16,129.162 16@35.165,129.1604", h2, h2, kNaN,
     {{351600000, 1291620000, 50, true, true}, {351650000, hLon, 50, true, true}}},
    {"P6", kPx4, kMc, "22a:30 16 20", h2, h2, kNaN, {{351591496, hLon, 30, true, true, true}, {nLat, nLon, 50, true, true}, none}},
    {"P7", kAp, kMc, "22a:30 16 20", h2, h2, kNaN, {{351591496, hLon, 30, true, false, true}, {nLat, nLon, 50, true, true}, none}},
    {"P8", kPx4, kMc, "22a:30", far, h, kNaN, {{hLat, hLon, 30, true, true, true}}},
    {"P9", kPx4, kVt, "84a", h, h, 90, {{hLat, 1291637000, 50, true, true, true}}},
    {"P10", kPx4, kVt, "84a", h, h, kNaN, {{351613980, hLon, 50, true, true, true}}},
    {"P11", kPx4, kVt, "84a 16", unknown, unknown, kNaN, {automaticNone, {nLat, nLon, 50, true, true}}},
    {"P12", kAp, kFw, "22@35.16,129.16", h, h, kNaN, {{hLat, hLon, 50, true, false, true}}},
    {"P13", kPx4, kMc, "22@35.16,129.16", h, h, kNaN, {{351600000, 1291600000, 50, true, true}}},
    {"P14", kPx4, kVt, "22a", h, h, kNaN, {{hLat, hLon, 50, true, true, true}}},
    {"P15", kGeneric, kFw, "22a 16", h, h, kNaN, {{hLat, hLon, 50, true, true, true}, {nLat, nLon, 50, true, true}}},
    {"P16", kPx4, kMc, "22af2", h, h, kNaN, {none}},
    {"P17", kAp, kMc, "22af2", h, h, kNaN, {{hLat, hLon, 0, true, false, true}}},
    {"P18", kAp, kMc, "22af0:33", h, h, kNaN, {{hLat, hLon, 30, true, false, true}}},
    {"P19", kAp, kMc, "22af0:33", noAltitude, noAltitude, kNaN, {{hLat, hLon, 33, true, false, true}}},
    {"P20", kPx4, kMc, "22", h, h, kNaN, {none}},
    {"P21", kPx4, kFw, "22a 16@35.1625,129.1604", h, h, kNaN,
     {{351606000, hLon, 50, true, true, true}, {351625000, hLon, 50, true, true}}},
    {"P22", kAp, kVt, "84af0:520", high, high, kNaN, {{hLat, hLon, 520, true, false, true}}},
    {"P23", kAp, kVt, "22af10:30", high, high, kNaN, {{hLat, hLon, 30, true, false, true}}},
    {"P24", kAp, kMc, "84af0:520", high, high, kNaN, {{hLat, hLon, 20, true, false, true}}},
    {"P25", kPx4, kVt, "84af0:520 16", high, high, kNaN,
     {{351592240, 1291612940, 20, true, true, true}, {nLat, nLon, 50, true, true}}},
    {"P26", kAp, kMc, "178 22@35.166,129.16:50 16", h, h, kNaN, {none, {hLat, hLon, 50, true}, {nLat, nLon, 50, true, true}}},
    {"P27", kPx4, kMc, "178 22@35.166,129.16:50 16", h, h, kNaN,
     {none, {351660000, 1291600000, 50, true}, {nLat, nLon, 50, true, true}}},
    {"P28", kAp, kMc, "178 22@35.166,129.16:50 16", far, h, kNaN, {none, {hLat, hLon, 50, true}, {nLat, nLon, 50, true, true}}},
    {"P29", kPx4, kMc, "178 22f2@35.166,129.16 16", h, h, kNaN, {none, none, {nLat, nLon, 50, true, true}}},
    {"P30", kPx4, kMc, "178 22:50 16", h, h, kNaN, {none, none, {nLat, nLon, 50, true, true}}},
    {"P31", kAp, kVt, "178 84f0@35.166,129.16:520 16", high, high, kNaN,
     {none, {hLat, hLon, 520, true}, {nLat, nLon, 50, true, true}}},
    {"P32", kAp, kMc, "93 22@35.166,129.16:50 22@35.167,129.16:50", h, h, kNaN, {none, {hLat, hLon, 50, true}, none}},
    {"P33", kAp, kMc, "16 22@35.166,129.16:50 16", h, h, kNaN, {{nLat, nLon, 50, true, true}, none, {nLat, nLon, 50, true, true}}},
    {"P34", kAp, kVt, "84af0:520 16f0:530", high, high, kNaN, {{hLat, hLon, 520, true, false, true}, {nLat, nLon, 30, true}}},
    {"L1", kAp, kMc, "22a 16@35.16,129.16 16@35.161,129.162 21a", h, h, kNaN,
     {{hLat, hLon, 50, true, false, true}, {351600000, 1291600000, 50, true, true}, {351610000, 1291620000, 50, true, true},
      {351610000, 1291620000, 0, true, true, true}}},
    {"L2", kAp, kMc, "16@35.16,129.16 178 195f3@35.17,129.17:0 21a", h, h, kNaN,
     {{351600000, 1291600000, 50, true, true}, none, {351700000, 1291700000, 0}, {351600000, 1291600000, 0, true, true, true}}},
    {"L3", kAp, kMc, "21a", h, h, kNaN, {{hLat, hLon, 0, true, true, true}}},
    {"L4", kAp, kMc, "21a", unknown, unknown, kNaN, {automaticNone}},
    {"L5", kAp, kFw, "16@35.16,129.16 21a", h, h, kNaN, {{351600000, 1291600000, 50, true, true}, {hLat, hLon, 0, true, true, true}}},
    {"L6", kAp, kVt, "16@35.16,129.16 85z", h, h, kNaN, {{351600000, 1291600000, 50, true, true}, none}},
    {"L7", kAp, kMc, "16@35.16,129.16 21f0:13", h, h, kNaN, {{351600000, 1291600000, 50, true, true}, {nLat, nLon, 10, true}}},
    {"L8", kPx4, kMc, "22a 21a", h, h, kNaN, {{hLat, hLon, 50, true, true, true}, {hLat, hLon, 0, true, true, true}}},
    {"L9", kAp, kMc, "178 22@35.166,129.16:50 21a", h, h, kNaN, {none, {hLat, hLon, 50, true}, {hLat, hLon, 0, true, true, true}}},
    {"W", kAp, kMc,
     "22a:50 17 18 19 31 82 16f0@35.16,129.16:80 16f10@35.161,129.16:20 16@35.162,129.16:nan 16f2@35.163,129.16:50 16z:50 "
     "201f3@35.164,129.16:0 189f3@35.165,129.16:0 178 22@35.166,129.16:50 21@35.167,129.16:0 C 16@35.168,129.16:50 20",
     h, h, kNaN,
     {{hLat, hLon, 50, true, false, true}, {nLat, nLon, 50, true}, {nLat, nLon, 50, true}, {nLat, nLon, 50, true},
      {nLat, nLon, 50, true}, {nLat, nLon, 50, true}, {351600000, 1291600000, 77, true}, {351610000, 1291600000, 0, true},
      {351620000, 1291600000, kNaN, true}, none, none, {351640000, 1291600000, 0}, none, none, none,
      {351670000, 1291600000, 0, true}, none, {351680000, 1291600000, 50, true, true}, none}},
    // 표에 없는 규칙(§4.5): 자동 착륙은 프레임 3일 때만 끌 수 있고, 프레임 0의 높이는 이륙 H가 아니라 H의 고도로 셈해요.
    {"4.5 automatic landing f0", kAp, kMc, "16@35.16,129.16 21af0", h, h, kNaN,
     {{351600000, 1291600000, 50, true, true}, {351600000, 1291600000, -3, true, false, true}}},
    {"4.5 automatic landing f10", kAp, kMc, "16@35.16,129.16 21af10", h, h, kNaN,
     {{351600000, 1291600000, 50, true, true}, {351600000, 1291600000, 0, true, false, true}}},
    {"4.5 frame 0 height uses H", kPx4, kMc, "22a:30 16f0@35.16,129.16:80", h, high, kNaN,
     {{hLat, hLon, 30, true, true, true}, {351600000, 1291600000, 77, true}}},
};
QString text(const RowPlace& p)
{
    return QStringLiteral("%1 %2 %3 h%4 path%5 drag%6 auto%7").arg(p.known).arg(scaled(p.latDeg)).arg(scaled(p.lonDeg))
        .arg(p.heightM).arg(p.onPath).arg(p.draggable).arg(p.automatic);
}
}
class MissionPlacesTest : public QObject {
    Q_OBJECT
private slots:
    void test_T5_row_places_data() { addRows(kPlaces); }
    /** T5: 이륙(Ignored·홈·앞쪽·자기 자리, 첫 줄이 아닌 첫 비행 줄)·착륙·경로 줄·ROI의 자리, 높이, 끌기, 자동 표시가 §7.5.3 표와 같아요. */
    void test_T5_row_places()
    {
        QFETCH(int, index);
        const PlaceCase& c = kPlaces[index];
        const MissionRules& rules = rulesFor(c.autopilot);
        const Entries entries = entriesOf(c.rows);
        const PlaceInput input{rules, c.vehicleClass, c.home, c.takeoffHome, c.heading};
        const QList<RowPlace> places = rowPlaces(entries, missionRows(entries, rules.takeoffCommand(c.vehicleClass)), input);
        QCOMPARE(places.size(), c.want.size());
        for (qsizetype i = 0; i < places.size(); ++i) {
            const RowPlace& got = places.at(i);
            const Want& want = c.want.at(i);
            const QByteArray where = QStringLiteral("row %1: %2").arg(i + 1).arg(text(got)).toUtf8();
            QVERIFY2(got.known == (want.lat != 0), where);
            if (want.lat != 0) {
                QVERIFY2(scaled(got.latDeg) == want.lat && scaled(got.lonDeg) == want.lon, where);
            } else {
                QVERIFY2(std::isnan(got.latDeg) && std::isnan(got.lonDeg), where);
            }
            QVERIFY2(same(got.heightM, want.height, 1e-9), where);
            QVERIFY2(got.onPath == want.path && got.draggable == want.drag && got.automatic == want.automatic, where);
        }
    }
};
QTEST_GUILESS_MAIN(MissionPlacesTest)
#include "test_T5_mission_places.moc"
