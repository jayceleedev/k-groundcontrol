// [0.7.0 4.2 6.2] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/mission/ModuleId.h>
#include <QString>
#include <cstdint>
namespace kgc::mission {
/** 미션을 보내거나 받거나 열거나 시작하지 못한 까닭을 나타내요.
 * 입력: 스펙 §7.2의 실패 상황이에요(보내기 전 검사, 기체 응답, 시작 뒤 확인, 파일).
 * 출력: 각 상황에 대응하는 MissionError 값이에요. 화면 글은 errorText가 만들어요.
 * 실패: 없어요.
 */
enum class MissionError : std::uint16_t {
    NoLink = 1, Gone, ClassUnknown, Busy, InMission, PolicyDenied, NotReady,
    LockedItem, NoTakeoffPoint, NoPosition, JumpTarget,
    NoAnswer, Stalled, VehicleDenied, NoSpace, Unsupported, BadItem, VehicleError, VehicleCancelled, DifferentAfterSend,
    SeqNotChanged,
    FileOpen, FileNotPlan, FileVersion, FileItem, FileJump, FileWrite
};
/** 미션 오류를 공통 코드로 바꿔요.
 * 입력: 바꿀 MissionError인 error예요.
 * 출력: mission 모듈 번호(115)와 오류 번호를 담은 ErrorCode예요.
 * 실패: 없어요.
 */
inline kgc::app::errors::ErrorCode make(MissionError error) { return {kModuleId, static_cast<std::uint16_t>(error)}; }
/** 미션과 단계 실행의 오류를 줄 번호 없이 화면 글로 바꿔요(MissionText의 failureText(error, 0)).
 * 입력: 공통 오류 코드 error예요.
 * 출력: 지금 언어의 글이에요. mission 코드는 번역 문맥 "Mission"의 글이고, 줄 번호를 넣는 글은 번호 없는 글이거나 "?"예요.
 *       vehicle/command 코드(StepError)는 그 모듈의 errorText 글(문맥 "Command")이에요.
 * 실패: 그 밖의 모듈 코드와 모르는 번호는 빈 글이에요.
 */
QString errorText(kgc::app::errors::ErrorCode error);
}
