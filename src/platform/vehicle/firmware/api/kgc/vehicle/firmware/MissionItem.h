// [0.7.0 3.2 T3] specs/features/0.7.0-mission-code.md
#pragma once
#include <cstdint>
namespace kgc::vehicle::firmware {
/** 미션 항목 하나예요(홈 항목은 들지 않아요).
 * 입력: 명령 번호 command, 좌표 틀 frame, 일곱 값 param1~7(.plan의 params와 같은 수), 다음 항목으로 저절로 넘어가는지 autocontinue예요.
 * 출력: 초안·파일·전송이 함께 쓰는 값이에요. NaN 칸은 ==로 비교하면 거짓이라 비교하는 쪽이 칸마다 isnan으로 봐요.
 * 실패: 없어요.
 */
struct MissionItem {
    std::uint16_t command = 0;                               // MAV_CMD
    std::uint8_t frame = 0;                                  // MAV_FRAME, 온 그대로. 앱이 만든 줄은 3(자리) 또는 2
    double param1 = 0, param2 = 0, param3 = 0, param4 = 0;   // NaN 허용
    double param5 = 0, param6 = 0, param7 = 0;               // 전역 틀이면 위도(도)·경도(도)·고도(m), 틀 2면 온 수 그대로
    bool autocontinue = true;
};
/** 틀의 param5·6이 도(위도·경도)인지 알려요.
 * 입력: MAV_FRAME 값 frame이에요.
 * 출력: 전역 틀(0·3·5·6·10·11)이면 참이에요. 참이면 선 위의 x·y는 도 × 1e7이에요.
 * 실패: 그 밖의 틀은 거짓이에요.
 */
bool usesDegrees(std::uint8_t frame);
/** 비행 항목(기체가 가거나 머무는 명령)인지 알려요.
 * 입력: MAV_CMD 번호 command예요.
 * 출력: 1 이상 95(MAV_CMD_NAV_LAST) 이하이거나 213·42702·42703이면 참이에요(뒤의 셋도 ArduPilot이 비행 항목으로 실행해요).
 * 실패: 그 밖의 번호는 거짓이에요.
 */
bool isNavCommand(std::uint16_t command);
}
