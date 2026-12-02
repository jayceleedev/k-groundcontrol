// [0.7.0 6.12 6.14 6.15] specs/features/0.7.0-mission-code.md
// [0.7.0 6.1-30 6.1-33 6.1-34 6.1-35 6.5-21 6.5-22 6.5-23 6.5-24 T19 T20] specs/features/0.7.0-mission.md
/** 미션 탭 줄 목록의 한 줄이에요(초안 줄, 맨 위 가짜 줄 "이륙 없음", 맨 아래 가짜 줄 "끝나면").
 * 입력: MissionRowModel의 한 행 model(rowId·number·kind·title·value·warning·current·movableUp·movableDown·removable)과
 *       MissionEditController의 selectedId·editing·endChoices·endIndex예요.
 * 출력: 번호 원, 이름, 경고 아이콘, 값, 자물쇠를 한 줄에 보여요. 끝 줄과 아래 가짜 줄은 둘째 줄에 끝 고르기가 있어요.
 *       고른 줄은 옅은 바탕이고, 편집 중이면 그 줄에 위·아래·삭제 단추가 보여요. 좁으면 값이 먼저 줄어요.
 * 실패: 편집이 꺼져 있으면 줄 단추와 이륙 추가가 숨고 끝 고르기는 흐려요. 줄 고르기는 늘 돼요.
 * 흐름:
 * 1. 줄을 누름 — takeKeys(열린 입력란은 자기 줄에 확정돼요) → MissionEditController.select(rowId)로 골라요.
 * 2. missionRowUp·missionRowDown·missionRowDelete — takeKeys → move(rowId, ∓1)·remove(rowId)로 옮기거나 지워요.
 * 3. missionEndChoice는 chooseEnd(자리)로 끝을 고르고, missionAddTakeoff는 takeKeys → addTakeoff로 이륙을 넣어요.
 */
import QtQuick
import QtQuick.Layouts
import Kgc.Ui
import Kgc.Mission

