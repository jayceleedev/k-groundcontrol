// [0.7.0 2.2] specs/features/0.7.0-mission-code.md
#include <kgc/vehicle/states/VehicleMessage.h>
#include "Constants.h"
namespace kgc::vehicle::states {
bool isReason(const VehicleMessage& message)
{
    return message.severity <= kReasonSeverityMax && !message.text.isEmpty();
}
}
