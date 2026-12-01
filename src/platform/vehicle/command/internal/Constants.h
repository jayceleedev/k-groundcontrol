// [0.7.0 2.3 T1] specs/features/0.7.0-mission-code.md
#pragma once
#include <chrono>
namespace kgc::vehicle::command {
// ACK 뒤 HEARTBEAT로 모드·시동 상태를 확인하는 시간이에요(HEARTBEAT 1 Hz 세 번).
inline constexpr std::chrono::milliseconds kConfirmTimeout{3000};
// 이유 없이 실패한 뒤 늦게 오는 기체 이유 글을 더 듣는 시간이에요.
inline constexpr std::chrono::milliseconds kReasonGrace{1000};
}