Rectangle {
    id: entry
    required property var model
    readonly property bool chosen: model.rowId === MissionEditController.selectedId
    readonly property bool tools: chosen && MissionEditController.editing
    readonly property bool end: model.kind === 2 || model.rowId === -2
    objectName: "missionRow_" + model.rowId
    height: Theme.missionRowHeight + (end ? Theme.frameButtonSize + Theme.inset / 2 : 0)
    color: chosen ? Theme.infoSoft : "transparent"
    // 프로토타입처럼 줄마다 아래에 가는 구분선을 그어요.
    Rectangle { anchors.bottom: parent.bottom; width: parent.width; height: Theme.lineWidth; color: Theme.line }
    MouseArea {
        anchors.fill: parent
        onPressed: MissionEditController.takeKeys()
        onClicked: MissionEditController.select(entry.model.rowId)
    }
    Column {
        anchors.left: parent.left
        anchors.right: parent.right
        anchors.leftMargin: Theme.inset / 2
        anchors.rightMargin: Theme.inset / 2
        RowLayout {
            id: row
            width: parent.width
            height: Theme.missionRowHeight
            spacing: Theme.inset
            Rectangle {
                Layout.preferredWidth: Theme.missionMarkSize
                Layout.preferredHeight: Theme.missionMarkSize
                radius: width / 2
                color: entry.model.number === 0 ? "transparent" : entry.model.current ? Theme.missionCurrent : Theme.missionMark
                Text {
                    anchors.centerIn: parent
                    visible: entry.model.number !== 0
                    text: String(entry.model.number)
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.captionSize
                    font.bold: true
                    color: Theme.missionMarkInk
                }
            }
            // 이름은 제 폭을 지키고, 값이 없는 끝 줄과 패턴 줄의 이름만 …로 줄어요.
            Text {
                objectName: "missionRowName"
                Layout.fillWidth: true
                Layout.minimumWidth: entry.end || entry.model.kind === 4 ? 0 : Math.ceil(implicitWidth)
                text: { const language = translator.language; return entry.model.title }
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize
                color: Theme.ink
                elide: Text.ElideRight
            }
            IconGlyph {
                visible: entry.model.warning !== ""
                name: "alert-triangle"
                color: Theme.warn
                Layout.preferredWidth: Theme.flatIconSize
                Layout.preferredHeight: Theme.flatIconSize
                HoverHandler { id: warningHover }
                HintTip {
                    text: { const language = translator.language; return entry.model.warning }
                    visible: warningHover.hovered
                }
            }
            Text {
                objectName: "missionRowValue"
                visible: text !== ""
                Layout.fillWidth: true
                Layout.minimumWidth: 0
                Layout.preferredWidth: Math.ceil(implicitWidth)
                Layout.maximumWidth: Math.min(Math.ceil(implicitWidth), row.width / 2)
                text: entry.model.value
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize
                color: Theme.inkMuted
                elide: Text.ElideRight
            }
            IconGlyph {
                visible: (entry.model.kind === 3 || entry.model.kind === 4) && !entry.tools
                name: "lock"
                color: Theme.inkMuted
                Layout.preferredWidth: Theme.flatIconSize
                Layout.preferredHeight: Theme.flatIconSize
            }
            ActionButton {
                objectName: entry.model.rowId === -1 ? "missionAddTakeoff" : ""
                visible: entry.model.rowId === -1 && MissionEditController.editing
                kind: "secondary"
                text: qsTr("이륙 추가")
                Layout.preferredHeight: Theme.frameButtonSize
                focusPolicy: Qt.NoFocus
                onClicked: { MissionEditController.takeKeys(); MissionEditController.addTakeoff() }
            }
            // 줄마다 있는 단추·목록은 그 줄에서 쓸 때만 이름을 가져, 이름으로 찾으면 쓰는 것 하나만 나와요.
            Row {
                visible: entry.tools
                spacing: Theme.choiceGap
                IconButton {
                    objectName: entry.chosen ? "missionRowUp" : ""
                    visible: entry.model.rowId > 0 && entry.model.kind !== 0 && entry.model.kind !== 2
                    flat: true
                    name: "chevron-up"
                    hint: qsTr("위로")
                    enabled: entry.model.movableUp
                    focusPolicy: Qt.NoFocus
                    onClicked: { MissionEditController.takeKeys(); MissionEditController.move(entry.model.rowId, -1) }
                }
                IconButton {
                    objectName: entry.chosen ? "missionRowDown" : ""
                    visible: entry.model.rowId > 0 && entry.model.kind !== 0 && entry.model.kind !== 2
                    flat: true
                    name: "chevron-down"
                    hint: qsTr("아래로")
                    enabled: entry.model.movableDown
                    focusPolicy: Qt.NoFocus
                    onClicked: { MissionEditController.takeKeys(); MissionEditController.move(entry.model.rowId, 1) }
                }
                IconButton {
                    objectName: entry.chosen ? "missionRowDelete" : ""
                    visible: entry.model.removable
                    flat: true
                    name: "trash"
                    hint: qsTr("삭제")
                    focusPolicy: Qt.NoFocus
                    onClicked: { MissionEditController.takeKeys(); MissionEditController.remove(entry.model.rowId) }
                }
            }
        }
        // 끝 고르기는 이름이 시작하는 자리에서 줄의 오른쪽 안쪽 여백까지예요(영어 글도 잘리지 않게).
        MissionCombo {
            objectName: entry.end ? "missionEndChoice" : ""
            visible: entry.end
            x: Theme.missionMarkSize + Theme.inset
            width: parent.width - x
            height: Theme.frameButtonSize
            topPadding: 0
            bottomPadding: 0
            textRole: "title"
            model: { const language = translator.language; return entry.end ? MissionEditController.endChoices : [] }
            choice: MissionEditController.endIndex
            enabled: MissionEditController.editing
            onChosen: (index) => MissionEditController.chooseEnd(index)
        }
    }
}
