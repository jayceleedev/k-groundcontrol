// [0.8.0 2.14] specs/features/0.8.0-addon-code.md
// [0.2.0 T1] specs/features/0.2.0-fcflash.md
#pragma once
#include <cstdint>
namespace kgc::app::crc {
inline constexpr std::uint32_t kBootloaderCrcPolynomial = 0xEDB88320;
inline constexpr std::uint32_t kBootloaderCrcInitial = 0;
// RTCM3 프레임 끝의 CRC-24Q예요. 다항식은 24번 비트까지 적은 값이고, 셈은 아래 24비트만 남겨요.
inline constexpr std::uint32_t kRtcmCrcPolynomial = 0x1864CFB;   // [0.8.1] CRC-24Q(RTCM3), 24번 비트 포함
inline constexpr std::uint32_t kRtcmCrcMask = 0xFFFFFF;
}
