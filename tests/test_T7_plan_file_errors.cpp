// [0.7.0 4.9 T7] specs/features/0.7.0-mission-code.md
// [0.7.0 7.7.7 T7] specs/features/0.7.0-mission-code.md
#include "test_T4_mission_rows.h"
#include "MissionEdits.h"
#include "PlanFile.h"
#include <kgc/mission/Errors.h>
using kgc::mission::MissionError;
using kgc::mission::parsePlan;
namespace {
// 항목 줄은 HEAD와 TAIL 사이에 넣어요.
constexpr char kHead[] = R"({"fileType":"Plan","version":1,"mission":{"firmwareType":3,"plannedHomePosition":[0,0,0],"items":[)";
constexpr char kTail[] = "]}}";
constexpr char kOk[] = R"({"type":"SimpleItem","command":16,"frame":3,"autoContinue":true,"params":[0,0,0,null,35.1,129.1,50]})";
// error가 없으면 열림이고 home·줄을 봐요. 줄은 "명령 f틀 [일곱 값]"이고 점프는 " >대상 줄", 패턴은 C예요.
struct ReadCase {
    const char* name; bool items; QByteArray json; std::optional<MissionError> error; int item;
    double homeLat = kNaN, homeLon = kNaN, homeAlt = kNaN; QStringList rows = {};
};
using E = MissionError;
const ReadCase kReads[] = {
    {"R1", false, "", E::FileNotPlan, 0},
    {"R2", false, "{", E::FileNotPlan, 0},
    {"R3", false, "[]", E::FileNotPlan, 0},
    {"R4", false, R"({"fileType":"Mission","version":1})", E::FileNotPlan, 0},
    {"R5", false, R"({"fileType":"Plan","version":2,"mission":{}})", E::FileVersion, 0},
    {"R6", false, R"({"fileType":"Plan","version":0,"mission":{"firmwareType":3,"plannedHomePosition":[0,0,0],"items":[]}})", E::FileNotPlan, 0},
    {"R7", false, R"({"fileType":"Plan","mission":{"firmwareType":3,"plannedHomePosition":[0,0,0],"items":[]}})", E::FileNotPlan, 0},
    {"R8", false, R"({"fileType":"Plan","version":1})", E::FileNotPlan, 0},
    {"R9", false, R"({"fileType":"Plan","version":1,"mission":{"version":3,"firmwareType":3,"plannedHomePosition":[0,0,0],"items":[]}})",
     E::FileVersion, 0},
    {"R10", false, R"({"fileType":"Plan","version":1,"mission":{"version":1,"firmwareType":3,"plannedHomePosition":[0,0,0],"items":[]}})",
     std::nullopt, 0},
    {"R11", false, R"({"fileType":"Plan","version":1,"mission":{"firmwareType":3,"plannedHomePosition":[0,0],"items":[]}})", E::FileNotPlan, 0},
    {"R12", false, R"({"fileType":"Plan","version":1,"mission":{"plannedHomePosition":[0,0,0],"items":[]}})", E::FileNotPlan, 0},
    {"R13", false, R"({"fileType":"Plan","version":1,"mission":{"firmwareType":3,"plannedHomePosition":[0,0,0]}})", E::FileNotPlan, 0},
    {"R14", false, R"({"fileType":"Plan","version":1,"mission":{"firmwareType":3,"plannedHomePosition":[35.1587,129.1604,null],"items":[]}})",
     std::nullopt, 0, 35.1587, 129.1604},
    {"R15", false, R"({"fileType":"Plan","version":1,"mission":{"firmwareType":3,"vehicleType":"x","plannedHomePosition":[null,null,12],"items":[]}})",
     std::nullopt, 0},
    {"R16", false, R"({"fileType":"Mission","version":1,"mission":{"firmwareType":3,"plannedHomePosition":[0,0,0],"items":[]}})", E::FileNotPlan, 0},
    {"R17", false, R"({"fileType":"Plan","version":1,"mission":{"version":"3","firmwareType":3,"plannedHomePosition":[0,0,0],"items":[]}})",
     std::nullopt, 0},
    {"R18", false, R"({"fileType":"Plan","version":1,"mission":{"version":0,"firmwareType":3,"plannedHomePosition":[0,0,0],"items":[]}})",
     std::nullopt, 0},
    {"R19", false, R"({"fileType":"Plan","version":1,"mission":{"version":2.5,"firmwareType":3,"plannedHomePosition":[0,0,0],"items":[]}})",
     E::FileVersion, 0},
    {"R20", false, R"({"fileType":"Plan","version":1,"mission":{"version":null,"firmwareType":3,"plannedHomePosition":[0,0,0],"items":[]}})",
     std::nullopt, 0},
    {"R21", false, R"({"fileType":"Plan","version":1,"mission":{"firmwareType":3,"plannedHomePosition":["35.1587",129.1604,3],"items":[]}})",
     std::nullopt, 0},
    {"R22", false, R"({"fileType":"Plan","version":1,"mission":{"firmwareType":3,"plannedHomePosition":[35.1587,129.1604,"3"],"items":[]}})",
     std::nullopt, 0, 35.1587, 129.1604},
    {"I1", true, kOk, std::nullopt, 0, kNaN, kNaN, kNaN, {"16 f3 [0, 0, 0, nan, 35.1, 129.1, 50]"}},
    {"I2", true, QByteArray(kOk) + R"(,{"type":"Bad"})", E::FileItem, 2},
    {"I3", true, R"({"type":"SimpleItem","command":16,"frame":3,"autoContinue":true,"params":[0,0,0,0,0,0]})", E::FileItem, 1},
    {"I4", true, R"({"type":"SimpleItem","command":16,"frame":3,"autoContinue":1,"params":[0,0,0,0,0,0,0]})", E::FileItem, 1},
    {"I5", true, R"({"type":"SimpleItem","frame":3,"autoContinue":true,"params":[0,0,0,0,0,0,0]})", E::FileItem, 1},
    {"I6", true, R"({"type":"SimpleItem","command":16,"autoContinue":true,"params":[0,0,0,0,0,0,0]})", E::FileItem, 1},
    {"I7", true, R"({"type":"SimpleItem","command":16,"frame":3,"autoContinue":true,"params":["a",0,0,0,0,0,0]})", E::FileItem, 1},
    {"I8", true, R"({"type":"SimpleItem","command":70000,"frame":3,"autoContinue":true,"params":[0,0,0,0,0,0,0]})", E::FileItem, 1},
    {"I9", true, R"({"type":"SimpleItem","command":16.5,"frame":3,"autoContinue":true,"params":[0,0,0,0,0,0,0]})", E::FileItem, 1},
    {"I10", true, R"({"type":"SimpleItem","command":16,"frame":-1,"autoContinue":true,"params":[0,0,0,0,0,0,0]})", E::FileItem, 1},
    {"I11", true, "5", E::FileItem, 1},
    {"I12", true, R"({"type":"SimpleItem","command":178,"frame":2,"autoContinue":true,"params":[0,0,0,0,"a",true,null]})", std::nullopt, 0,
     kNaN, kNaN, kNaN, {"178 f2 [0, 0, 0, 0, nan, nan, nan]"}},
    {"I13", true, R"({"type":"SimpleItem","command":16,"frame":3,"autoContinue":true,"params":[0,0,0,null],"coordinate":[35.1,129.1]})",
     E::FileItem, 1},
    {"I14", true, R"({"type":"SimpleItem","command":16,"frame":3,"autoContinue":true,"param1":1,"param2":2,"param3":3,"param4":null,"coordinate":[35.1,129.1,50]})",
     E::FileItem, 1},
    {"I15", true, R"({"type":"ComplexItem"})", std::nullopt, 0, kNaN, kNaN, kNaN, {"C"}},
    {"I16", true, R"({"type":"SimpleItem","command":16,"frame":11,"autoContinue":true,"params":[0,0,0,0,35.1,129.1,null]},{"type":"SimpleItem","command":16,"frame":5,"autoContinue":true,"params":[0,0,0,0,35.1,129.1,9]})",
     std::nullopt, 0, kNaN, kNaN, kNaN, {"16 f10 [0, 0, 0, 0, 35.1, 129.1, nan]", "16 f0 [0, 0, 0, 0, 35.1, 129.1, 9]"}},
    {"I17", true, R"({"type":"SimpleItem","command":16,"frame":3,"autoContinue":true,"params":[0,0,0,null,9],"coordinate":[35.1,129.1]})",
     E::FileItem, 1},
    {"J1", true, QByteArray(kOk) + R"(,{"type":"SimpleItem","doJumpId":2,"command":177,"frame":2,"autoContinue":true,"params":[5,1,0,0,0,0,0]})",
     E::FileJump, 2},
    {"J2", true, QByteArray(kOk) + R"(,{"type":"SimpleItem","doJumpId":2,"command":177,"frame":2,"autoContinue":true,"params":[null,1,0,0,0,0,0]})",
     E::FileJump, 2},
    {"J3", true, R"({"type":"ComplexItem","doJumpId":1},{"type":"SimpleItem","doJumpId":2,"command":177,"frame":2,"autoContinue":true,"params":[1,1,0,0,0,0,0]})",
     E::FileJump, 2},
    {"J4", true, R"({"type":"SimpleItem","doJumpId":4,"command":16,"frame":3,"autoContinue":true,"params":[0,0,0,0,35.1,129.1,9]},{"type":"SimpleItem","doJumpId":4,"command":16,"frame":3,"autoContinue":true,"params":[0,0,0,0,35.2,129.1,9]},{"type":"SimpleItem","doJumpId":9,"command":177,"frame":2,"autoContinue":true,"params":[4,1,0,0,0,0,0]},{"type":"SimpleItem","doJumpId":10,"command":177,"frame":2,"autoContinue":true,"params":[10,1,0,0,0,0,0]})",
     std::nullopt, 0, kNaN, kNaN, kNaN,
     {"16 f3 [0, 0, 0, 0, 35.1, 129.1, 9]", "16 f3 [0, 0, 0, 0, 35.2, 129.1, 9]", "177 f2 [4, 1, 0, 0, 0, 0, 0] >1",
      "177 f2 [10, 1, 0, 0, 0, 0, 0] >4"}},
    // 표에 없는 규칙(plan.md 항목 읽기): params는 일곱 칸이어야 하고, 2~4칸도 숫자나 null이어야 해요.
    {"plan.md eight cells", true, R"({"type":"SimpleItem","command":16,"frame":3,"autoContinue":true,"params":[0,0,0,0,0,0,0,0]})",
     E::FileItem, 1},
    {"plan.md cell 2 text", true, R"({"type":"SimpleItem","command":16,"frame":3,"autoContinue":true,"params":[0,"a",0,0,0,0,0]})",
     E::FileItem, 1},
    {"plan.md cell 3 bool", true, R"({"type":"SimpleItem","command":16,"frame":3,"autoContinue":true,"params":[0,0,true,0,0,0,0]})",
     E::FileItem, 1},
    {"plan.md cell 4 array", true, R"({"type":"SimpleItem","command":16,"frame":3,"autoContinue":true,"params":[0,0,0,[],0,0,0]})",
     E::FileItem, 1},
};
QString rowText(const Entries& entries, const MissionEntry& entry)
{
    if (entry.locked) return QStringLiteral("C");
    QString text = describe(entry.item);
    if (entry.item.command == 177) text += QStringLiteral(" >%1").arg(kgc::mission::indexOfId(entries, entry.jumpTarget) + 1);
    return text;
}
}
class PlanErrorsTest : public QObject {
    Q_OBJECT
private slots:
    void test_T7_read_data() { addRows(kReads); }
    /** T7: 읽기는 JSON → fileType → 뿌리 판 → mission → mission 판 → 필수 키 → 항목 → 점프 차례로 거절하고, 받는 판·홈 모름·고도 null·vehicleType 없음을 받아요(§7.7.7). */
    void test_T7_read()
    {
        QFETCH(int, index);
        const ReadCase& c = kReads[index];
        const QByteArray bytes = c.items ? QByteArray(kHead) + c.json + kTail : c.json;
        const auto got = parsePlan(bytes);
        QCOMPARE(got.has_value(), !c.error.has_value());
        if (!got) {
            QCOMPARE(got.error().error, kgc::mission::make(*c.error));
            QCOMPARE(got.error().item, c.item);
            return;
        }
        QVERIFY(same(got->home.latDeg, c.homeLat) && same(got->home.lonDeg, c.homeLon) && same(got->home.altAmslM, c.homeAlt));
        QCOMPARE(got->firmwareType, 3);
        QCOMPARE(got->vehicleType, 0);
        QStringList rows;
        for (const MissionEntry& entry : got->entries) rows << rowText(got->entries, entry);
        QCOMPARE(rows, c.rows);
    }
};
QTEST_GUILESS_MAIN(PlanErrorsTest)
#include "test_T7_plan_file_errors.moc"
