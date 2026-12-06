// [0.8.0 2.10] specs/features/0.8.0-addon-code.md
// [0.7.0 2.1 B4] specs/features/0.7.0-mission-code.md
// [0.5.0 S4] specs/features/0.5.0-map.md
// [0.2.0 T2 T5] specs/features/0.2.0-fcflash.md
#pragma once
namespace kgc::app::job {
/** 작업의 종류를 밝혀 시동 중 규칙을 판정할 수 있게 해요.
 * 입력: BASE §9.2 표의 작업 이름이에요.
 * 출력: 표의 값 전부를 담은 이름표 열거예요. 기능 이름이 들어 있지만 코드 의존은 아니에요.
 * 실패: 없어요.
 */
enum class OperationKind {
    SetupPage, FcFlash, EscFlash, ElrsFlash, TrackerFlash, EscConfig, ElrsConfig, AiWrite, ParamBulk,
    LayoutWrite, MotorTest,
    ParamSingle, Tuning, Autotune,
    TrackerConfig, TrackerCalib, TrackerManual,
    FlyAction, MissionStartStop, Read, MapDownload, MissionWrite,
    AddonCommand,   // [0.8.1] 플러그인의 명령·원시 메시지 — Allow
    AddonInstall    // [0.8.2] 플러그인 설치·업데이트·되돌리기·지우기 — Deny
};
}
