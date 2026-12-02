// [0.7.0 6.11 6.14] specs/features/0.7.0-mission-code.md
// [0.7.0 6.3-4 6.3-13 T36 T37] specs/features/0.7.0-mission.md
/** 길게 눌러야 나가는 미션 단추예요(상단바 시작, 탭의 여기부터). 누르기 시작한 때의 값을 기억해요.
 * 입력: HoldToConfirm의 text·holdMs·enabled와 MissionController(sysid·armed·startAction·listRevision),
 *       MissionEditController.selectedId예요.
 * 출력: 누를 때마다 그때의 기체 pressedSysid, 시동 pressedArmed, 할 일 pressedAction, 목록 판 pressedRevision,
 *       고른 줄 pressedRow를 기억하고, 그 누름에서 HoldToConfirm이 초점을 가져가요. 다 누르면 confirmed를 내요(부르는 쪽이 기억한 값을 넘겨요).
 * 실패: 일찍 떼거나 흐려지면 confirmed가 나오지 않아요. 기억한 값과 지금 값이 다르면 컨트롤러가 아무것도 보내지 않아요.
 */
import QtQuick
import Kgc.Ui
import Kgc.Mission

HoldToConfirm {
    property int pressedSysid: -1
    property bool pressedArmed: false
    property int pressedAction: 0
    property int pressedRevision: -1
    property int pressedRow: 0
    kind: "secondary"
    textColor: enabled ? Theme.ink : Theme.inkDisabled
    // 누를 때마다 오는 pressed 신호에서 그때의 값을 기억해요. 초점은 HoldToConfirm이 이 누름에서 가져가
    // 열린 입력란이 확정돼요(그래서 초안이 달라지면 단추가 흐려지고 그 누름은 취소되어 보내지 않아요).
    onPressed: {
        pressedSysid = MissionController.sysid
        pressedArmed = MissionController.armed
        pressedAction = MissionController.startAction
        pressedRevision = MissionController.listRevision
        pressedRow = MissionEditController.selectedId
    }
}
