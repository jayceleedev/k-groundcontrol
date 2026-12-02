// [0.7.0 6.13] specs/features/0.7.0-mission-code.md
// [0.7.0 6.13 6.14 6.15] specs/features/0.7.0-mission-code.md
// [0.7.0 6.1-6 6.2-16 6.2-19 6.4 6.5-1 6.5-2 6.5-42 T14 T24 T40] specs/features/0.7.0-mission.md
/** 상단바의 미션 이름 단추와 미션 메뉴예요(상단바 id mission.select, 순서 9, 묶음 5).
 * 입력: MissionEditController(title·starred·empty·hasFile·savedPlans와 메뉴의 편집 함수)와 MissionController(canRead·canClear·sysid)예요.
 * 출력: "미션: <이름>"(150 px에서 …로 줄고 별표 missionSelectStar는 그 뒤에 늘 보여요)과 ▾, 누르면 missionMenu를 열고 닫아요.
 *       메뉴는 새 미션·편집·저장된 미션(새 것부터 8개)·파일 열기·저장·다른 이름으로 저장·기체에서 받기·기체 미션 지우기예요.
 * 실패: 줄이 없으면 저장 둘이, 받을 수 없으면 받기가, 지울 수 없으면 지우기가 흐려요. 밖을 누르거나 Esc면 닫히기만 해요.
 * 흐름:
 * 1. 단추 — 메뉴를 열면 MissionEditController.refreshSaved로 저장된 미션을 다시 읽어요.
 * 2. 메뉴 줄 — 메뉴를 닫고 newMission·enter, MissionDialogs의 openSaved·openFile·saveFile·askClear, save,
 *    MissionController.read(sysid, true) 가운데 그 줄의 일을 불러요.
 * 3. 메뉴가 닫힘 — takeKeys로 키를 지도에 돌려요.
 */
import QtQuick
import QtQuick.Controls
import Kgc.Ui
import Kgc.Mission

ActionButton {
    id: button
    objectName: "topbar_mission.select"
    kind: "secondary"
    text: { const language = translator.language; return MissionEditController.title }
    // ActionButton의 글은 줄지 않으므로, 이름만 줄이고 별표와 ▾는 늘 온전히 보이게 바꿔 넣어요.
    contentItem: Row {
        spacing: button.spacing
        Row {
            anchors.verticalCenter: parent.verticalCenter
            Text {
                id: name
                width: Math.min(implicitWidth, Theme.missionTitleWidth)
                text: button.text
                font: button.font
                color: button.textColor
                elide: Text.ElideRight
            }
            Text {
                objectName: "missionSelectStar"
                text: MissionEditController.starred ? "*" : ""
                font: button.font
                color: button.textColor
            }
        }
        IconGlyph {
            name: "chevron-down"
            color: button.textColor
            width: button.icon.width
            height: button.icon.height
            anchors.verticalCenter: parent.verticalCenter
        }
    }
    onClicked: menu.visible ? menu.close() : menu.open()
    HintTip { text: button.text; visible: button.hovered && name.truncated && !menu.visible }
    component MenuRow: ActionButton {
        width: parent.width
        kind: "ghost"
        textColor: enabled ? Theme.ink : Theme.inkDisabled
        focusPolicy: Qt.NoFocus
    }
    Popup {
        id: menu
        objectName: "missionMenu"
        width: Theme.missionMenuWidth
        y: parent.height + Theme.inset
        padding: Theme.inset
        // 초점을 가져야 Esc로 닫혀요. 밖을 누르면 닫히기만 하고 그 누름이 지도나 다른 단추에 가지 않게 모달의 막는 판을 켜요.
        // dim: false면 그 판이 없어 지도의 TapHandler·DragHandler가 누름을 받아요. 판은 아무것도 그리지 않아 지도가 어두워지지 않아요.
        // 누를 때 닫으면 판이 그 자리에서 사라져, 앞서 지도를 누르거나 끈 뒤라면 이어지는 끌기를 지도의 DragHandler가 받아
        // 지도가 움직여요. 그래서 밖에서 누른 손을 뗄 때 닫아, 누름부터 뗌까지 판이 막아요.
        // 글 풍선이 떠 있는 단추를 누른 뒤에는 Qt가 판으로 가는 오른쪽 누름을 거르지 않아 지도의 mapTiltDrag가 기울기를 바꿔요.
        // 그래서 판이 마우스의 모든 버튼 누름을 직접 쥐어 지도에 넘기지 않고, 그 손을 떼면 메뉴를 닫아요.
        focus: true
        modal: true
        dim: true
        Overlay.modal: MouseArea { acceptedButtons: Qt.AllButtons; onReleased: menu.close() }
        closePolicy: Popup.CloseOnEscape | Popup.CloseOnReleaseOutside
        background: Rectangle { color: Theme.surface; border.color: Theme.lineStrong; radius: Theme.radiusSmall }
        onAboutToShow: MissionEditController.refreshSaved()
        onClosed: MissionEditController.takeKeys()
        Column {
            width: menu.availableWidth
            MenuRow {
                objectName: "missionMenuNew"
                text: qsTr("새 미션")
                icon.source: "qrc:/kgc/icons/plus.svg"
                onClicked: { menu.close(); MissionEditController.newMission() }
            }
            MenuRow {
                objectName: "missionMenuEdit"
                text: qsTr("편집")
                icon.source: "qrc:/kgc/icons/pencil.svg"
                onClicked: { menu.close(); MissionEditController.enter() }
            }
            Text {
                visible: MissionEditController.savedPlans.length > 0
                leftPadding: Theme.inset
                topPadding: Theme.inset
                text: qsTr("저장된 미션")
                font.family: Theme.fontFamily
                font.pixelSize: Theme.captionSize
                color: Theme.inkMuted
            }
            Repeater {
                model: MissionEditController.savedPlans
                MenuRow {
                    id: saved
                    required property var modelData
                    required property int index
                    objectName: "missionMenuSaved_" + index
                    text: modelData.name
                    contentItem: Text { text: saved.text; font: saved.font; color: saved.textColor; elide: Text.ElideMiddle; verticalAlignment: Text.AlignVCenter }
                    onClicked: { menu.close(); dialogs.openSaved(saved.modelData.url) }
                }
            }
            MenuRow {
                objectName: "missionMenuOpen"
                text: qsTr("파일 열기")
                onClicked: { menu.close(); dialogs.openFile() }
            }
            MenuRow {
                objectName: "missionMenuSave"
                text: qsTr("저장")
                enabled: !MissionEditController.empty
                onClicked: {
                    menu.close()
                    if (MissionEditController.hasFile) MissionEditController.save()
                    else dialogs.saveFile()
                }
            }
            MenuRow {
                objectName: "missionMenuSaveAs"
                text: qsTr("다른 이름으로 저장")
                enabled: !MissionEditController.empty
                onClicked: { menu.close(); dialogs.saveFile() }
            }
            MenuRow {
                objectName: "missionMenuRead"
                text: qsTr("기체에서 받기")
                icon.source: "qrc:/kgc/icons/download.svg"
                enabled: MissionController.canRead
                onClicked: { menu.close(); MissionController.read(MissionController.sysid, true) }
            }
            MenuRow {
                objectName: "missionMenuClear"
                text: qsTr("기체 미션 지우기")
                icon.source: "qrc:/kgc/icons/trash.svg"
                enabled: MissionController.canClear
                onClicked: { menu.close(); dialogs.askClear() }
            }
        }
    }
    MissionDialogs { id: dialogs }
}
