// [0.1.0] specs/features/0.1.0-link.md
// [0.6.0 5.5] specs/features/0.6.0-fly.md
// [0.1.1 T1 T2 T3] specs/features/0.1.1-link-hardening.md
// [0.1.0 T1–T6] specs/features/0.1.0-link.md
#include "ArduPilotPlugin.h"
#include <kgc/comm/mavlink/Mavlink.h>
namespace kgc::vehicle::firmware {
QString ArduPilotPlugin::displayName() const { return "ArduPilot"; }
QList<StreamRequest> ArduPilotPlugin::streamRequests() const
{
    // EXTRA2는 VFR_HUD를 실어요. ArduPilot SITL은 이 스트림을 0으로 두어서 따로 청하지 않으면 VFR_HUD가 오지 않아요.
    return {{MAV_DATA_STREAM_EXTENDED_STATUS, 2}, {MAV_DATA_STREAM_POSITION, 4}, {MAV_DATA_STREAM_EXTRA1, 10},
            {MAV_DATA_STREAM_EXTRA2, 4}};
}
}
