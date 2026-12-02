// [0.7.0 7.5.2 7.5.4 7.5.5 T5] specs/features/0.7.0-mission-code.md
#include "test_T4_mission_rows.h"
#include "MissionPlaces.h"
using kgc::mission::HomeChoice;
using kgc::mission::HomeInput;
using kgc::mission::firstPoint;
using kgc::mission::markOwnPlaces;
using kgc::mission::planHome;
namespace {
const PlanPlace unknown{};
const PlanPlace vehicle{35.1587, 129.1604, 3};
const PlanPlace vehicleHome{35.1590595, 129.1603997, 3.07};
const PlanPlace planned{35.1587, 129.1604, 12};
const PlanPlace point{kNLat, kNLon, kNaN};
const PlanPlace zero{0, 0, 0};
struct HomeCase {
    const char* name; bool hasVehicle; bool armed; PlanPlace vehicle, vehicleHome, planned, inUse;
    std::optional<PlanPlace> firstPoint; PlanPlace want; bool owned; bool fromFirstPoint;
};
const HomeCase kHomes[] = {
    {"H1", true, false, vehicle, vehicleHome, unknown, unknown, std::nullopt, vehicle, false, false},
    {"H2", true, true, vehicle, vehicleHome, unknown, unknown, std::nullopt, vehicleHome, false, false},
    {"H3", true, false, unknown, vehicleHome, unknown, unknown, std::nullopt, vehicleHome, false, false},
    {"H4", true, true, vehicle, unknown, unknown, unknown, std::nullopt, vehicle, false, false},
    {"H5", false, false, unknown, unknown, planned, unknown, point, planned, true, false},
    {"H6", false, false, unknown, unknown, unknown, unknown, point, {35.1594356, kNLon, kNaN}, true, true},
    {"H7", true, false, {35.158789, 129.1604, 3}, vehicleHome, unknown, vehicle, std::nullopt, vehicle, false, false},
    {"H8", true, false, {35.158791, 129.1604, 3}, vehicleHome, unknown, vehicle, std::nullopt, {35.158791, 129.1604, 3}, false, false},
    {"H9", false, false, unknown, unknown, zero, unknown, std::nullopt, unknown, false, false},
    {"H10", true, false, unknown, unknown, planned, unknown, point, planned, true, false},
    {"H11", true, false, unknown, unknown, unknown, unknown, point, {35.1594356, kNLon, kNaN}, true, true},
    {"H12", true, false, {35.158789, 129.1604, 7}, vehicleHome, unknown, {35.1587, 129.1604, kNaN}, std::nullopt,
     {35.1587, 129.1604, 7}, false, false},
    {"H13", true, true, {35.158789, 129.1604, 7}, unknown, unknown, vehicle, std::nullopt, vehicle, false, false},
    {"H14", true, true, vehicle, vehicleHome, unknown, {35.1590595, 129.1603997, 9}, std::nullopt, vehicleHome, false, false},
    {"H15", false, true, vehicle, vehicleHome, unknown, unknown, std::nullopt, unknown, false, false},
    {"H16", true, false, vehicle, vehicleHome, {35.2, 129.2, 1}, unknown, point, vehicle, false, false},
    {"H17", false, false, unknown, unknown, unknown, unknown, zero, unknown, false, false},
};
struct FirstCase { const char* name; const char* rows; std::optional<PlanPlace> want; };
const FirstCase kFirsts[] = {
    {"F1", "22@35.16,129.16 178 16", point},
    {"F2", "195f3@35.2,129.2 21", point},
    {"F3", "16f0@35.3,129.3 16", PlanPlace{35.3, 129.3, kNaN}},
    {"F4", "16z 16f2@35.3,129.3 C 31@35.4,129.4", PlanPlace{35.4, 129.4, kNaN}},
    {"F5", "22a 21a", std::nullopt},
    {"F6", "-", std::nullopt},
    {"F7", "84 85", point},
};
// want: 줄마다 1 = 자기 자리, 0 = 자동이에요.
struct MarkCase { const char* name; const char* rows; PlanPlace reference; QList<int> want; };
const PlanPlace zurich{47.397, 8.5455, 480};
const PlanPlace h{35.1587, 129.1604, 3};
const MarkCase kMarks[] = {
    {"M1", "22@47.3996979,8.5455 20", zurich, {1, 1}},
    {"M2", "22@47.397,8.5455 20", zurich, {0, 1}},
    {"M3", "22 20", zurich, {0, 1}},
    {"M4", "22@47.397,8.5455", unknown, {1}},
    {"M5", "22", unknown, {0}},
    {"M6", "84@35.158789,129.1604", h, {0}},
    {"M7", "84@35.158791,129.1604", h, {1}},
    {"M8", "22@nan,nan", h, {0}},
    {"M9", "16 21", h, {1, 1}},
    {"M10", "16 21z", h, {1, 1}},
    {"M11", "16 21@nan,nan", h, {1, 0}},
    {"M12", "16 21@nan,nan 20", h, {1, 1, 1}},
    {"M13", "16 22", h, {1, 1}},
    {"M14", "85@nan,nan", h, {0}},
    {"M15", "22f2@35.2,129.2", h, {0}},
    {"M16", "C 21@nan,nan", h, {1, 0}},
    {"M17", "-", h, {}},
};
}
class MissionHomeTest : public QObject {
    Q_OBJECT
private slots:
    void test_T5_plan_home_data() { addRows(kHomes); }
    /** T5: H는 ① 시동 꺼진 기체 위치 ② 기체 홈 ③ 기체 위치 ④ 계획 홈 ⑤ 첫 점 북쪽 30 m ⑥ 모름 차례이고 ①·③만 10 m 흔들림을 막아요(§7.5.2). */
    void test_T5_plan_home()
    {
        QFETCH(int, index);
        const HomeCase& c = kHomes[index];
        HomeInput input;
        input.hasVehicle = c.hasVehicle;
        input.armed = c.armed;
        input.vehicle = c.vehicle;
        input.vehicleHome = c.vehicleHome;
        input.planned = c.planned;
        input.inUse = c.inUse;
        input.firstPoint = c.firstPoint;
        const HomeChoice got = planHome(input);
        QVERIFY(same(got.place.latDeg, c.want.latDeg, 5e-8));
        QVERIFY(same(got.place.lonDeg, c.want.lonDeg, 5e-8));
        QVERIFY(same(got.place.altAmslM, c.want.altAmslM, 1e-9));
        QCOMPARE(got.owned, c.owned);
        QCOMPARE(got.fromFirstPoint, c.fromFirstPoint);
    }
    void test_T5_first_point_data() { addRows(kFirsts); }
    /** T5: 첫 점은 자기 자리이고 전역 틀이고 위치를 아는 첫 경로 줄이에요. 이륙·ROI·(0, 0)·틀 2·패턴·자동은 건너뛰어요(§7.5.4). */
    void test_T5_first_point()
    {
        QFETCH(int, index);
        const FirstCase& c = kFirsts[index];
        const auto got = firstPoint(entriesOf(c.rows));
        QCOMPARE(got.has_value(), c.want.has_value());
        if (!got) return;
        QVERIFY(same(got->latDeg, c.want->latDeg, 1e-12));
        QVERIFY(same(got->lonDeg, c.want->lonDeg, 1e-12));
        QVERIFY(std::isnan(got->altAmslM));
    }
    void test_T5_mark_own_places_data() { addRows(kMarks); }
    /** T5: 연 목록의 첫 이륙은 기준에서 10 m 넘게 떨어진 알려진 전역 자리만, 마지막 착륙은 위치 칸이 수이면 자기 자리예요(§7.5.5). */
    void test_T5_mark_own_places()
    {
        QFETCH(int, index);
        const MarkCase& c = kMarks[index];
        Entries entries = entriesOf(c.rows);
        markOwnPlaces(entries, c.reference);
        QList<int> got;
        for (const MissionEntry& entry : entries) got << (entry.ownPlace ? 1 : 0);
        QCOMPARE(got, c.want);
    }
};
QTEST_GUILESS_MAIN(MissionHomeTest)
#include "test_T5_mission_places_home.moc"
