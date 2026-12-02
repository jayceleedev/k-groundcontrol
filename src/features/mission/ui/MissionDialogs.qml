// [0.7.0 6.13 6.14] specs/features/0.7.0-mission-code.md
// [0.7.0 6.2-7 6.2-19 6.4-1 6.4-2 6.4-3 6.5-37 6.5-38 6.5-39 6.5-40 6.5-41 T24 T32] specs/features/0.7.0-mission.md
/** 미션 파일 창 둘(열기·저장)과 물음 둘(보낼지·지울지)이에요. 상단바 미션 메뉴가 부르는 크기 0의 항목이에요.
 * 입력: MissionEditController(plansFolder·saveUrl·openPlan·saveAs·empty·warningText·takeKeys)와
 *       MissionController(canSend·sysid·send·clear, clearWanted·vehicleChanged)예요.
 * 출력: 열기·저장 창은 늘 데이터 폴더 missions에서 열리고 거르개는 "미션 파일 (*.plan)"이에요. 저장 이름은 지금 파일, 없으면 이름 + ".plan"이에요.
 *       저장된 미션을 열었고 줄이 있고 보낼 수 있으면 "이 미션을 기체로 보내시겠습니까?"를 한 번 물어요(경고 줄의 글과 함께).
 * 실패: 물음은 물은 때의 기체에만 보내고, 활성 기체가 바뀌면 닫히며 아무것도 보내지 않아요. 취소하면 아무것도 안 해요.
 * 흐름:
 * 1. openFile·saveFile — 시작 폴더를 missions로 두고 창을 열고, 고르면 openPlan·saveAs를 불러요.
 * 2. openSaved — openPlan으로 열고, 보낼 수 있으면 sysid를 적어 missionSendQuestion을 열고, 보내기를 고르면 MissionController.send(sysid)를 불러요.
 * 3. askClear(메뉴, 빈 초안의 보내기) — sysid를 적어 missionClearQuestion을 열고, 지우기를 고르면 MissionController.clear(sysid)를 불러요.
 */
import QtQuick
import QtQuick.Controls
import QtQuick.Dialogs
import Kgc.Ui
import Kgc.Mission

Item {
    id: dialogs
    property int sysid: -1                      // 물음이 열린 때의 기체예요. 답할 때 그 기체가 더는 활성이 아니면 보내거나 지우지 않아요.
    function openFile() { openDialog.currentFolder = MissionEditController.plansFolder; openDialog.open() }
    function saveFile() { saveDialog.currentFolder = MissionEditController.plansFolder; saveDialog.selectedFile = MissionEditController.saveUrl; saveDialog.open() }
    function openSaved(url) {
        if (!MissionEditController.openPlan(url) || MissionEditController.empty || !MissionController.canSend) return
        sysid = MissionController.sysid
        sendQuestion.open()
    }
    function askClear() { sysid = MissionController.sysid; clearQuestion.open() }
    FileDialog {
        id: openDialog
        objectName: "missionOpenDialog"
        title: qsTr("미션 파일 열기")
        nameFilters: [qsTr("미션 파일 (*.plan)")]
        onAccepted: MissionEditController.openPlan(selectedFile)
    }
    FileDialog {
        id: saveDialog
        objectName: "missionSaveDialog"
        fileMode: FileDialog.SaveFile
        defaultSuffix: "plan"
        title: qsTr("미션 파일 저장")
        nameFilters: [qsTr("미션 파일 (*.plan)")]
        onAccepted: MissionEditController.saveAs(selectedFile)
    }
    ConfirmDialog {
        id: sendQuestion
        objectName: "missionSendQuestion"
        parent: Overlay.overlay
        anchors.centerIn: parent
        title: qsTr("이 미션을 기체로 보내시겠습니까?")
        text: { const language = translator.language; return MissionEditController.warningText }
        confirmText: qsTr("보내기")
        onAccepted: MissionController.send(dialogs.sysid)
        onClosed: MissionEditController.takeKeys()
    }
    ConfirmDialog {
        id: clearQuestion
        objectName: "missionClearQuestion"
        parent: Overlay.overlay
        anchors.centerIn: parent
        danger: true
        title: qsTr("기체 미션을 지우시겠습니까?")
        confirmText: qsTr("지우기")
        onAccepted: MissionController.clear(dialogs.sysid)
        onClosed: MissionEditController.takeKeys()
    }
    Connections {
        target: MissionController
        function onClearWanted() { dialogs.askClear() }
        function onVehicleChanged() { sendQuestion.close(); clearQuestion.close() }
    }
}
