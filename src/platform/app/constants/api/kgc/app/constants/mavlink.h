// [0.7.0 2.1] specs/features/0.7.0-mission-code.md
// [0.1.0 T1–T6] specs/features/0.1.0-link.md
#pragma once
#include <chrono>
#include <cstdint>
namespace kgc::app::constants {
inline constexpr std::chrono::milliseconds kGcsHeartbeatPeriod{1000};
inline constexpr std::chrono::milliseconds kLinkLossTimeout{3500};
inline constexpr std::uint8_t kGcsSysid = 255;
inline constexpr std::uint8_t kGcsCompid = 190;
inline constexpr std::chrono::milliseconds kAckTimeout{1200};
inline constexpr int kAckRetries = 3;
// MAVLink 정수 좌표의 위도·경도 배율(도 × 1e7)이에요.
inline constexpr double kCoordinateScale = 10000000.0;
// 1/100 단위(cm 등)의 배율이에요.
inline constexpr double kCentimetresPerMetre = 100.0;
}
