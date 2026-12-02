// [0.7.0 7.11.1 7.11.2 T11] specs/features/0.7.0-mission-code.md
// [0.7.0 7.11.3 T11] specs/features/0.7.0-mission-code.md
#include "test_T4_mission_rows.h"
#include "MissionReadiness.h"
using kgc::mission::DraftRelation;
using kgc::mission::MissionAction;
using kgc::mission::MissionBlock;
using kgc::mission::MissionError;
using kgc::mission::MissionReadiness;
using kgc::mission::ReadinessInput;
using kgc::mission::TransferInput;
using kgc::mission::readBlock;
using kgc::mission::rowReadiness;
using kgc::mission::startReadiness;
using kgc::mission::writeBlock;
namespace {
// 바탕(링크·종류 참, 나머지 거짓)에서 바꾼 칸과 두 판정이에요.
struct BlockCase { const char* name; TransferInput input; std::optional<MissionError> write; std::optional<MissionError> read; };
//                                        linkOk classKnown busy armed inMissionMode denied
const BlockCase kBlocks[] = {
    {"X1", {false, false, true, true, true, true}, MissionError::NoLink, MissionError::NoLink},
    {"X2", {true, false, true, true, true, true}, MissionError::ClassUnknown, MissionError::ClassUnknown},
    {"X3", {true, true, true, true, true, true}, MissionError::Busy, MissionError::Busy},
    {"X4 X5", {true, true, false, true, true, true}, MissionError::InMission, MissionError::PolicyDenied},
    {"X4", {true, true, false, true, true, false}, MissionError::InMission, std::nullopt},
    {"X4 armed", {true, true, false, true, false, false}, std::nullopt, std::nullopt},
    {"X4 mode", {true, true, false, false, true, false}, std::nullopt, std::nullopt},
    {"X5", {true, true, false, false, false, true}, MissionError::PolicyDenied, MissionError::PolicyDenied},
    {"base", {true, true, false, false, false, false}, std::nullopt, std::nullopt},
};
// §7.11의 바탕이에요. A는 공중에서 이어가기, G는 땅(A에서 시동 꺼짐·착륙 1·현재 항목 없음)이에요.
enum class Base { A, G };
ReadinessInput baseInput(Base base)
{
    ReadinessInput in;
    in.hasSteps = in.classKnown = in.linkOk = in.armed = in.listKnown = in.listStateKnown = true;
    in.startsWithTakeoff = in.needsTakeoff = true;
    in.landedState = 2;
    in.count = 4;
    in.airStartRow = 2;
    in.relation = DraftRelation::Same;
    in.currentSeq = 3;
    in.currentRow = 3;
    in.total = 4;
    if (base == Base::G) {
        in.armed = false;
        in.landedState = 1;
        in.currentSeq = 0;
        in.currentRow = 0;
    }
    return in;
}
// 바탕에서 표가 적은 칸만 바꿔요(서로 맞지 않는 값이어도 순수 함수의 입력이에요).
using Edit = void (*)(ReadinessInput&);
const Edit kSame = [](ReadinessInput&) {};
// startReadiness 표의 한 줄이에요. hidden이면 action·block·row는 None·None·0이에요.
struct StartCase { const char* name; Base base; Edit edit; bool hidden; MissionAction action; MissionBlock block; int row; };
constexpr auto kA = Base::A, kG = Base::G;
constexpr auto kStart = MissionAction::Start, kAir = MissionAction::StartInAir, kGo = MissionAction::Continue, kNo = MissionAction::None;
const StartCase kStarts[] = {
    {"1 R15", kA, kSame, false, kGo, MissionBlock::None, 3},
    {"2 R10", kG, kSame, false, kStart, MissionBlock::None, 0},
    {"3 R10", kG, [](ReadinessInput& in) { in.landedState = -1; }, false, kStart, MissionBlock::None, 0},
    {"4 R10", kG, [](ReadinessInput& in) { in.landedState = 0; }, false, kStart, MissionBlock::None, 0},
    {"5 R1", kA, [](ReadinessInput& in) { in.hasSteps = false; }, true, kNo, MissionBlock::None, 0},
    {"6 R2", kA, [](ReadinessInput& in) { in.hasSteps = false; in.classKnown = false; }, false, kGo, MissionBlock::ClassUnknown, 3},
    {"7 R2", kA, [](ReadinessInput& in) { in.linkOk = false; }, false, kGo, MissionBlock::NoLink, 3},
    {"8 R3", kA, [](ReadinessInput& in) { in.inMissionMode = true; }, false, kGo, MissionBlock::Running, 3},
    {"9 R14 A5", kA, [](ReadinessInput& in) { in.inMissionMode = true; in.finished = true; }, false, kAir, MissionBlock::None, 2},
    {"10 R3", kA, [](ReadinessInput& in) { in.landedState = 1; in.inMissionMode = true; in.launchesOnGround = true; }, false, kStart,
     MissionBlock::Running, 0},
    {"11 R10", kA, [](ReadinessInput& in) { in.landedState = 1; in.inMissionMode = true; }, false, kStart, MissionBlock::None, 0},
    {"12 R10", kG, [](ReadinessInput& in) { in.inMissionMode = true; in.launchesOnGround = true; }, false, kStart, MissionBlock::None, 0},
    {"13 R4", kA, [](ReadinessInput& in) { in.listKnown = false; }, false, kGo, MissionBlock::NotRead, 3},
    {"14 R4", kA, [](ReadinessInput& in) { in.total = -1; }, false, kGo, MissionBlock::NotRead, 3},
    {"15 R10", kG, [](ReadinessInput& in) { in.total = -1; }, false, kStart, MissionBlock::None, 0},
    {"16 R6", kA, [](ReadinessInput& in) { in.relation = DraftRelation::NoVehicle; }, false, kGo, MissionBlock::Unsent, 3},
    {"17 R7", kA, [](ReadinessInput& in) { in.rejected = true; }, false, kGo, MissionBlock::Rejected, 3},
    {"18 R8", kA, [](ReadinessInput& in) { in.busy = true; }, false, kGo, MissionBlock::Busy, 3},
    {"19 R9", kG, [](ReadinessInput& in) { in.startsWithTakeoff = false; }, false, kStart, MissionBlock::NoTakeoff, 0},
    {"20 R10", kG, [](ReadinessInput& in) { in.startsWithTakeoff = false; in.needsTakeoff = false; }, false, kStart, MissionBlock::None, 0},
    {"21 R11", kA, [](ReadinessInput& in) { in.landedState = 0; }, false, kStart, MissionBlock::LandedUnknown, 0},
    {"22 R15", kA, [](ReadinessInput& in) { in.landedState = 3; }, false, kGo, MissionBlock::None, 3},
    {"23 R15", kA, [](ReadinessInput& in) { in.landedState = 4; }, false, kGo, MissionBlock::None, 3},
    {"24 R14 A1", kA, [](ReadinessInput& in) { in.currentSeq = 0; in.currentRow = 1; }, false, kAir, MissionBlock::None, 2},
    {"25 R14 A2", kA, [](ReadinessInput& in) { in.currentRow = 0; in.total = 0; }, false, kAir, MissionBlock::None, 2},
    {"26 R14 A3 A4", kA, [](ReadinessInput& in) { in.currentRow = 5; }, false, kAir, MissionBlock::None, 2},
    {"27 R14 A4", kA, [](ReadinessInput& in) { in.total = 2; }, false, kAir, MissionBlock::None, 2},
    {"28 R14 A5", kA, [](ReadinessInput& in) { in.finished = true; }, false, kAir, MissionBlock::None, 2},
    {"29 R14 A6", kA, [](ReadinessInput& in) { in.uploadedSinceRun = true; }, false, kAir, MissionBlock::None, 2},
    {"30 R14 A7", kA, [](ReadinessInput& in) { in.inRtlItemMode = true; in.currentIsRtl = true; }, false, kAir, MissionBlock::None, 2},
    {"31 R15", kA, [](ReadinessInput& in) { in.inRtlItemMode = true; }, false, kGo, MissionBlock::None, 3},
    {"32 R15", kA, [](ReadinessInput& in) { in.currentIsRtl = true; }, false, kGo, MissionBlock::None, 3},
    {"33 R14 A8", kA, [](ReadinessInput& in) { in.currentIsTakeoff = true; in.vtol = true; }, false, kAir, MissionBlock::None, 2},
    {"34 R15", kA, [](ReadinessInput& in) { in.vtol = true; }, false, kGo, MissionBlock::None, 3},
    {"35 R15", kA, [](ReadinessInput& in) { in.currentIsTakeoff = true; }, false, kGo, MissionBlock::None, 3},
    {"36 R12", kA, [](ReadinessInput& in) { in.restartBlocks = true; in.restartValue = 1; }, false, kGo, MissionBlock::RestartOn, 3},
    {"37 R15", kA, [](ReadinessInput& in) { in.restartBlocks = true; in.restartValue = 0; }, false, kGo, MissionBlock::None, 3},
    {"38 R13 A6", kA, [](ReadinessInput& in) { in.airStartRow = 0; in.uploadedSinceRun = true; }, false, kAir, MissionBlock::OnlyTakeoff, 0},
    {"39 R15", kA, [](ReadinessInput& in) { in.airStartRow = 0; in.currentRow = 4; }, false, kGo, MissionBlock::None, 4},
    {"40 R14 A4", kA, [](ReadinessInput& in) { in.total = 0; }, false, kAir, MissionBlock::None, 2},
    {"41 R2", kA, [](ReadinessInput& in) { in.classKnown = false; in.linkOk = false; }, false, kGo, MissionBlock::NoLink, 3},
    {"42 R7", kA, [](ReadinessInput& in) { in.busy = true; in.rejected = true; }, false, kGo, MissionBlock::Rejected, 3},
    {"43 R11", kA, [](ReadinessInput& in) { in.armed = false; in.restartBlocks = true; }, false, kStart, MissionBlock::LandedUnknown, 0},
    {"44 R4 A3", kA, [](ReadinessInput& in) { in.listKnown = false; in.count = 0; }, false, kAir, MissionBlock::NotRead, 2},
    {"45 R6", kA, [](ReadinessInput& in) { in.relation = DraftRelation::Unknown; in.rejected = true; }, false, kGo, MissionBlock::Unsent, 3},
    {"46 R2", kA, [](ReadinessInput& in) { in.classKnown = false; in.inMissionMode = true; }, false, kGo, MissionBlock::ClassUnknown, 3},
    {"47 R5 A3", kA, [](ReadinessInput& in) { in.count = 0; in.onlyTakeoff = true; }, false, kAir, MissionBlock::Empty, 2},
    {"48 R3", kA, [](ReadinessInput& in) { in.inMissionMode = true; in.total = -1; }, false, kGo, MissionBlock::Running, 3},
    {"49 R12", kA, [](ReadinessInput& in) { in.restartBlocks = true; in.restartValue = 2; }, false, kGo, MissionBlock::RestartOn, 3},
    {"50 R5", kA, [](ReadinessInput& in) { in.onlyTakeoff = true; in.relation = DraftRelation::Differs; }, false, kGo,
     MissionBlock::OnlyTakeoff, 3},
    {"51 R8", kG, [](ReadinessInput& in) { in.busy = true; in.startsWithTakeoff = false; }, false, kStart, MissionBlock::Busy, 0},
    {"52 R12 A6", kA, [](ReadinessInput& in) { in.airStartRow = 0; in.uploadedSinceRun = true; in.restartBlocks = true; }, false, kAir,
     MissionBlock::RestartUnknown, 0},
    {"53 R4", kG, [](ReadinessInput& in) { in.listStateKnown = false; }, false, kStart, MissionBlock::NotRead, 0},
    {"54 R15", kA, [](ReadinessInput& in) { in.listStateKnown = false; }, false, kGo, MissionBlock::None, 3},
    {"55 R11", kA, [](ReadinessInput& in) { in.landedState = 0; in.listStateKnown = false; }, false, kStart, MissionBlock::LandedUnknown, 0},
    {"56 R4", kA, [](ReadinessInput& in) { in.landedState = 1; in.listStateKnown = false; }, false, kStart, MissionBlock::NotRead, 0},
    {"57 R4", kA, [](ReadinessInput& in) { in.total = -1; in.listStateKnown = false; }, false, kGo, MissionBlock::NotRead, 3},
    {"58 R4", kG, [](ReadinessInput& in) { in.count = 0; in.listStateKnown = false; }, false, kStart, MissionBlock::NotRead, 0},
    {"59 R2", kG, [](ReadinessInput& in) { in.linkOk = false; in.listStateKnown = false; }, false, kStart, MissionBlock::NoLink, 0},
    {"60 R14 A6", kA, [](ReadinessInput& in) { in.uploadedSinceRun = true; in.listStateKnown = false; }, false, kAir, MissionBlock::None, 2},
    {"61 R4", kG, [](ReadinessInput& in) { in.relation = DraftRelation::Unknown; in.listStateKnown = false; }, false, kStart,
     MissionBlock::NotRead, 0},
};
// rowReadiness 표의 한 줄이에요: 부를 때의 줄·비행 줄인지·이륙인지와 기대하는 막힘(hidden이면 숨김)이에요.
struct RowCase { const char* name; Base base; Edit edit; int row; bool navigation; bool takeoff; bool hidden; MissionBlock block; };
const RowCase kRows[] = {
    {"1 G4", kA, kSame, 3, true, false, false, MissionBlock::None},
    {"2 G4", kA, [](ReadinessInput& in) { in.inMissionMode = true; }, 2, true, false, false, MissionBlock::None},
    {"3 G2", kA, kSame, 1, true, true, false, MissionBlock::NotNavigation},
    {"4 R1", kA, [](ReadinessInput& in) { in.hasSteps = false; }, 3, true, false, true, MissionBlock::None},
    {"5 R4", kA, [](ReadinessInput& in) { in.landedState = 4; in.total = -1; }, 3, true, false, false, MissionBlock::NotRead},
    {"6 G1", kA, [](ReadinessInput& in) { in.armed = false; }, 3, false, false, false, MissionBlock::NotInAir},
    {"7 R8", kG, [](ReadinessInput& in) { in.busy = true; }, 3, true, false, false, MissionBlock::Busy},
    {"8 G3", kA, [](ReadinessInput& in) { in.landedState = 3; in.restartBlocks = true; }, 3, true, false, false, MissionBlock::RestartUnknown},
    {"9 R2", kA, [](ReadinessInput& in) { in.classKnown = false; }, 3, true, false, false, MissionBlock::ClassUnknown},
    {"10 R2", kA, [](ReadinessInput& in) { in.linkOk = false; }, 3, true, false, false, MissionBlock::NoLink},
    {"11 G1", kA, [](ReadinessInput& in) { in.landedState = -1; }, 3, true, false, false, MissionBlock::NotInAir},
    {"12 R4", kA, [](ReadinessInput& in) { in.listKnown = false; }, 3, true, false, false, MissionBlock::NotRead},
    {"13 R5", kA, [](ReadinessInput& in) { in.count = 0; }, 3, true, false, false, MissionBlock::Empty},
    {"14 R5", kA, [](ReadinessInput& in) { in.onlyTakeoff = true; }, 3, true, false, false, MissionBlock::OnlyTakeoff},
    {"15 R6", kA, [](ReadinessInput& in) { in.relation = DraftRelation::NoVehicle; }, 3, true, false, false, MissionBlock::Unsent},
    {"16 R7", kA, [](ReadinessInput& in) { in.rejected = true; }, 3, true, false, false, MissionBlock::Rejected},
    {"17 G2", kA, [](ReadinessInput& in) { in.restartBlocks = true; }, 3, false, false, false, MissionBlock::NotNavigation},
    {"18 G3", kA, [](ReadinessInput& in) { in.restartBlocks = true; in.restartValue = 2; }, 3, true, false, false, MissionBlock::RestartOn},
    {"19 G4", kA, [](ReadinessInput& in) { in.listStateKnown = false; }, 3, true, false, false, MissionBlock::None},
    {"20 R4", kG, [](ReadinessInput& in) { in.listStateKnown = false; }, 3, true, false, false, MissionBlock::NotRead},
    {"21 G1", kA, [](ReadinessInput& in) { in.landedState = 0; in.listStateKnown = false; }, 3, true, false, false, MissionBlock::NotInAir},
};
ReadinessInput inputOf(Base base, Edit edit)
{
    ReadinessInput in = baseInput(base);
    edit(in);
    return in;
}
}
class MissionReadinessTest : public QObject {
    Q_OBJECT
private slots:
    void test_T11_transfer_blocks_data() { addRows(kBlocks); }
    /** T11: 보내기·지우기와 받기를 막는 까닭은 링크 → 종류 → 바쁨 → (보내기만) 시동 걸린 미션 모드 → 정책 차례로 처음 맞는 것이에요(X1~X5, §7.11.3). */
    void test_T11_transfer_blocks()
    {
        QFETCH(int, index);
        const BlockCase& c = kBlocks[index];
        QCOMPARE(writeBlock(c.input), c.write);
        QCOMPARE(readBlock(c.input), c.read);
    }
    void test_T11_start_button_data() { addRows(kStarts); }
    /** T11: 시작 단추의 할 일(땅 시작·공중 시작·이어가기)과 흐린 이유는 판정표의 처음 맞는 줄이에요
     *  (§7.11.1의 61줄: 땅에서 다시 받는 중은 막고 공중의 다시 받기는 막지 않음, 쿼드플레인 MIS_RESTART, 숨김 포함; 기능 스펙 §6.3-1·6.3-2). */
    void test_T11_start_button()
    {
        QFETCH(int, index);
        const StartCase& c = kStarts[index];
        const MissionReadiness want{c.hidden, c.action, c.block, c.row};
        QCOMPARE(startReadiness(inputOf(c.base, c.edit)), want);
    }
    void test_T11_go_from_data() { addRows(kRows); }
    /** T11: "길게 눌러 여기부터"는 미션 진행 중에도 되고, 공중이 아니면 "비행 중에만 가능", 비행 줄이 아니거나 이륙이면
     *  "비행 지점 아님"이에요(§7.11.2의 21줄, R1·R2·R4~R8·G1~G4; 기능 스펙 §6.3-13). */
    void test_T11_go_from()
    {
        QFETCH(int, index);
        const RowCase& c = kRows[index];
        const MissionReadiness want = c.hidden ? MissionReadiness{true, MissionAction::None, MissionBlock::None, 0}
                                               : MissionReadiness{false, MissionAction::GoFrom, c.block, c.row};
        QCOMPARE(rowReadiness(inputOf(c.base, c.edit), c.row, c.navigation, c.takeoff), want);
    }
};
QTEST_GUILESS_MAIN(MissionReadinessTest)
#include "test_T11_mission_readiness.moc"
