// [0.7.0 5.8 T11] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/mission/Errors.h>
#include <optional>
namespace kgc::mission {
// 보내기·받기·지우기를 막을지 정하는 입력이에요. busy는 전송이 돌거나 단계 실행기가 바쁨, denied는 시동 정책의 거부예요.
struct TransferInput { bool linkOk = false, classKnown = false, busy = false, armed = false, inMissionMode = false, denied = false; };
/** 보내기·지우기를 막는 까닭을 정해요(§5.8 X1~X5, 처음 맞는 것).
 * 입력: 링크·종류·바쁨·시동·미션 모드·정책 거부 in이에요.
 * 출력: 막는 까닭 NoLink·ClassUnknown·Busy·InMission·PolicyDenied 가운데 하나예요.
 * 실패: 막을 까닭이 없으면 빈 값이에요.
 */
std::optional<MissionError> writeBlock(const TransferInput& in);                                       // 보내기, 지우기
/** 받기를 막는 까닭을 정해요(§5.8 X1~X3, X5; 미션 모드는 막지 않아요).
 * 입력: 링크·종류·바쁨·정책 거부 in이에요.
 * 출력: 막는 까닭 NoLink·ClassUnknown·Busy·PolicyDenied 가운데 하나예요.
 * 실패: 막을 까닭이 없으면 빈 값이에요.
 */
std::optional<MissionError> readBlock(const TransferInput& in);
}
