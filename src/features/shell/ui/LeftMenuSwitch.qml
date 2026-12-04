// [0.8.0 6.1] specs/features/0.8.0-addon.md
/** 좌 메뉴 맨 위의 [메뉴 | 플러그인] 전환 칸이에요.
 * 입력: shellController.leftMenuPage·leftMenuCollapsed, runtimePanelRegistry.pageTitleKey·pageIcon, translator.language예요.
 * 출력: 펼친 메뉴에서는 한 줄 칸에 두 쪽, 접힌 메뉴에서는 아이콘 단추 둘을 위아래로 보여요. 누르면 그 쪽으로 바꿔요.
 * 실패: 둘째 쪽을 등록한 기능이 없으면(pageTitleKey 빔) 보이지 않아요.
 * 흐름:
 * 1. 쪽을 누름 — shellController.leftMenuPage에 "menu"나 "runtime"을 써요(설정 shell.leftMenuPage에 남아요).
 */
import QtQuick
import Kgc.Ui

Item {
    id: switcher
    objectName: "leftMenuSwitch"
    readonly property bool collapsed: shellController.leftMenuCollapsed
    readonly property string page: shellController.leftMenuPage
    readonly property string menuTitle: qsTranslate("Shell", "메뉴")
    // 동적 제목도 언어를 바꿀 때 다시 번역되게 언어를 바인딩 의존성으로 읽어요.
    readonly property string runtimeTitle: {
        const language = translator.language
        return qsTranslate("Menu", runtimePanelRegistry.pageTitleKey)
    }
    // 두 쪽 모두 글이 아이콘 옆에 들어갈 때만 아이콘을 보여요(한 쪽만 아이콘이 빠지지 않게).
    readonly property bool showIcons: {
        for (let i = 0; i < segments.count; ++i) {
            const segment = segments.itemAt(i)
            if (segment && !segment.fits) return false
        }
        return true
    }
    visible: runtimePanelRegistry.pageTitleKey !== ""
    implicitHeight: collapsed ? icons.implicitHeight : Theme.menuHeight
    Rectangle {
        id: track
        visible: !switcher.collapsed
        anchors.fill: parent
        radius: Theme.radiusMedium
        color: Theme.surfaceAlt
        Row {
            x: Theme.choiceGap
            y: Theme.choiceGap
            spacing: Theme.choiceGap
            Repeater {
                id: segments
                model: ["menu", "runtime"]
                // 펼친 메뉴의 한 쪽이에요. 고른 쪽만 바탕을 칠하고, 플러그인 쪽 글은 고르지 않아도 보라예요.
                delegate: ActionButton {
                    id: segment
                    required property string modelData
                    readonly property bool runtime: modelData === "runtime"
                    readonly property bool selected: switcher.page === modelData
                    // 고르면 굵어지므로 굵은 글의 폭으로 재요(쪽을 바꿀 때마다 아이콘이 들고 나지 않게).
                    readonly property bool fits: availableWidth >= icon.width + spacing + boldText.advanceWidth
                    objectName: "leftMenuPage_" + modelData
                    width: (track.width - Theme.choiceGap * 3) / 2
                    height: track.height - Theme.choiceGap * 2
                    padding: Theme.choiceGap
                    horizontalPadding: Theme.choiceGap
                    spacing: Theme.choiceGap
                    text: runtime ? switcher.runtimeTitle : switcher.menuTitle
                    icon.source: runtime ? runtimePanelRegistry.pageIcon : "qrc:/kgc/icons/list.svg"
                    icon.width: Theme.flatIconSize
                    icon.height: Theme.flatIconSize
                    font.bold: selected
                    textColor: selected ? (runtime ? Theme.accentInk : Theme.ink) : (runtime ? Theme.addonInk : Theme.inkMuted)
                    TextMetrics {
                        id: boldText
                        text: segment.text
                        font.family: segment.font.family
                        font.pixelSize: segment.font.pixelSize
                        font.bold: true
                    }
                    contentItem: Item {
                        implicitHeight: segment.icon.height
                        Row {
                            anchors.centerIn: parent
                            spacing: segment.spacing
                            // 좁은 메뉴(160 px)에서는 두 쪽 모두 아이콘을 빼고 글만 보여요(switcher.showIcons).
                            IconGlyph {
                                id: glyph
                                visible: switcher.showIcons
                                source: segment.icon.source
                                color: segment.textColor
                                width: segment.icon.width
                                height: segment.icon.height
                                anchors.verticalCenter: parent.verticalCenter
                            }
                            Text {
                                id: label
                                objectName: "leftMenuPageLabel"
                                width: Math.min(implicitWidth, segment.availableWidth - (glyph.visible ? glyph.width + segment.spacing : 0))
                                elide: Text.ElideRight
                                text: segment.text
                                font: segment.font
                                color: segment.textColor
                                anchors.verticalCenter: parent.verticalCenter
                            }
                        }
                    }
                    background: Rectangle {
                        radius: Theme.radiusSmall
                        color: !segment.selected ? "transparent" : segment.runtime ? Theme.addon : Theme.surface
                        border.width: segment.activeFocus ? Theme.lineWidth * 2 : segment.selected && !segment.runtime ? Theme.lineWidth : 0
                        border.color: segment.activeFocus ? Theme.focus : Theme.line
                    }
                    Accessible.name: text
                    HintTip { text: segment.text; visible: segment.hovered && label.truncated }
                    onClicked: shellController.leftMenuPage = modelData
                }
            }
        }
    }
    // 접힌 메뉴(④): 접기 단추와 같은 상자 둘을 같은 오른쪽 줄에 위아래로 놓아요. 펼친 칸처럼 고른 쪽만 칠해요:
    // 메뉴 단추는 고르면 흰 상자, 아니면 납작(바탕·테두리 없음), 플러그인 단추는 고르면 보라 채움, 아니면 연보라예요.
    Column {
        id: icons
        visible: switcher.collapsed
        anchors.right: parent.right
        spacing: Theme.menuGap
        IconButton {
            readonly property bool selected: switcher.page === "menu"
            objectName: "leftMenuPage_menu"
            flat: !selected
            width: Theme.frameButtonSize
            height: Theme.frameButtonSize
            padding: 0
            icon.width: Theme.frameIconSize
            icon.height: Theme.frameIconSize
            icon.color: selected ? Theme.ink : Theme.inkMuted
            name: "list"
            hint: switcher.menuTitle
            onClicked: shellController.leftMenuPage = "menu"
        }
        IconButton {
            id: runtimeIcon
            readonly property bool selected: switcher.page === "runtime"
            objectName: "leftMenuPage_runtime"
            width: Theme.frameButtonSize
            height: Theme.frameButtonSize
            padding: 0
            icon.width: Theme.frameIconSize
            icon.height: Theme.frameIconSize
            icon.source: runtimePanelRegistry.pageIcon
            icon.color: selected ? Theme.accentInk : Theme.addonInk
            outlineColor: activeFocus ? Theme.focus : selected ? Theme.addon : Theme.addonLine
            hint: switcher.runtimeTitle
            Binding { target: runtimeIcon.background; property: "color"; value: runtimeIcon.selected ? Theme.addon : Theme.addonSoft }
            onClicked: shellController.leftMenuPage = "runtime"
        }
    }
}
