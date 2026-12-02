// [0.7.0 6.3-1 6.3-2 6.3-13] specs/features/0.7.0-mission.md
// [0.7.0 5.8 T11] specs/features/0.7.0-mission-code.md
#include "MissionReadiness.h"
namespace kgc::mission {
namespace {
// 땅: 착륙 상태 1, 또는 시동이 꺼진 채 모름(−1)이나 0이에요. 시동이 걸린 채 0이면 땅도 공중도 아니에요.
bool onGround(const ReadinessInput& in) { return in.landedState == 1 || (!in.armed && (in.landedState == -1 || in.landedState == 0)); }
// 공중: 시동이 걸린 채 2(공중)·3(이륙 중)·4(착륙 중)예요.
bool inAir(const ReadinessInput& in) { return in.armed && in.landedState >= 2 && in.landedState <= 4; }
// A1~A8: 현재 항목으로는 이어갈 수 없어 이륙 다음 줄부터 다시 시작하는 때예요.
bool startsOver(const ReadinessInput& in)
{
    return in.currentSeq == 0 || in.currentRow == 0 || in.currentRow > in.count || (in.total >= 0 && in.currentRow > in.total)
        || in.finished || in.uploadedSinceRun || (in.inRtlItemMode && in.currentIsRtl) || (in.vtol && in.currentIsTakeoff);
}
// R2, R4~R8: 시작 단추와 여기부터가 함께 쓰는 줄이에요. 막을 까닭이 없으면 None이에요.
MissionBlock commonBlock(const ReadinessInput& in, bool checkRunning)
{
    if (!in.linkOk) return MissionBlock::NoLink;
    if (!in.classKnown) return MissionBlock::ClassUnknown;
    const bool ground = onGround(in);
    const bool air = inAir(in);
    // R3: 기체가 이미 미션을 날고 있어요(땅에서 시동이 걸린 채 미션 모드면 출발하는 종류는 그것도).
    if (checkRunning && in.armed && in.inMissionMode && !in.finished && (air || (ground && in.launchesOnGround)))
        return MissionBlock::Running;
    // 땅에서 다시 받는 동안은 다 받을 때까지, 공중은 현재 항목을 받을 때까지 기다려요.
    if (!in.listKnown || (ground && !in.listStateKnown) || (air && in.total < 0)) return MissionBlock::NotRead;
    if (in.count == 0) return MissionBlock::Empty;
    if (in.onlyTakeoff) return MissionBlock::OnlyTakeoff;
    if (in.relation != DraftRelation::Same) return MissionBlock::Unsent;
    if (in.rejected) return MissionBlock::Rejected;
    if (in.busy) return MissionBlock::Busy;
    return MissionBlock::None;
}
// R12: 쿼드플레인의 공중 시작·이어가기는 MIS_RESTART가 0일 때만 돼요(1이면 이륙 줄부터 다시 시작해 수직 모터가 돌아요).
MissionBlock restartBlock(const ReadinessInput& in)
{
    if (!in.restartBlocks) return MissionBlock::None;
    if (!in.restartValue) return MissionBlock::RestartUnknown;
    return *in.restartValue != 0 ? MissionBlock::RestartOn : MissionBlock::None;
}
MissionReadiness hiddenReadiness()
{
    MissionReadiness readiness;
    readiness.hidden = true;
    return readiness;
}
}
MissionReadiness startReadiness(const ReadinessInput& in)
{
    if (in.classKnown && !in.hasSteps) return hiddenReadiness();
    MissionReadiness readiness;
    const bool ground = onGround(in);
    const bool air = inAir(in);
    readiness.action = MissionAction::Start;
    if (air) {
        readiness.action = startsOver(in) ? MissionAction::StartInAir : MissionAction::Continue;
        readiness.row = readiness.action == MissionAction::StartInAir ? in.airStartRow : in.currentRow;
    }
    readiness.block = commonBlock(in, true);
    if (readiness.block != MissionBlock::None) return readiness;
    if (ground) {
        if (in.needsTakeoff && !in.startsWithTakeoff) readiness.block = MissionBlock::NoTakeoff;
        return readiness;
    }
    if (!air) {
        readiness.block = MissionBlock::LandedUnknown;
        return readiness;
    }
    readiness.block = restartBlock(in);
    if (readiness.block == MissionBlock::None && readiness.action == MissionAction::StartInAir && in.airStartRow == 0)
        readiness.block = MissionBlock::OnlyTakeoff;
    return readiness;
}
MissionReadiness rowReadiness(const ReadinessInput& in, int row, bool navigation, bool takeoff)
{
    if (in.classKnown && !in.hasSteps) return hiddenReadiness();
    MissionReadiness readiness;
    readiness.action = MissionAction::GoFrom;
    readiness.row = row;
    readiness.block = commonBlock(in, false);
    if (readiness.block != MissionBlock::None) return readiness;
    if (!inAir(in)) readiness.block = MissionBlock::NotInAir;
    else if (takeoff || !navigation) readiness.block = MissionBlock::NotNavigation;
    else readiness.block = restartBlock(in);
    return readiness;
}
namespace {
// 보내기·받기가 함께 쓰는 X1~X3이에요.
std::optional<MissionError> transferBlock(const TransferInput& in)
{
    if (!in.linkOk) return MissionError::NoLink;
    if (!in.classKnown) return MissionError::ClassUnknown;
    if (in.busy) return MissionError::Busy;
    return std::nullopt;
}
}
std::optional<MissionError> writeBlock(const TransferInput& in)
{
    if (const auto block = transferBlock(in)) return block;
    // 시동이 걸린 채 미션 모드면 기체가 나는 목록을 바꾸지 않아요.
    if (in.armed && in.inMissionMode) return MissionError::InMission;
    if (in.denied) return MissionError::PolicyDenied;
    return std::nullopt;
}
std::optional<MissionError> readBlock(const TransferInput& in)
{
    if (const auto block = transferBlock(in)) return block;
    if (in.denied) return MissionError::PolicyDenied;
    return std::nullopt;
}
}
