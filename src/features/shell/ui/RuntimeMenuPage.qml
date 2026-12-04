// [0.8.0 6.1] specs/features/0.8.0-addon.md
/** 좌 메뉴 둘째 쪽(플러그인)의 머리줄과 항목 목록이에요.
 * 입력: runtimePanelRegistry(항목 모델과 headerComponent·emptyComponent), shellController.activePanelId·leftMenuCollapsed예요.
 * 출력: 펼친 메뉴에서는 머리줄, 항목(메뉴 단추 모양, 보라 색 묶음), 항목이 없으면 빈 쪽을 보여요.
 *       접힌 메뉴에서는 머리줄 대신 구분선을 긋고 항목은 아이콘만, 상태는 점으로 보여요.
 * 실패: 흐린 항목(statusKind "dim")은 누를 수 없어요.
 * 흐름:
 * 1. 항목을 누름 — hasItem이면 shellController.togglePanel(id)로 가운데 패널을 열고 닫아요.
 * 2. hasItem이 거짓이면 navigator.open(detailPanel, detailArg)로 자세히를 열어요.
 */
import QtQuick
import Kgc.Ui

Column {
    id: page
    objectName: "runtimeMenuPage"
    readonly property bool collapsed: shellController.leftMenuCollapsed
    spacing: Theme.menuGap
    Loader {
        objectName: "runtimeMenuHeader"
        width: page.width
        active: !page.collapsed
        visible: active
        source: runtimePanelRegistry.headerComponent
    }
    Item {
        objectName: "runtimeMenuSeparator"
        visible: page.collapsed
        width: page.width
        height: Theme.menuSeparatorSpace
        Rectangle { anchors.verticalCenter: parent.verticalCenter; width: parent.width; height: Theme.lineWidth; color: Theme.line }
    }
    Repeater {
        id: entries
        model: runtimePanelRegistry
        delegate: Item {
            id: entry
            required property var model
            readonly property string panelId: model.id
            readonly property bool open: shellController.activePanelId === panelId
            readonly property bool dim: model.statusKind === "dim"
            readonly property bool error: model.statusKind === "error"
            readonly property color ink: dim ? Theme.inkDisabled : open ? Theme.accentInk : Theme.addonInk
            width: page.width
            height: Theme.menuHeight
            ActionButton {
                id: button
                objectName: "runtimeItem_" + entry.panelId
                anchors.fill: parent
                enabled: entry.model.enabled
                text: entry.model.title
                icon.source: entry.model.icon
                icon.color: entry.ink
                textColor: entry.ink
                outlineColor: activeFocus ? Theme.focus : entry.dim ? Theme.line : entry.open || hovered ? Theme.addon : Theme.addonLine
                contentItem: Item {
                    IconGlyph {
                        id: glyph
                        source: button.icon.source
                        color: button.icon.color
                        width: button.icon.width
                        height: button.icon.height
                        anchors.verticalCenter: parent.verticalCenter
                        anchors.horizontalCenter: page.collapsed ? parent.horizontalCenter : undefined
                    }
                    Text {
                        id: title
                        visible: !page.collapsed
                        anchors.left: glyph.right
                        anchors.leftMargin: button.spacing
                        anchors.right: status.left
                        anchors.rightMargin: status.visible ? button.spacing : 0
                        anchors.verticalCenter: parent.verticalCenter
                        elide: Text.ElideRight
                        textFormat: Text.PlainText
                        text: button.text
                        font: button.font
                        color: button.textColor
                    }
                    Rectangle {
                        id: status
                        objectName: "runtimeItemStatus_" + entry.panelId
                        visible: !page.collapsed && entry.model.statusText !== ""
                        anchors.right: parent.right
                        anchors.verticalCenter: parent.verticalCenter
                        // 긴 이유도 아이콘 뒤 폭의 절반까지만 차지하고 …로 줄여요(제목이 늘 나머지 절반을 써요).
                        width: visible ? Math.min(statusLabel.implicitWidth + (entry.error ? Theme.inset * 2 : 0),
                                                  (parent.width - glyph.width - button.spacing) / 2) : 0
                        height: statusLabel.implicitHeight + Theme.valueLabelGap * 2
                        radius: height / 2
                        color: entry.error ? Theme.danger : "transparent"
                        Text {
                            id: statusLabel
                            anchors.centerIn: parent
                            width: parent.width - (entry.error ? Theme.inset * 2 : 0)
                            horizontalAlignment: Text.AlignHCenter
                            elide: Text.ElideRight
                            textFormat: Text.PlainText
                            text: entry.model.statusText
                            color: entry.error ? Theme.dangerInk : Theme.inkMuted
                            font.family: Theme.fontFamily
                            font.pixelSize: Theme.captionSize
                        }
                    }
                }
                background: Rectangle {
                    radius: button.radius
                    color: entry.dim ? Theme.surface : entry.open ? Theme.addon : Theme.addonSoft
                    border.width: button.outlineWidth
                    border.color: button.outlineColor
                }
                Accessible.name: entry.model.title
                onClicked: {
                    if (entry.model.hasItem) shellController.togglePanel(entry.panelId)
                    else navigator.open(entry.model.detailPanel, entry.model.detailArg)
                }
            }
            // 접힌 메뉴에서 상태는 아이콘 오른쪽 위의 점이에요: 오류·멈춤은 빨강, 흐린 항목(이유·꺼짐·작업 중)은 회색.
            Rectangle {
                visible: page.collapsed && (entry.error || entry.dim)
                width: Theme.inset
                height: Theme.inset
                radius: height / 2
                color: entry.error ? Theme.danger : Theme.inkMuted
                anchors.right: parent.right
                anchors.top: parent.top
                anchors.margins: Theme.choiceGap
            }
            // 흐린 단추는 마우스 올림을 받지 못해 풍선은 감싼 항목의 HoverHandler로 보여요.
            HoverHandler { id: hover }
            HintTip {
                id: entryHint
                text: entry.model.statusText !== "" ? entry.model.title + "\n" + entry.model.statusText : entry.model.title
                visible: hover.hovered && (page.collapsed || title.truncated || statusLabel.truncated)
                // 플러그인 이름은 글자 그대로 보여요(§8 머리: 서식 글로 읽지 않아요).
                contentItem: Text { text: entryHint.text; textFormat: Text.PlainText; font: entryHint.font; color: Theme.inkInverse }
            }
        }
    }
    Loader {
        objectName: "runtimeMenuEmpty"
        width: page.width
        active: !page.collapsed && entries.count === 0
        visible: active
        source: runtimePanelRegistry.emptyComponent
    }
}
