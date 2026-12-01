// [0.7.0 3.11 T3] specs/features/0.7.0-mission-code.md
// [0.7.0 1.2] specs/features/0.7.0-mission-code.md
// [0.6.0 5.5] specs/features/0.6.0-fly.md
#pragma once
#include <cstdint>
namespace kgc::vehicle::firmware {
// ArduPilot에 요청하는 EXTENDED_SYS_STATE 간격(1 Hz, µs)이에요.
inline constexpr std::int32_t kExtendedSysStateIntervalUs = 1000000;
// ArduPlane LOITER_RADIUS_DEFAULT(m)예요. WP_LOITER_RAD 절댓값이 kLoiterRadiusSmallM 이하이면 이 값으로 돌아요.
inline constexpr double kLoiterRadiusDefaultM = 60.0;
inline constexpr double kLoiterRadiusSmallM = 1.0;
// PX4가 COMMAND_INT 위도·경도 INT32_MAX를 "그대로"로 읽는 첫 버전(1.12)이에요.
inline constexpr int kPx4KeepLatLonMajor = 1;
inline constexpr int kPx4KeepLatLonMinor = 12;
inline constexpr double kMissionAltitudeNudgeM = 0.002;   // ArduPilot이 cm로 자를 때 원하는 cm가 남게 더하는 값(m)이에요.
inline constexpr float kUnsigned8Max = 255.0F;            // ArduPilot이 8비트 칸에 담는 가장 큰 수예요(16 W, 18).
inline constexpr float kUnsigned16Max = 65535.0F;         // 16비트 칸에 담는 가장 큰 수예요.
inline constexpr float kSigned16Max = 32767.0F;           // 177 되풀이 수(ArduPilot)와 목표 번호(PX4)의 가장 큰 수예요.
inline constexpr float kTurnsRadiusMaxM = 2550.0F;        // ArduPilot이 18의 반지름으로 담는 가장 큰 값(m)이에요.
inline constexpr int kPx4MissionStateMajor = 1;           // mission_state를 채우는 첫 PX4 버전(1.17)이에요.
inline constexpr int kPx4MissionStateMinor = 17;
}
