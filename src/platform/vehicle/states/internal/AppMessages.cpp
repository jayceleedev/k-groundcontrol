// [0.8.0 2.13] specs/features/0.8.0-addon-code.md
#include <kgc/vehicle/states/AppMessages.h>
#include <kgc/comm/mavlink/Mavlink.h>
namespace kgc::vehicle::states {
const QList<std::uint32_t>& appReadMessageIds()
{
    // 앱이 받아서 읽는 스트림이에요. 미션 주고받기의 답(MISSION_REQUEST 따위)과 COMMAND_ACK는 프로토콜의 답이라 간격과 상관없어 빼요.
    // PARAM_VALUE도 답이지만 ArduPilot은 이 번호의 간격으로 파라미터 보내기의 빠르기를 정해서, 플러그인이 늦추면 앱의 내려받기와
    // 쓰기 확인이 시간을 넘겨요. 그래서 목록에 둬요.
    static const QList<std::uint32_t> ids{
        MAVLINK_MSG_ID_HEARTBEAT, MAVLINK_MSG_ID_SYS_STATUS, MAVLINK_MSG_ID_PARAM_VALUE, MAVLINK_MSG_ID_GPS_RAW_INT,
        MAVLINK_MSG_ID_ATTITUDE, MAVLINK_MSG_ID_GLOBAL_POSITION_INT, MAVLINK_MSG_ID_MISSION_CURRENT,
        MAVLINK_MSG_ID_MISSION_ITEM_REACHED, MAVLINK_MSG_ID_POSITION_TARGET_GLOBAL_INT, MAVLINK_MSG_ID_AUTOPILOT_VERSION,
        MAVLINK_MSG_ID_HOME_POSITION, MAVLINK_MSG_ID_EXTENDED_SYS_STATE, MAVLINK_MSG_ID_STATUSTEXT,
        MAVLINK_MSG_ID_ORBIT_EXECUTION_STATUS};
    return ids;
}
}
