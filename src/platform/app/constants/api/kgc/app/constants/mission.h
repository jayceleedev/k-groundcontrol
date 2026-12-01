// [0.7.0 2.1] specs/features/0.7.0-mission-code.md
#pragma once
#include <chrono>
namespace kgc::app::constants {
// COUNT·REQUEST_LIST·REQUEST_INT·CLEAR_ALL에 답이 없을 때 다시 보내기까지 기다리는 시간이에요.
inline constexpr std::chrono::milliseconds kMissionAnswerTimeout{1500};
// 처음 보낸 뒤 다시 보내는 횟수예요.
inline constexpr int kMissionRetries = 5;
// 올리는 중 기체의 요청이 이만큼 없으면 멈춘 것으로 봐요.
inline constexpr std::chrono::milliseconds kMissionIdleTimeout{10000};
// 마지막 항목을 보낸 뒤 ACK를 기다리는 시간이에요.
inline constexpr std::chrono::milliseconds kMissionFinalTimeout{3000};
}
