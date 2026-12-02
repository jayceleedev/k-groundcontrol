// [0.7.0 7.13 T13] specs/features/0.7.0-mission-code.md
#include "test_T4_mission_rows.h"
#include "MissionText.h"
#include <kgc/mission/MissionStates.h>
#include <array>
#include <utility>
using kgc::mission::MissionStats;
using kgc::vehicle::firmware::EndWithoutItem;
namespace {
using kgc::mission::RowKind;
// W 표의 한 줄이에요: 명령·프레임·param1~7, 종류, 이름과 값.
struct RowCase {
    const char* name; std::uint16_t command; std::uint8_t frame; double p[7]; RowKind kind; bool locked; const char* title; const char* value;
};
const RowCase kRows[] = {
    {"W1", 22, 3, {15, 0, 0, kNaN, 35.1587, 129.1604, 50}, RowKind::Takeoff, false, "이륙", "50 m"},
    {"W2", 84, 3, {0, 0, 0, kNaN, 35.1587, 129.1604, 30.46}, RowKind::Takeoff, false, "VTOL 이륙", "30.5 m"},
    {"W3", 22, 0, {0, 0, 0, 0, 47.397, 8.5455, 585}, RowKind::Takeoff, false, "이륙", "0, 0, 0, 0, 47.397, 8.5455, 585"},
    {"W4", 16, 3, {0, 0, 0, kNaN, 35.1605, 129.1604, 50}, RowKind::Waypoint, false, "웨이포인트", "50 m"},
    {"W5", 16, 3, {10, 0, 0, kNaN, 35.1605, 129.1604, 30.04}, RowKind::Waypoint, false, "웨이포인트", "30 m"},
    {"W6", 20, 2, {0, 0, 0, 0, 0, 0, 0}, RowKind::End, false, "끝나면", ""},
    {"W7", 21, 3, {0, 0, 0, kNaN, 35.1605, 129.1604, 0}, RowKind::End, false, "끝나면", ""},
    {"W8", 0, 0, {0, 0, 0, 0, 0, 0, 0}, RowKind::Locked, true, "패턴 (편집 불가)", ""},
    {"W9", 178, 2, {1, 5, -1, 0, 0, 0, 0}, RowKind::Other, false, "명령 178", "1, 5, -1"},
    {"W10", 93, 2, {0, 0, 0, 0, 0, 0, 0}, RowKind::Other, false, "명령 93", ""},
    {"W11", 201, 3, {0, 0, 0, 0, 35.1591658, 129.1611946, 10}, RowKind::Other, false, "명령 201", "0, 0, 0, 0, 35.1591658, 129.1611946, 10"},
    {"W12", 187, 2, {0.5, kNaN, kNaN, kNaN, kNaN, kNaN, 0}, RowKind::Other, false, "명령 187", "0.5"},
    {"W13", 16, 0, {0, 0, 0, kNaN, 47.398, 8.5455, 560.25}, RowKind::Other, false, "웨이포인트", "0, 0, 0, —, 47.398, 8.5455, 560.25"},
    {"W14", 16, 3, {0, 0, 0, 0, 0, 0, 50}, RowKind::Other, false, "웨이포인트", "0, 0, 0, 0, 0, 0, 50"},
    {"W15", 22, 3, {0, 0, 0, kNaN, kNaN, kNaN, 20}, RowKind::Other, false, "이륙", "0, 0, 0, —, —, —, 20"},
    {"W16", 21, 3, {0, 0, 0, kNaN, 35.1587, 129.1604, 0}, RowKind::Other, false, "착륙", "0, 0, 0, —, 35.1587, 129.1604"},
    {"W17", 22, 3, {0, 0, 0, kNaN, 35.1587, 129.1604, kNaN}, RowKind::Takeoff, false, "이륙", "—"},
};
MissionEntry entryOfRow(std::uint16_t command, std::uint8_t frame, const double (&p)[7])
{
    MissionEntry entry;
    entry.id = kgc::mission::nextMissionId();
    entry.item.command = command;
    entry.item.frame = frame;
    entry.item.param1 = p[0];
    entry.item.param2 = p[1];
    entry.item.param3 = p[2];
    entry.item.param4 = p[3];
    entry.item.param5 = p[4];
    entry.item.param6 = p[5];
    entry.item.param7 = p[6];
    return entry;
}
// 점프 표의 한 줄이에요(id 101~112 목록의 8번이 id 108의 177). 대상 999는 없는 id예요.
struct JumpCase { const char* name; double param1; double param2; int target; const char* value; };
const JumpCase kJumps[] = {
    {"W18", 9, 2, 103, "3, 2"},
    {"W19", 9, 2, 0, "—, 2"},
    {"W20", 9, -1, 112, "12, -1"},
    {"W21", 9, 0, 103, "3"},
    {"W22", 9, 2, 999, "—, 2"},
};
// 쿼드플레인 이륙 표의 한 줄이에요.
struct RelativeCase { const char* name; std::uint16_t command; double p[7]; RowKind kind; bool relative; const char* value; };
const RelativeCase kRelatives[] = {
    {"W23 relative", 84, {0, 0, 0, 0, 47.397, 8.5455, 520}, RowKind::Takeoff, true, "520 m"},
    {"W23 plain", 84, {0, 0, 0, 0, 47.397, 8.5455, 520}, RowKind::Takeoff, false, "0, 0, 0, 0, 47.397, 8.5455, 520"},
    {"W24", 16, {0, 0, 0, kNaN, 47.398, 8.5455, 560.25}, RowKind::Other, true, "0, 0, 0, —, 47.398, 8.5455, 560.25"},
    {"W25", 84, {0, 0, 0, 0, 47.397, 8.5455, kNaN}, RowKind::Takeoff, true, "—"},
};
// commandTitle 목록의 한 줄이에요.
struct CommandCase { const char* name; std::uint16_t command; const char* title; };
const CommandCase kCommands[] = {
    {"22", 22, "이륙"}, {"84", 84, "VTOL 이륙"}, {"16", 16, "웨이포인트"}, {"20", 20, "RTL"}, {"21", 21, "착륙"},
    {"85", 85, "VTOL 착륙 지점"}, {"178", 178, "명령 178"}, {"17", 17, "명령 17"}, {"0", 0, "명령 0"},
};
// endTitle 표의 열(끝 항목이 없을 때 기체가 하는 일)과 줄(명령)이에요. 데이터 줄 이름은 "명령 열"이에요(예: "20 Circle").
const std::pair<EndWithoutItem, const char*> kNones[] = {
    {EndWithoutItem::Unknown, "Unknown"}, {EndWithoutItem::Hover, "Hover"}, {EndWithoutItem::Circle, "Circle"}, {EndWithoutItem::Rtl, "Rtl"}};
const std::pair<std::uint16_t, std::array<const char*, 4>> kEnds[] = {
    {0, {"없음", "제자리", "선회", "RTL (홈에서 선회)"}}, {20, {"RTL", "RTL", "RTL", "RTL"}},
    {21, {"착륙", "착륙", "착륙 지점", "착륙 지점"}}, {85, {"VTOL 착륙 지점", "VTOL 착륙 지점", "VTOL 착륙 지점", "VTOL 착륙 지점"}},
    {16, {"", "", "", ""}}};
// relativeTakeoff의 펌웨어 셋(create(3)·create(12)·create(0))과 종류 다섯이에요. 데이터 줄 이름은 "펌웨어 종류"예요.
const std::pair<std::uint8_t, const char*> kAutopilots[] = {{kAp, "ArduPilot"}, {kPx4, "PX4"}, {kGeneric, "Generic"}};
const std::pair<VehicleClass, const char*> kClasses[] = {
    {kMc, "Multicopter"}, {kFw, "FixedWing"}, {kVt, "Vtol"}, {kOther, "Other"}, {kUnknown, "Unknown"}};
// warningText 목록의 한 줄이에요(줄 4, 착륙 파라미터 MIS_TKO_LAND_REQ).
struct WarningCase { const char* name; kgc::mission::MissionWarning warning; const char* text; };
const WarningCase kWarnings[] = {
    {"None", kgc::mission::MissionWarning::None, ""},
    {"Pattern", kgc::mission::MissionWarning::Pattern, "패턴 항목 보내기 불가"},
    {"JumpTarget", kgc::mission::MissionWarning::JumpTarget, "4번 항목: 점프 대상 없음"},
    {"WrongKind", kgc::mission::MissionWarning::WrongKind, "4번 항목은 다른 기체 종류용. 삭제 또는 교체"},
    {"NoTakeoff", kgc::mission::MissionWarning::NoTakeoff, "첫 항목이 이 기체용 이륙이 아님. 지상에서 시작 불가"},
    {"NoLanding", kgc::mission::MissionWarning::NoLanding, "착륙 항목 없음. 기체가 거부할 수 있음 (MIS_TKO_LAND_REQ)"},
};
// missionActionName 목록의 한 줄이에요.
struct ActionCase { const char* name; kgc::mission::MissionAction action; const char* text; };
const ActionCase kActions[] = {
    {"None", kgc::mission::MissionAction::None, ""},
    {"Start", kgc::mission::MissionAction::Start, "Start"},
    {"StartInAir", kgc::mission::MissionAction::StartInAir, "StartInAir"},
    {"Continue", kgc::mission::MissionAction::Continue, "Continue"},
    {"GoFrom", kgc::mission::MissionAction::GoFrom, "GoFrom"},
};
struct StatsCase { const char* name; double meters; double seconds; const char* text; };
const StatsCase kStats[] = {
    {"1234.5", 1234.5, 185, "1.2 km · 약 3분"}, {"0", 0, 0, ""}, {"0 30", 0, 30, ""}, {"0.4", 0.4, 1, "0 m · 약 1분"},
    {"258.5", 258.5, 29, "259 m · 약 1분"}, {"999.6", 999.6, 90, "1 km · 약 2분"}, {"25000", 25000, 5400, "25 km · 약 90분"},
    {"12345", 12345, 89.9, "12.3 km · 약 1분"}, {"500", 500, 149, "500 m · 약 2분"}, {"nan", kNaN, 60, "— · 약 1분"},
};
}
class MissionTextTest : public QObject {
    Q_OBJECT
private slots:
    void test_T13_command_title_data() { addRows(kCommands); }
    /** T13: 명령 이름은 22·84·16·20·21·85만 제 이름이고 그 밖은 "명령 %1"이에요(§7.13 commandTitle). */
    void test_T13_command_title()
    {
        QFETCH(int, index);
        const CommandCase& c = kCommands[index];
        QCOMPARE(kgc::mission::commandTitle(c.command), QString::fromUtf8(c.title));
    }
    void test_T13_end_title_data()
    {
        QTest::addColumn<int>("row");
        QTest::addColumn<int>("column");
        for (int row = 0; row < int(std::size(kEnds)); ++row)
            for (int column = 0; column < int(std::size(kNones)); ++column)
                QTest::addRow("%d %s", int(kEnds[row].first), kNones[column].second) << row << column;
    }
    /** T13: 끝 고르기 이름은 명령과 "끝 항목이 없을 때 기체가 하는 일"로 정해져요(§7.13 endTitle 표). */
    void test_T13_end_title()
    {
        QFETCH(int, row);
        QFETCH(int, column);
        const auto& [command, titles] = kEnds[row];
        QCOMPARE(kgc::mission::endTitle(command, kNones[column].first), QString::fromUtf8(titles[column]));
    }
    void test_T13_row_title_value_data() { addRows(kRows); }
    /** T13: 줄 이름과 값 글(m 글, 고도 모름 "—", 뒤의 0·NaN 빼기, 가운데 NaN "—", 끝·패턴은 빈 글)이에요(§7.13 W1~W17). */
    void test_T13_row_title_value()
    {
        QFETCH(int, index);
        const RowCase& c = kRows[index];
        MissionEntry entry = entryOfRow(c.command, c.frame, c.p);
        entry.locked = c.locked;
        QCOMPARE(kgc::mission::rowTitle(entry, c.kind), QString::fromUtf8(c.title));
        QCOMPARE(kgc::mission::rowValue({entry}, 0, c.kind), QString::fromUtf8(c.value));
    }
    void test_T13_jump_value_data() { addRows(kJumps); }
    /** T13: 점프 줄의 첫 수는 param1이 아니라 대상 줄의 지금 번호이고, 대상이 없으면 "—"예요(§7.13 W18~W22). */
    void test_T13_jump_value()
    {
        QFETCH(int, index);
        const JumpCase& c = kJumps[index];
        Entries entries;
        for (int i = 0; i < 12; ++i) {
            entries << entryOfRow(16, 3, {0, 0, 0, 0, kNLat, kNLon, 50});
            entries.last().id = 101 + i;
        }
        MissionEntry jump;
        jump.id = 108;
        jump.item.command = 177;
        jump.item.frame = 2;
        jump.item.param1 = c.param1;
        jump.item.param2 = c.param2;
        jump.jumpTarget = c.target;
        entries[7] = jump;
        QCOMPARE(kgc::mission::rowValue(entries, 7, RowKind::Other), QString::fromUtf8(c.value));
    }
    void test_T13_relative_value_data() { addRows(kRelatives); }
    /** T13: 쿼드플레인의 이륙 줄은 프레임과 상관없이 param7을 고도로 보여요(§7.13 W23~W25). */
    void test_T13_relative_value()
    {
        QFETCH(int, index);
        const RelativeCase& c = kRelatives[index];
        const MissionEntry entry = entryOfRow(c.command, 0, c.p);
        QCOMPARE(kgc::mission::rowValue({entry}, 0, c.kind, c.relative), QString::fromUtf8(c.value));
    }
    void test_T13_relative_takeoff_data()
    {
        QTest::addColumn<int>("firmware");
        QTest::addColumn<int>("vehicleClass");
        for (int firmware = 0; firmware < int(std::size(kAutopilots)); ++firmware)
            for (int vehicleClass = 0; vehicleClass < int(std::size(kClasses)); ++vehicleClass)
                QTest::addRow("%s %s", kAutopilots[firmware].second, kClasses[vehicleClass].second) << firmware << vehicleClass;
    }
    /** T13: 이륙 고도를 높이로 보는 것은 ArduPilot의 VTOL뿐이고 나머지 열넷은 거짓이에요(§7.13 relativeTakeoff). */
    void test_T13_relative_takeoff()
    {
        QFETCH(int, firmware);
        QFETCH(int, vehicleClass);
        const std::uint8_t autopilot = kAutopilots[firmware].first;
        const VehicleClass kind = kClasses[vehicleClass].first;
        QCOMPARE(kgc::mission::relativeTakeoff(rulesFor(autopilot), kind), autopilot == kAp && kind == kVt);
    }
    void test_T13_stats_text_data() { addRows(kStats); }
    /** T13: 거리 글은 0이면 빈 글이고, 분은 반올림하되 1분 아래는 1분이에요(§7.13 statsText). */
    void test_T13_stats_text()
    {
        QFETCH(int, index);
        const StatsCase& c = kStats[index];
        QCOMPARE(kgc::mission::statsText(MissionStats{c.meters, c.seconds}), QString::fromUtf8(c.text));
    }
    void test_T13_warning_text_data() { addRows(kWarnings); }
    /** T13: 경고 줄 글은 w1~w5이고 착륙 경고는 파라미터 이름을 넣어요(§7.13 warningText). */
    void test_T13_warning_text()
    {
        QFETCH(int, index);
        const WarningCase& c = kWarnings[index];
        QCOMPARE(kgc::mission::warningText({c.warning, 4}, QStringLiteral("MIS_TKO_LAND_REQ")), QString::fromUtf8(c.text));
    }
    void test_T13_action_name_data() { addRows(kActions); }
    /** T13: 로그의 동작 이름은 열거 이름 그대로이고 None은 빈 글이에요(§7.13 missionActionName). */
    void test_T13_action_name()
    {
        QFETCH(int, index);
        const ActionCase& c = kActions[index];
        QCOMPARE(kgc::mission::missionActionName(c.action), QString::fromLatin1(c.text));
    }
};
QTEST_GUILESS_MAIN(MissionTextTest)
#include "test_T13_mission_text.moc"
