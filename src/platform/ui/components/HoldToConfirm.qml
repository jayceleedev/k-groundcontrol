// [0.7.0 6.3-4] specs/features/0.7.0-mission.md
// [0.0.2 T11 T12] specs/features/0.0.2-theme.md
/** 실수로 누르지 않도록 누른 시간을 확인해요.
 * 입력: text, holdMs를 받고 confirmed()를 한 번 내요.
 * 출력: progress가 채워지고 holdMs를 채운 누름마다 confirmed를 한 번 내요. 누르면 초점을 가져가고 Tab으로도 초점이 와요.
 * 실패: 일찍 떼거나 비활성화하면 진행률을 비우고 confirmed를 내지 않아요. 누름을 받은 뒤에 초점을 가져가므로
 *       그 초점 이동(열린 입력란의 확정)으로 흐려지면 그 누름은 취소되고, 다시 켜진 뒤의 누름은 처음부터 다시 재요.
 */
import QtQuick
import Kgc.Ui

ActionButton {
    id: control
    property int holdMs: uiSettingValues.holdToConfirmMs
    property real progress: 0
    signal confirmed()
    kind: "secondary"
    textColor: enabled ? Theme.danger : Theme.inkDisabled
    // Qt가 누름보다 먼저 초점을 옮기면(ClickFocus) 열린 입력란의 확정으로 흐려진 단추에 누름이 남아 pressed가 풀리지 않아요.
    // 그래서 누름을 받은 뒤에 초점을 가져가요. 그 초점 이동으로 흐려지면 Qt가 그 누름을 취소해요.
    focusPolicy: Qt.TabFocus
    onPressed: forceActiveFocus(Qt.MouseFocusReason)
    onPressedChanged: {
        if (pressed && enabled) { progress = 0; fill.restart(); deadline.restart() }
        else { deadline.stop(); fill.stop(); progress = 0 }
    }
    onEnabledChanged: if (!enabled) { deadline.stop(); fill.stop(); progress = 0 }
    TimerBox { id: deadline; interval: control.holdMs; onTriggered: if (control.pressed && control.enabled) control.confirmed() }
    NumberAnimation { id: fill; target: control; property: "progress"; from: 0; to: 1; duration: control.holdMs }
    Rectangle {
        anchors.left: parent.left
        anchors.bottom: parent.bottom
        width: parent.width * control.progress
        height: Theme.holdProgressHeight
        color: Theme.danger
    }
}
