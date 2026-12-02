// [0.7.0 5.8 T11] specs/features/0.7.0-mission-code.md
#include "MissionReadiness.h"
namespace kgc::mission {
namespace {
// 보내기·받기가 함께 쓰는 X1~X3이에요.
std::optional<MissionError> commonBlock(const TransferInput& in)
{
    if (!in.linkOk) return MissionError::NoLink;
    if (!in.classKnown) return MissionError::ClassUnknown;
    if (in.busy) return MissionError::Busy;
    return std::nullopt;
}
}
std::optional<MissionError> writeBlock(const TransferInput& in)
{
    if (const auto block = commonBlock(in)) return block;
    // 시동이 걸린 채 미션 모드면 기체가 나는 목록을 바꾸지 않아요.
    if (in.armed && in.inMissionMode) return MissionError::InMission;
    if (in.denied) return MissionError::PolicyDenied;
    return std::nullopt;
}
std::optional<MissionError> readBlock(const TransferInput& in)
{
    if (const auto block = commonBlock(in)) return block;
    if (in.denied) return MissionError::PolicyDenied;
    return std::nullopt;
}
}
