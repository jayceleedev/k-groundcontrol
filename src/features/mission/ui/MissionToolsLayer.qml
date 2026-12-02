// [0.7.0 6.10 6.14] specs/features/0.7.0-mission-code.md
// [0.7.0 6.5-10 6.5-16 6.6-8 T40] specs/features/0.7.0-mission.md
/** 제어 단추가 있는 지도 부품의 왼쪽 위 편집 띠와 지도 아래 가운데의 미션 토스트예요(레이어 id missionTools, order 80).
 * 입력: 얹힌 지도 부품 mapPane(showControls·크기·자리), MissionEditController(editing·canUndo·canRedo·statsText·toast)와
 *       MissionController(transferring·transferText·canCancel·canSend·sendHint·sysid·toast)예요.
 * 출력: 편집 중에만 missionStrip(이름, 되돌리기·다시 하기, 거리·시간, 보내기 또는 전송 글과 취소, 완료)을 보여요.
 *       띠 위의 누르기·끌기·휠은 지도로 가지 않아요. 토스트 missionToast는 열린 패널 위에도 보이고 6초 뒤 닫혀요.
 * 실패: 제어 단추가 없는 지도 부품에는 띠도 토스트도 없어요. 흐린 보내기 단추에 마우스를 올리면 그 이유를 풍선으로 보여요.
 * 흐름:
 * 1. missionUndo·missionRedo — takeKeys → MissionEditController.undo·redo로 되돌리거나 다시 해요.
 * 2. missionSend — takeKeys → MissionController.send(sysid) → MissionService::send로 보내요(빈 초안이면 대신 지울지 물어요).
 * 3. missionCancel — takeKeys → MissionController.cancel → Job::cancel로 전송을 취소해요.
 * 4. missionDone — takeKeys → MissionEditController.leave로 편집을 꺼요.
 */
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import QtLocation
import Kgc.Ui
import Kgc.Mission

MapItemGroup {
    id: missionTools
    property var mapPane
    Rectangle {
        objectName: "missionStrip"
        parent: missionTools.mapPane
        visible: missionTools.mapPane.showControls && MissionEditController.editing
        anchors.left: parent.left
        anchors.top: parent.top
        anchors.margins: Theme.inset
        width: Math.min(row.implicitWidth + Theme.inset * 2, parent.width - Theme.inset * 2)
        height: row.implicitHeight + Theme.inset * 2
        color: Theme.surface
        border.color: Theme.lineStrong
        radius: Theme.radiusSmall
        // 띠 위의 누르기·끌기·휠이 지도로 내려가지 않게 받아요.
        MouseArea {
            objectName: "missionStripInputBlock"
            anchors.fill: parent
            acceptedButtons: Qt.AllButtons
            onWheel: (wheel) => wheel.accepted = true
        }
        RowLayout {
            id: row
            anchors.fill: parent
            anchors.margins: Theme.inset
            spacing: Theme.inset
            Text {
                text: qsTr("미션 편집")
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize
                font.bold: true
                color: Theme.ink
            }
            IconButton {
                objectName: "missionUndo"
                name: "arrow-back-up"
                hint: qsTr("되돌리기")
                enabled: MissionEditController.canUndo
                focusPolicy: Qt.NoFocus
                onClicked: { MissionEditController.takeKeys(); MissionEditController.undo() }
            }
            IconButton {
                objectName: "missionRedo"
                name: "arrow-forward-up"
                hint: qsTr("다시 하기")
                enabled: MissionEditController.canRedo
                focusPolicy: Qt.NoFocus
                onClicked: { MissionEditController.takeKeys(); MissionEditController.redo() }
            }
            Text {
                objectName: "missionStats"
                Layout.fillWidth: true
                text: { const language = translator.language; return MissionEditController.statsText }
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize
                color: Theme.inkMuted
                elide: Text.ElideRight
            }
            Text {
                objectName: "missionTransfer"
                visible: MissionController.transferring
                text: { const language = translator.language; return MissionController.transferText }
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize
                color: Theme.ink
            }
            ActionButton {
                objectName: "missionCancel"
                visible: MissionController.canCancel
                kind: "secondary"
                text: qsTr("취소")
                focusPolicy: Qt.NoFocus
                onClicked: { MissionEditController.takeKeys(); MissionController.cancel() }
            }
            // 흐린 단추는 마우스 올림을 받지 못해, 이유 풍선은 감싼 항목의 HoverHandler로 보여요.
            Item {
                visible: !MissionController.transferring
                implicitWidth: send.implicitWidth
                implicitHeight: send.implicitHeight
                ActionButton {
                    id: send
                    objectName: "missionSend"
                    anchors.fill: parent
                    kind: "primary"
                    text: qsTr("보내기")
                    icon.source: "qrc:/kgc/icons/upload.svg"
                    enabled: MissionController.canSend
                    focusPolicy: Qt.NoFocus
                    onClicked: { MissionEditController.takeKeys(); MissionController.send(MissionController.sysid) }
                }
                HoverHandler { id: sendHover }
                HintTip {
                    text: { const language = translator.language; return MissionController.sendHint }
                    visible: sendHover.hovered && text !== ""
                }
            }
            ActionButton {
                objectName: "missionDone"
                kind: "secondary"
                text: qsTr("완료")
                icon.source: "qrc:/kgc/icons/check.svg"
                focusPolicy: Qt.NoFocus
                onClicked: { MissionEditController.takeKeys(); MissionEditController.leave() }
            }
        }
    }
    Popup {
        id: toastPopup
        objectName: "missionToast"
        parent: Overlay.overlay
        function place() {
            const pane = missionTools.mapPane
            const at = pane.mapToItem(parent, 0, 0)
            x = at.x + (pane.width - width) / 2
            y = at.y + pane.height - height - Theme.inset
        }
        width: Math.min(implicitWidth, Theme.dialogWidth, missionTools.mapPane.width - Theme.inset * 2)
        modal: false; focus: false; closePolicy: Popup.NoAutoClose; padding: 0; background: null
        contentItem: Toast { id: toast; objectName: "missionToastText"; wrapMode: Text.Wrap }
        onAboutToShow: place()
        onWidthChanged: if (visible) place()
        onHeightChanged: if (visible) place()
    }
    TimerBox { id: toastTimer; interval: Theme.missionToastMs; onTriggered: toastPopup.close() }
    // 좌 메뉴가 열고 닫힐 때 지도의 폭이 자리보다 먼저 바뀌어서 다음 차례에 자리를 다시 정해요.
    Connections { target: missionTools.mapPane; enabled: toastPopup.visible; function onWidthChanged() { Qt.callLater(toastPopup.place) } function onHeightChanged() { Qt.callLater(toastPopup.place) } }
    function show(text) {
        if (!missionTools.mapPane.showControls) return
        if (toastPopup.opened && text.startsWith(toast.text + "\n")) { toast.text = text; return }   // 늦게 온 기체 글은 같은 실패의 토스트에 덧붙는 줄이라 닫힘 시간을 다시 세지 않아요.
        toast.text = text
        toastPopup.open()
        toastTimer.restart()
    }
    Connections { target: MissionController; function onToast(text) { missionTools.show(text) } }
    Connections { target: MissionEditController; function onToast(text) { missionTools.show(text) } }
}
