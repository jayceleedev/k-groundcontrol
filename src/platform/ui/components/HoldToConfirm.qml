// [0.8.0 2.5.2] specs/features/0.8.0-addon-code.md
// [0.7.0 6.3-4] specs/features/0.7.0-mission.md
// [0.0.2 T11 T12] specs/features/0.0.2-theme.md
/** 실수로 누르지 않도록 누른 시간을 확인해요.
 * 입력: text, holdMs(기본값은 모든 엔진에서 읽는 UiValues.holdToConfirmMs)를 받고 confirmed()를 한 번 내요.
 * 출력: 누르는 동안 progress가 차고, 단추의 빨간 외곽선이 progress만큼 왼쪽부터 채워져요(다 차면 오른쪽 변까지 닫혀요).
 *       holdMs를 채운 누름마다 confirmed를 한 번 내요. 누르면 초점을 가져가고 Tab으로도 초점이 와요.
 *       파란 초점 테두리는 키보드로 온 초점(Tab·Backtab·단축키)일 때만 보이고, 누름으로 가져간 초점에서는 기본 회색 외곽선이에요.
 * 실패: 일찍 떼거나 비활성화하면 진행률을 비우고 confirmed를 내지 않아요. 누름을 받은 뒤에 초점을 가져가므로
 *       그 초점 이동(열린 입력란의 확정)으로 흐려지면 그 누름은 취소되고, 다시 켜진 뒤의 누름은 처음부터 다시 재요.
 *       Space를 누르고 있는 동안 오는 자동 반복 키는 뗌도 새 누름도 아니라서 재던 시간이 끊기지 않아요.
 */
import QtQuick
import Kgc.Ui

ActionButton {
    id: control
    property int holdMs: UiValues.holdToConfirmMs
    property real progress: 0
    signal confirmed()
    kind: "secondary"
    textColor: enabled ? Theme.danger : Theme.inkDisabled
    // Qt가 누름보다 먼저 초점을 옮기면(ClickFocus) 열린 입력란의 확정으로 흐려진 단추에 누름이 남아 pressed가 풀리지 않아요.
    // 그래서 누름을 받은 뒤에 초점을 가져가요. 그 초점 이동으로 흐려지면 Qt가 그 누름을 취소해요.
    focusPolicy: Qt.TabFocus
    onPressed: forceActiveFocus(Qt.MouseFocusReason)
    // 누름으로 가져간 초점에 파란 테두리를 그리면 누르는 동안 빨간 외곽선 옆에 파란 선이 남아요.
    // 그래서 키보드로 온 초점(visualFocus)일 때만 초점 테두리를 그리고, 그 밖에는 기본 회색 외곽선이에요.
    // 초점 테두리는 빨간 외곽선과 같은 굵기예요. 반올림하지 않은 lineWidth * 2로 그리면 배율이 작을 때 빨간 선 안쪽에 파란 테두리가 비쳐요.
    outlineColor: visualFocus ? Theme.focus : Theme.line
    outlineWidth: visualFocus ? Theme.holdOutlineWidth : Theme.lineWidth
    // X11은 Space를 누르고 있으면 자동 반복으로 뗌·누름 짝을 계속 보내요. Button이 그것을 받으면 pressed가 끊겨
    // 재기가 처음부터 다시 시작되고 파생 단추가 누를 때의 값을 다시 기억하므로, Button에 닿기 전에 받아 버려요.
    Keys.onPressed: event => { event.accepted = event.key === Qt.Key_Space && event.isAutoRepeat }
    Keys.onReleased: event => { event.accepted = event.key === Qt.Key_Space && event.isAutoRepeat }
    onPressedChanged: {
        if (pressed && enabled) { progress = 0; fill.restart(); deadline.restart() }
        else { deadline.stop(); fill.stop(); progress = 0 }
    }
    onEnabledChanged: if (!enabled) { deadline.stop(); fill.stop(); progress = 0 }
    TimerBox { id: deadline; interval: control.holdMs; onTriggered: if (control.pressed && control.enabled) control.confirmed() }
    NumberAnimation { id: fill; target: control; property: "progress"; from: 0; to: 1; duration: control.holdMs }
    // 단추 크기의 외곽선을 왼쪽 progress만큼만 보여 줘서 왼쪽 변이 먼저, 위아래 변이 함께 자라고 오른쪽 변이 마지막에 닫혀요.
    Item {
        objectName: "holdOutline"
        width: control.width * control.progress
        height: control.height
        clip: true
        Rectangle {
            width: control.width
            height: control.height
            color: "transparent"
            radius: control.radius
            border.width: Theme.holdOutlineWidth
            border.color: Theme.danger
        }
    }
}
