// [0.7.0 6.13 6.15] specs/features/0.7.0-mission-code.md
// [0.7.0 6.3-1 6.3-2 6.3-3 6.3-4 6.5-3 6.6-4 T35 T36 T37] specs/features/0.7.0-mission.md
/** 상단바의 미션 시작 단추예요(상단바 id mission.start, 순서 10, 묶음 5).
 * 입력: MissionController의 startText·canStart·startHint와 누를 때 기억하는 sysid·armed·startAction·listRevision이에요.
 * 출력: "미션 시작"·"이어가기"·"미션 진행 중"과 재생 아이콘이에요. 길게 다 누르면 그 할 일을 해요.
 *       흐린 동안 마우스를 올리면 missionStartTip이 흐린 이유를 보여요.
 * 실패: 흐린 단추는 누를 수 없어요. 누른 때와 기체·시동·할 일·목록 판이 다르면 아무것도 보내지 않아요.
 *       종류를 알고 시작 단계가 없는 기체면 컨트롤러가 이 항목을 숨겨요.
 * 흐름:
 * 1. 누르기 시작 — MissionHoldButton이 그때의 값을 기억하고 초점을 가져가요.
 * 2. 다 누름 — MissionController.start(기억한 값) → MissionService::start → Vehicle::steps()가 단계를 보내요.
 * 3. 실패로 끝남 — MissionController.toast가 미션 토스트에 "<동작> 실패. <이유>"를 보여요.
 */
import QtQuick
import Kgc.Ui
import Kgc.Mission

// 흐린 단추에는 마우스 올림이 오지 않으므로 감싼 Item의 HoverHandler가 풍선을 열어요.
Item {
    implicitWidth: button.implicitWidth
    implicitHeight: button.implicitHeight
    MissionHoldButton {
        id: button
        objectName: "topbar_mission.start"
        text: { const language = translator.language; return MissionController.startText }
        icon.source: "qrc:/kgc/icons/player-play.svg"
        enabled: MissionController.canStart
        onConfirmed: MissionController.start(pressedSysid, pressedArmed, pressedAction, pressedRevision)
    }
    HoverHandler { id: hover }
    HintTip {
        objectName: "missionStartTip"
        text: { const language = translator.language; return MissionController.startHint }
        visible: hover.hovered && !button.enabled && text !== ""
    }
}
