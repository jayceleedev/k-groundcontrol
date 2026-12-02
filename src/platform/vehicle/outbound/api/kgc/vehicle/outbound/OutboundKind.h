// [0.7.0 1.8] specs/features/0.7.0-mission-code.md
// [0.6.0 5.3] specs/features/0.6.0-fly.md
// [0.2.0 S3 S4] specs/features/0.2.0-fcflash.md
// [0.1.0 T1–T6] specs/features/0.1.0-link.md
#pragma once
namespace kgc::vehicle::outbound {
/** 송신 목적을 표시해 이후 안전 정책을 적용할 수 있게 해요.
 * 입력: 시동·이동·명령·설정·미션·그 밖의 송신 목적이에요.
 * 출력: Arm·Motion·Command·Param·Mission·Other 중 하나이며, 명령 큐는 명령마다 CommandOptions.kind(기본 Command; StepRunner의 단계는 시동 Arm, 그 밖 Motion)를, 미션 전송은 Mission을, 하트비트와 스트림 요청은 Other를 사용해요.
 * 실패: 없어요.
 */
enum class OutboundKind { Arm, Motion, Command, Param, Mission, Other };
}
