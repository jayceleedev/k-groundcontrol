// [0.8.0 6.4] specs/features/0.8.0-addon.md
/** 앱 설정 → 플러그인의 플러그인 한 줄과 그 자세히예요(addon.html ⑤).
 * 입력: AddonListModel 한 줄(model)과 AddonController.expandedId예요.
 * 출력: ▲▼, 아이콘, 이름, 버전, 출처 글, 상태 칩, 켜기/끄기(쓸 수 있는 줄만), 자세히/접기예요. 펼치면 아래에 AddonDetails예요.
 * 실패: 할 수 없는 단추는 흐려요(맨 위의 ▲, 맨 아래의 ▼).
 * 흐름:
 * 1. ▲ / ▼ — AddonController.moveUp / moveDown(왼쪽 플러그인 쪽 차례도 같이 바뀌어요).
 * 2. 켜기/끄기 — AddonController.setOn(id, checked)(바로 불러오거나 멈춰요).
 * 3. 자세히/접기 — AddonController.expandedId를 이 줄 id나 빈 값으로 써요.
 */
import QtQuick
import QtQuick.Layouts
import Kgc.Ui
import Kgc.Addon

Rectangle {
    id: row
    required property var model
    required property int index
    property real actionsWidth: 0                                    // 목록에서 가장 넓은 단추 묶음의 폭(AddonSettingsSection이 줌)
    readonly property real actionsImplicitWidth: actions.implicitWidth
    readonly property string pluginId: model.id
    readonly property bool expanded: AddonController.expandedId === pluginId
    objectName: "addonRow_" + pluginId
    // 줄의 높이(접힘·펼침)를 다음 화면을 기다리지 않고 지금 맞춰요(AddonSettingsSection.revealExpanded가 재기 전에 불러요).
    // 펼친 줄은 자세히 안쪽부터 배치해요: 그러지 않으면 줄의 높이에 막 펼친 자세히의 앞 높이가 들어가요.
    function forceLayout() {
        if (row.expanded) details.forceLayout()
        column.forceLayout()
    }
    implicitHeight: column.implicitHeight
    radius: Theme.radiusMedium
    color: Theme.surface
    // 플러그인 글(이름·출처)의 풍선이에요: 글자 그대로 보여요(§8 머리).
    component PlainHint: HintTip {
        id: plainHint
        contentItem: Text { text: plainHint.text; textFormat: Text.PlainText; font: plainHint.font; color: Theme.inkInverse }
    }
    Column {
        id: column
        width: parent.width
        RowLayout {
            width: parent.width
            height: Theme.addonRowHeight
            spacing: Theme.inset
            Column {
                Layout.leftMargin: Theme.inset
                IconButton {
                    objectName: "addonUp_" + row.pluginId
                    flat: true
                    height: Theme.controlHeight / 2
                    name: "chevron-up"
                    hint: qsTranslate("Addon", "위로")
                    enabled: row.model.canMoveUp
                    onClicked: AddonController.moveUp(row.pluginId)
                }
                IconButton {
                    objectName: "addonDown_" + row.pluginId
                    flat: true
                    height: Theme.controlHeight / 2
                    name: "chevron-down"
                    hint: qsTranslate("Addon", "아래로")
                    enabled: row.model.canMoveDown
                    onClicked: AddonController.moveDown(row.pluginId)
                }
            }
            Rectangle {
                objectName: "addonIcon_" + row.pluginId
                Layout.preferredWidth: Theme.frameButtonSize
                Layout.preferredHeight: Theme.frameButtonSize
                radius: Theme.radiusSmall
                color: row.model.dim ? Theme.surface : Theme.addonSoft
                border.color: row.model.dim ? Theme.line : Theme.addonLine
                border.width: Theme.lineWidth
                IconGlyph {
                    anchors.centerIn: parent
                    width: Theme.flatIconSize
                    height: Theme.flatIconSize
                    source: row.model.icon
                    color: row.model.dim ? Theme.inkDisabled : Theme.addonInk
                }
            }
            Text {
                id: nameText
                objectName: "addonName_" + row.pluginId
                Layout.preferredWidth: Theme.addonNameWidth
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: row.model.name
                color: row.model.dim ? Theme.inkDisabled : Theme.ink
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize
                font.bold: true
                HoverHandler { id: nameHover }
                PlainHint { text: nameText.text; visible: nameHover.hovered && nameText.truncated }
            }
            Text {
                objectName: "addonVersion_" + row.pluginId
                Layout.preferredWidth: Theme.addonVersionWidth
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: row.model.version
                color: Theme.inkMuted
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize
            }
            Text {
                id: sourceLabel
                objectName: "addonSource_" + row.pluginId
                Layout.fillWidth: true
                elide: Text.ElideRight
                textFormat: Text.PlainText
                text: row.model.sourceText
                color: Theme.inkMuted
                font.family: Theme.fontFamily
                font.pixelSize: Theme.captionSize
                HoverHandler { id: sourceHover }
                PlainHint { text: sourceLabel.text; visible: sourceHover.hovered && sourceLabel.truncated }
            }
            Chip {
                objectName: "addonChip_" + row.pluginId
                text: row.model.chipText
                level: row.model.chipLevel
            }
            // 단추 묶음: 모든 줄이 같은 폭(목록에서 가장 넓은 줄의 것)이고 오른쪽부터 놓여, 칩이 줄마다 같은 오른쪽 끝에 서요(목업 ⑤).
            Item {
                Layout.preferredWidth: Math.max(row.actionsWidth, actions.implicitWidth)
                Layout.preferredHeight: actions.implicitHeight
                Layout.rightMargin: Theme.inset
                Row {
                    id: actions
                    anchors.right: parent.right
                    anchors.verticalCenter: parent.verticalCenter
                    layoutDirection: Qt.RightToLeft
                    spacing: Theme.inset
                    ActionButton {
                        objectName: "addonDetailsButton_" + row.pluginId
                        anchors.verticalCenter: parent.verticalCenter
                        kind: "secondary"
                        text: row.expanded ? qsTranslate("Addon", "접기") : qsTranslate("Addon", "자세히")
                        onClicked: AddonController.expandedId = row.expanded ? "" : row.pluginId
                    }
                    Item {
                        // 흐린 스위치·단추는 마우스 올림을 받지 못해 풍선은 감싼 항목의 HoverHandler로 보여요.
                        // 스위치는 못 씀·호환 안 됨 줄에는 없어요(자리도 차지하지 않음).
                        anchors.verticalCenter: parent.verticalCenter
                        visible: row.model.showSwitch
                        implicitWidth: onSwitch.implicitWidth
                        implicitHeight: onSwitch.implicitHeight
                        Toggle {
                            id: onSwitch
                            objectName: "addonSwitch_" + row.pluginId
                            anchors.fill: parent
                            checked: row.model.on
                            enabled: row.model.canSwitch
                            onToggled: AddonController.setOn(row.pluginId, checked)
                        }
                        HoverHandler { id: switchHover }
                        HintTip {
                            text: row.model.on ? qsTranslate("Addon", "끄기") : qsTranslate("Addon", "켜기")
                            visible: switchHover.hovered
                        }
                    }
                }
            }
        }
        AddonDetails {
            id: details
            visible: row.expanded
            width: parent.width
            pluginId: row.pluginId
            canCopy: row.model.canCopyProblems
        }
    }
    // 줄의 테두리는 마지막 자식으로 맨 위에 그려요: Rectangle의 테두리는 자식 아래에 그려져, 펼친 자세히의 바탕이 덮어요.
    Rectangle {
        anchors.fill: parent
        radius: Theme.radiusMedium
        color: "transparent"
        border.color: Theme.line
        border.width: Theme.lineWidth
    }
}
