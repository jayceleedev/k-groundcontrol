// [0.7.0 2.3 T1] specs/features/0.7.0-mission-code.md
// [0.6.0 5.11.3 T9] specs/features/0.6.0-fly.md
#include "StepPacking.h"
namespace kgc::vehicle::command {
CommandLong toCommandLong(const kgc::vehicle::firmware::CommandStep& step)
{
    return {step.command, step.param1, step.param2, step.param3, step.param4, step.param5, step.param6, step.param7, 1};
}
CommandInt toCommandInt(const kgc::vehicle::firmware::CommandStep& step)
{
    return {step.command, step.frame, step.param1, step.param2, step.param3, step.param4, step.x, step.y, step.z, 1};
}
kgc::vehicle::outbound::OutboundKind outboundKindOf(const kgc::vehicle::firmware::CommandStep& step)
{
    return step.command == MAV_CMD_COMPONENT_ARM_DISARM ? kgc::vehicle::outbound::OutboundKind::Arm
                                                        : kgc::vehicle::outbound::OutboundKind::Motion;
}
StepError errorOf(MAV_RESULT result)
{
    switch (result) {
    case MAV_RESULT_DENIED: return StepError::Denied;
    case MAV_RESULT_UNSUPPORTED: return StepError::Unsupported;
    case MAV_RESULT_TEMPORARILY_REJECTED: return StepError::TemporarilyRejected;
    default: return StepError::Failed;
    }
}
StepError errorOf(CommandFailure failure)
{
    switch (failure) {
    case CommandFailure::Timeout: return StepError::NoAck;
    case CommandFailure::Gone: return StepError::Gone;
    case CommandFailure::NoLink: return StepError::NoLink;
    case CommandFailure::Preempted: return StepError::Preempted;
    }
    return StepError::Failed;
}
}
