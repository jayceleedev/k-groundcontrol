// [0.7.0 3.2 T3] specs/features/0.7.0-mission-code.md
#include <kgc/vehicle/firmware/MissionItem.h>
#include <kgc/comm/mavlink/Mavlink.h>
namespace kgc::vehicle::firmware {
bool usesDegrees(std::uint8_t frame)
{
    switch (frame) {
    case MAV_FRAME_GLOBAL: case MAV_FRAME_GLOBAL_RELATIVE_ALT: case MAV_FRAME_GLOBAL_TERRAIN_ALT:
    case MAV_FRAME_GLOBAL_INT: case MAV_FRAME_GLOBAL_RELATIVE_ALT_INT: case MAV_FRAME_GLOBAL_TERRAIN_ALT_INT:
        return true;
    default:
        return false;
    }
}
bool isNavCommand(std::uint16_t command)
{
    // 번호가 NAV 범위 밖인 셋도 ArduPilot은 비행 항목으로 실행해요(Plane 4.7.3 AP_Mission.cpp is_nav_cmd).
    switch (command) {
    case MAV_CMD_NAV_SET_YAW_SPEED: case MAV_CMD_NAV_SCRIPT_TIME: case MAV_CMD_NAV_ATTITUDE_TIME:
        return true;
    default:
        return command >= 1 && command <= MAV_CMD_NAV_LAST;
    }
}
}
