// [0.8.0 2.7] specs/features/0.8.0-addon-code.md
// [0.7.0 1.2 2.2] specs/features/0.7.0-mission-code.md
// [0.6.0 §12 3] specs/features/0.6.0-fly.md
// [0.6.0 5.4] specs/features/0.6.0-fly.md
// [0.1.0 T1–T6] specs/features/0.1.0-link.md
#pragma once
#include <chrono>
namespace kgc::vehicle::states {
inline constexpr double kMilliUnits = 1000.0;
inline constexpr unsigned kUnknownUnsigned16 = 65535;
inline constexpr unsigned kUnknownSatellites = 255;
// 항법 목표는 ArduPilot 2 Hz·PX4 1 Hz보다 넉넉히 3초 안 오면 비워요.
inline constexpr std::chrono::milliseconds kNavTargetStale{3000};
// 비행 상태는 EXTENDED_SYS_STATE 1 Hz 다섯 번, 5초 안 오면 비워요.
inline constexpr std::chrono::milliseconds kFlightStale{5000};
// 컴포넌트는 HEARTBEAT 1 Hz 다섯 번, 5초 안 오면 목록에서 빼요.
inline constexpr std::chrono::milliseconds kComponentStale{5000};
// 위치를 앎으로 보는 가장 낮은 GPS fix_type이에요(3 = 3D). 그 전에는 홈을 알 때만 위치를 채워요.
inline constexpr int kPositionFixMin = 3;
// 실패 까닭으로 덧붙이는 기체 메시지의 가장 낮은 중요도예요(MAV_SEVERITY_NOTICE).
inline constexpr int kReasonSeverityMax = 5;
}
