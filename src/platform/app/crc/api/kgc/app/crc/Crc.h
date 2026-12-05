// [0.8.0 2.14] specs/features/0.8.0-addon-code.md
// [0.2.0 T1] specs/features/0.2.0-fcflash.md
#pragma once
#include <kgc/app/crc/Constants.h>
#include <QByteArrayView>
#include <cstdint>
namespace kgc::app::crc {
/** PX4·ArduPilot 부트로더가 쓰는 CRC-32를 계산해요.
 * 입력: 계산할 bytes와 이어서 계산할 state예요. state를 넘기면 앞 조각의 결과에 이어 붙여 셀 수 있어요.
 * 출력: 다항식 0xEDB88320, 초기값 0, 마지막 XOR 없는 결과예요. zlib의 crc32와는 값이 달라요.
 * 실패: 없어요.
 */
inline std::uint32_t crc32Bootloader(QByteArrayView bytes, std::uint32_t state = kBootloaderCrcInitial)
{
    for (const auto byte : bytes) {
        state ^= static_cast<unsigned char>(byte);
        for (int bit = 0; bit < 8; ++bit)
            state = (state >> 1) ^ ((state & 1) ? kBootloaderCrcPolynomial : 0);
    }
    return state;
}
/** RTCM3 프레임이 쓰는 CRC-24Q를 계산해요.
 * 입력: 프레임의 0xD3부터 내용 끝까지의 bytes예요.
 * 출력: 다항식 0x1864CFB, 초기값 0, 비트 뒤집기와 마지막 XOR 없는 24비트 값이에요. "123456789"는 0xCDE703이에요.
 * 실패: 없어요.
 */
inline std::uint32_t crc24q(QByteArrayView bytes)   // [0.8.1] RTCM3의 CRC-24Q
{
    std::uint32_t crc = 0;
    for (const auto byte : bytes) {
        crc ^= static_cast<std::uint32_t>(static_cast<unsigned char>(byte)) << 16;
        for (int bit = 0; bit < 8; ++bit) {
            crc <<= 1;
            if (crc & (kRtcmCrcMask + 1)) crc ^= kRtcmCrcPolynomial;
        }
    }
    return crc & kRtcmCrcMask;
}
}
