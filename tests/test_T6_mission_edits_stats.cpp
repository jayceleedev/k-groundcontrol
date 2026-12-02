// [0.7.0 7.6.8 T6] specs/features/0.7.0-mission-code.md
#include "test_T4_mission_rows.h"
#include "MissionPlaces.h"
#include "MissionRows.h"
#include "MissionStats.h"
using kgc::mission::MissionStats;
using kgc::mission::PlaceInput;
using kgc::mission::missionRows;
using kgc::mission::missionStats;
using kgc::mission::rowPlaces;
namespace {
// t = 22 자동 50 m, a = 16 N 50 m, b = 16 (35.165, 129.1604) 80 m param1 5예요.
struct StatsCase { const char* name; std::uint8_t autopilot; VehicleClass vehicleClass; bool homeKnown; const char* rows; double meters; double seconds; };
const StatsCase kStats[] = {
    {"X1", kAp, kMc, true, "22a:50 16 16@35.165,129.1604:80p5 20", 1442.158, 293.569},
    {"X2", kAp, kFw, true, "22a:50 16 16@35.165,129.1604:80p5 20", 1442.158, 101.190},
    {"X3", kAp, kVt, true, "22a:50 16 16@35.165,129.1604:80p5 20", 1442.158, 101.190},
    {"X4", kAp, kOther, true, "22a:50 16 16@35.165,129.1604:80p5 20", 1442.158, 293.569},
    {"X5", kAp, kMc, false, "22a:50 16 16@35.165,129.1604:80p5 20", 652.743, 135.686},
    {"X6", kAp, kMc, true, "22a:50 16 16@35.165,129.1604:80p5 21a:0", 741.629, 169.464},
    {"X7", kAp, kFw, true, "22a:50 16 16@35.165,129.1604:80p5 21@35.1587,129.1604:0", 1442.158, 101.493},
    {"X8", kAp, kMc, true, "-", 0, 0},
    {"X9", kAp, kMc, true, "16", 0, 0},
    {"X10", kAp, kMc, true, "20", 0, 0},
    {"X11", kAp, kMc, true, "22a:50 16 178 195f3@35.2,129.2 16@35.165,129.1604:80p5 20", 1442.158, 293.569},
    {"X12", kAp, kMc, true, "22a:50 16 16f0@35.165,129.1604:80p5", 741.629, 148.437},
    {"X13", kAp, kMc, true, "22a:50 16 16z:50p7 16@35.165,129.1604:80p5", 741.629, 153.464},
    {"X14", kAp, kMc, true, "22a:50 16 16@35.165,129.1604:80p5", 741.629, 153.464},
    {"X15", kAp, kMc, true, "16 20 16@35.165,129.1604:80p5", 652.743, 135.686},
    {"X16", kAp, kMc, true, "16 16@35.165,129.1604:nan", 652.743, 130.549},
    {"X17", kAp, kMc, true, "16 16@35.165,129.1604:80p-3", 652.743, 130.686},
    {"X18", kAp, kUnknown, true, "16 16@35.165,129.1604:80p5", 652.743, 135.686},
    {"X19", kAp, kMc, true, "178 22@35.166,129.16:50 16 16@35.165,129.1604:80p5 20", 1442.158, 293.569},
    {"X20", kPx4, kMc, true, "178 22@35.166,129.16:50 16 16@35.165,129.1604:80p5 20", 2120.921, 429.322},
};
}
class MissionStatsTest : public QObject {
    Q_OBJECT
private slots:
    void test_T6_mission_stats_data() { addRows(kStats); }
    /** T6: 거리는 경로 줄의 수평 합(끝 RTL이면 H까지), 시간은 입체 길이 ÷ 종류 빠르기 + 대기 시간이고 자리 없는 줄은 건너뛰어요(§7.6.8). */
    void test_T6_mission_stats()
    {
        QFETCH(int, index);
        const StatsCase& c = kStats[index];
        const MissionRules& rules = rulesFor(c.autopilot);
        const PlanPlace home = c.homeKnown ? kHome : PlanPlace{};
        const Entries entries = entriesOf(c.rows);
        const auto rows = missionRows(entries, rules.takeoffCommand(c.vehicleClass));
        const auto places = rowPlaces(entries, rows, PlaceInput{rules, c.vehicleClass, home, home, kNaN});
        const MissionStats got = missionStats(entries, rows, places, home, c.vehicleClass);
        QVERIFY2(same(got.distanceM, c.meters, 0.01), qPrintable(QString::number(got.distanceM, 'f', 3)));
        QVERIFY2(same(got.seconds, c.seconds, 0.01), qPrintable(QString::number(got.seconds, 'f', 3)));
    }
};
QTEST_GUILESS_MAIN(MissionStatsTest)
#include "test_T6_mission_edits_stats.moc"
