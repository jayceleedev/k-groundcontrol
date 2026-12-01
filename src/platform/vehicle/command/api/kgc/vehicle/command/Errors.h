// [0.7.0 2.3 T1] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/vehicle/command/ModuleId.h>
#include <QString>
#include <cstdint>
namespace kgc::vehicle::command {
/** 단계 목록의 실행이 끝까지 가지 못한 까닭을 나타내요.
 * 입력: 큐의 실패(링크 없음·응답 없음·기체 사라짐·밀림), ACK 거부, 확인 시간 초과예요.
 * 출력: 각 상황에 대응하는 StepError 값이에요. 화면 글은 errorText가 만들어요.
 * 실패: 없어요.
 */
enum class StepError : std::uint16_t {
    NoLink = 1, NoAck, Denied, Unsupported, TemporarilyRejected, Failed, ModeNotChanged, ArmNotChanged, Preempted, Gone
};
/** 단계 오류를 공통 코드로 바꿔요.
 * 입력: 바꿀 StepError인 error예요.
 * 출력: vehicle/command 모듈 번호와 오류 번호를 담은 ErrorCode예요.
 * 실패: 없어요.
 */
inline kgc::app::errors::ErrorCode make(StepError error) { return {kModuleId, static_cast<std::uint16_t>(error)}; }
/** 단계 오류를 화면 글로 바꿔요(번역 문맥 "Command").
 * 입력: 공통 오류 코드 error예요.
 * 출력: 지금 언어의 글이에요.
 * 실패: 다른 모듈의 코드와 모르는 번호는 빈 글이에요.
 */
QString errorText(kgc::app::errors::ErrorCode error);
}
