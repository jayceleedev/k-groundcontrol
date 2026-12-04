// [0.8.0 6.2] specs/features/0.8.0-addon.md
// [0.5.0 5.7] specs/features/0.5.0-map.md
// [0.0.3 T19] specs/features/0.0.3-windows.md
// [0.0.2 T8 T14 T18] specs/features/0.0.2-theme.md
// [0.0.2 T24] specs/features/0.0.2-theme.md
import QtQuick
import QtQuick.Controls
import QtQml.Models
import Kgc.Ui
import Kgc.Map
Item {
    id: center
    objectName: "centerArea"
    property alias mapStage: stage
    property real viewportLeft: 0
    property real viewportRight: 0
    property real viewportTop: 0
    property real viewportBottom: 0
    property var selectedPanel: {
        const panelId = shellController.activePanelId
        for (let i = 0; i < panels.count; ++i) {
            const entry = panels.objectAt(i)
            if (entry && entry.panelId === panelId) return entry
        }
        return null
    }
    // 둘째 쪽 항목(플러그인)도 같은 activePanelId로 열려요. 두 등록부의 id는 겹치지 않아요(둘째 쪽은 공급자 접두사).
    property var selectedRuntime: {
        const panelId = shellController.activePanelId
        for (let i = 0; i < runtimeEntries.count; ++i) {
            const entry = runtimeEntries.objectAt(i)
            if (entry && entry.panelId === panelId) return entry
        }
        return null
    }
    property string panelTitle: {
        // 동적 메뉴 제목도 언어 변경 시 다시 번역되도록 이 속성을 바인딩 의존성으로 읽어요.
        const language = translator.language
        return selectedRuntime ? selectedRuntime.title : selectedPanel ? qsTranslate("Menu", selectedPanel.titleKey) : ""
    }
    Instantiator {
        id: panels
        model: panelRegistry
        delegate: QtObject {
            required property var model
            property string panelId: model.id
            property string titleKey: model.titleKey
            property url component: model.component
        }
    }
    // 역할마다 속성으로 받아 두어 제목·부제·첫 문제가 dataChanged(언어 바꿈, 문제, 다시 읽기)를 따라가요.
    Instantiator {
        id: runtimeEntries
        model: runtimePanelRegistry
        delegate: QtObject {
            required property var model
            property string panelId: model.id
            property string title: model.title
            property url icon: model.icon
            property string subtitle: model.subtitle
            property string problemText: model.problemText
            property string detailPanel: model.detailPanel
            property string detailArg: model.detailArg
        }
    }
    // 열린 항목이 목록에서 빠지면(다시 읽기, 지우기) 패널을 닫아요.
    Connections {
        target: runtimePanelRegistry
        function onRemoved(id) { if (shellController.activePanelId === id) shellController.togglePanel(id) }
    }
    Item {
        id: stage
        objectName: "mapStage"
        anchors.fill: parent
        Rectangle {
            objectName: "backgroundLayer"
            anchors.fill: parent
            color: Theme.window
            Canvas {
                objectName: "mapPlaceholder"
                anchors.fill: parent
                visible: uiSettingValues.backgroundKind === "checker"
                property color patternA: Theme.mapPatternA
                property color patternB: Theme.mapPatternB
                property real cellSize: Theme.inset * 3
                onPatternAChanged: requestPaint()
                onPatternBChanged: requestPaint()
                onCellSizeChanged: requestPaint()
                onWidthChanged: requestPaint()
                onHeightChanged: requestPaint()
                onPaint: {
                    const ctx = getContext("2d")
                    for (let y = 0; y < height; y += cellSize) {
                        for (let x = 0; x < width; x += cellSize) {
                            ctx.fillStyle = ((x / cellSize + y / cellSize) % 2) ? patternA : patternB
                            ctx.fillRect(x, y, cellSize, cellSize)
                        }
                    }
                }
            }
            Image {
                id: backgroundImage
                anchors.fill: parent
                fillMode: Image.PreserveAspectCrop
                source: uiSettingValues.backgroundKind === "image" ? uiSettingValues.backgroundImageSource : ""
                visible: status === Image.Ready
                onStatusChanged: {
                    if (status === Image.Error)
                        uiSettingValues.reportBackgroundImageMissing(uiSettingValues.backgroundImage)
                }
            }
        }
        // 가운데 지도 부품이에요. 창 좌표·크기가 centerViewport와 같아 유리 테마에서도 바 밑에는 배경만 비쳐요.
        MapPane {
            objectName: "centerMap"
            showControls: true
            rememberView: true
            anchors.fill: parent
            anchors.leftMargin: center.viewportLeft
            anchors.rightMargin: center.viewportRight
            anchors.topMargin: center.viewportTop
            anchors.bottomMargin: center.viewportBottom
        }
    }
    Item {
        objectName: "centerViewport"
        anchors.fill: parent
        anchors.leftMargin: center.viewportLeft
        anchors.rightMargin: center.viewportRight
        anchors.topMargin: center.viewportTop
        anchors.bottomMargin: center.viewportBottom
        GlassSurface {
            id: overlay
            source: stage
            objectName: "panelOverlay"
            anchors.fill: parent
            anchors.margins: Theme.panelInset
            visible: center.selectedPanel !== null || center.selectedRuntime !== null
            // 패널 안에서 시작한 누르기·끌기·휠이 아래 지도로 내려가지 않게 받아요.
            MouseArea { objectName: "panelInputBlock"; anchors.fill: parent; acceptedButtons: Qt.AllButtons; onWheel: (wheel) => wheel.accepted = true }
            // 내용의 TapHandler가 먼저 받아 MouseArea까지 오지 않은 누름도 독점으로 잡아 지도 끌기가 가져가지 못하게 해요.
            TapHandler { objectName: "panelTapBlock"; gesturePolicy: TapHandler.DragWithinBounds }
            Item {
                id: header
                anchors.top: parent.top
                anchors.left: parent.left
                anchors.right: parent.right
                height: Theme.panelHeaderHeight
                Row {
                    id: titleRow
                    // 이름·부제는 × 앞까지만 차지하고, 넘치면 부제부터 끝을 …로 줄여요(부제가 다 줄어야 이름이 줄어요).
                    readonly property real room: width - (panelIcon.visible ? panelIcon.width + spacing : 0)
                    anchors.left: parent.left
                    anchors.leftMargin: Theme.panelInset
                    anchors.right: closeButton.left
                    anchors.rightMargin: Theme.inset
                    anchors.verticalCenter: parent.verticalCenter
                    spacing: Theme.inset
                    IconGlyph {
                        id: panelIcon
                        objectName: "panelIcon"
                        visible: center.selectedRuntime !== null
                        source: center.selectedRuntime ? center.selectedRuntime.icon : ""
                        color: Theme.addonInk
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    Text {
                        id: titleText
                        objectName: "panelTitle"
                        width: Math.min(implicitWidth, titleRow.room)
                        elide: Text.ElideRight
                        text: center.panelTitle
                        textFormat: Text.PlainText
                        color: Theme.ink
                        font.pixelSize: Theme.titleSize
                        font.bold: true
                        anchors.verticalCenter: parent.verticalCenter
                    }
                    Text {
                        objectName: "panelMeta"
                        visible: text !== ""
                        width: Math.max(0, titleRow.room - titleText.width - titleRow.spacing)
                        elide: Text.ElideRight
                        text: center.selectedRuntime ? center.selectedRuntime.subtitle : ""
                        textFormat: Text.PlainText
                        color: Theme.inkMuted
                        font.pixelSize: Theme.captionSize
                        anchors.verticalCenter: parent.verticalCenter
                    }
                }
                IconButton {
                    id: closeButton
                    objectName: "panelClose"
                    // 좌 메뉴 접기 단추와 같은 상자·크기·여백이라 두 틀 단추가 같은 모양으로 보여요.
                    anchors.right: parent.right
                    anchors.rightMargin: Theme.inset
                    anchors.verticalCenter: parent.verticalCenter
                    width: Theme.frameButtonSize
                    height: Theme.frameButtonSize
                    padding: 0
                    icon.width: Theme.frameIconSize
                    icon.height: Theme.frameIconSize
                    name: "x"
                    hint: qsTr("닫기")
                    onClicked: shellController.togglePanel(shellController.activePanelId)
                }
            }
            Text {
                objectName: "placeholderBody"
                anchors.centerIn: parent
                visible: overlay.visible && !center.selectedRuntime && loader.source.toString() === ""
                textFormat: Text.PlainText
                text: center.panelTitle + "\n" + qsTr("준비 중")
                horizontalAlignment: Text.AlignHCenter
                color: Theme.inkMuted
                font.pixelSize: Theme.fontSize
            }
            Loader {
                id: loader
                anchors.top: header.bottom
                anchors.bottom: parent.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.margins: Theme.inset
                source: center.selectedPanel ? center.selectedPanel.component : ""
                onLoaded: {
                    if ("glassSource" in item) item.glassSource = stage
                    item.onArg(shellController.panelArg)
                }
            }
            RuntimePanelHost {
                anchors.top: header.bottom
                anchors.bottom: parent.bottom
                anchors.left: parent.left
                anchors.right: parent.right
                anchors.margins: Theme.inset
                entry: center.selectedRuntime
            }
            Connections {
                target: shellController
                function onPanelArgRequested(id, arg) {
                    if (id === shellController.activePanelId && loader.item) loader.item.onArg(arg)
                }
            }
        }
    }
}
