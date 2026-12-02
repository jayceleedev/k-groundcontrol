// [0.7.0 6.9 6.14] specs/features/0.7.0-mission-code.md
// [0.7.0 6.1 6.5-5 6.5-9 T16 T17 T23] specs/features/0.7.0-mission.md
/** 초안과 기체 미션을 지도 부품 하나에 그리고, 편집 중에는 그 부품의 누르기·끌기·키를 받는 지도 레이어예요(id mission, order 27).
 * 입력: 얹힌 지도 부품 mapPane(map·tapOwner·ownerTapped·selecting·showControls·follow)과 MissionEditController(editing·
 *       selectedId·doubleTapPx와 편집 함수, keysWanted·viewWanted·dragChanged)예요. 그림의 값은 MissionOverlay가 셈해요.
 * 출력: 선(missionLine·missionFlownLine·missionVehicleLine·missionHomeLine·missionPoles·missionArrows), 기체 목록의 점
 *       missionDot_<번호>, + 손잡이 missionHandle_<id>, 줄 표식 missionMark_<id>와 편집기의 H missionHome이에요.
 *       편집 중에는 지도 누르기의 주인이 "mission"이라 빈 곳 누르기가 점을 넣고, 표식 누르기는 고르기, 끌기는 옮기기예요.
 * 실패: 편집이 꺼져 있거나 영역 고르기 중이면 표식 위의 누름도 지도로 가요. 편집기가 거부한 고침은 아무것도 바꾸지 않아요.
 *       이 부품이 없어지면 끌던 것은 원래 자리로 돌아가요.
 * 흐름:
 * 1. mapPane.ownerTapped — 빈 곳을 누르면(10 px 안의 빠른 둘째 누름은 버려요) MissionEditController.addAt으로 점을 넣어요.
 * 2. missionTap — 표식이면 select로 고르고, 손잡이면 insertBefore(손잡이 화면 점의 땅 점)로 점을 넣어요.
 * 3. missionDrag — 표식·H는 beginDrag, 손잡이는 beginInsertDrag로 시작하고, 움직일 때마다 dragTo, 놓으면 endDrag(true)를 불러요.
 * 4. missionKeys — Delete·Backspace는 remove, Ctrl+Z·Ctrl+Shift+Z·Ctrl+Y는 undo·redo, Esc는 끌기 취소나 leave를 불러요.
 */
import QtQuick
import QtQuick.Shapes
import QtLocation
import Kgc.Ui
import Kgc.Mission

MapItemGroup {
    // 뿌리 id를 layer로 두면 Item의 layer 속성을 가려요(id-shadows-member).
    id: missionLayer
    property var mapPane
    readonly property bool editing: MissionEditController.editing
    property double lastTapMs: 0
    property point lastTapAt
    // 3D에서는 표식이 기둥 꼭대기에 있으므로, 표식이 그 화면 점에 그려질 땅 점을 지도 좌표로 바꿔요.
    function coordinateAt(mark, id, beforeId) { return mapPane.map.toCoordinate(overlay.groundPoint(mark, id, beforeId), false) }
    function focusKeys() { keys.forceActiveFocus() }
    Binding { target: missionLayer.mapPane; property: "tapOwner"; value: "mission"; when: missionLayer.editing }
    Component.onDestruction: if (drag.itemId !== 0) MissionEditController.endDrag(false)
    component Route: ShapePath {
        strokeColor: Theme.missionLine; strokeWidth: Theme.missionLineWidth; fillColor: "transparent"
        capStyle: ShapePath.FlatCap; joinStyle: ShapePath.RoundJoin
    }
    Shape { objectName: "missionFlownLine"; opacity: Theme.missionFlownOpacity; Route { PathMultiline { paths: overlay.flown } } }
    Shape {
        Route { objectName: "missionVehicleLine"; PathMultiline { paths: overlay.vehicleLine } }
        Route {
            objectName: "missionLine"
            strokeStyle: overlay.dashed ? ShapePath.DashLine : ShapePath.SolidLine
            dashPattern: [2.4, 1.6]
            PathMultiline { paths: overlay.line }
        }
        Route { objectName: "missionHomeLine"; strokeWidth: Theme.mapPoleWidth; strokeStyle: ShapePath.DashLine; dashPattern: [1, 2.5]; PathMultiline { paths: overlay.toHome } }
        Route { objectName: "missionPoles"; strokeWidth: Theme.mapPoleWidth; PathMultiline { paths: overlay.poles } }
        ShapePath { objectName: "missionArrows"; strokeColor: "transparent"; strokeWidth: -1; fillColor: Theme.missionLine; PathMultiline { paths: overlay.arrows } }
    }
    // 기체 목록의 점이에요(초안이 기체와 다를 때만 모델에 있어요). 번호·고도 글·기둥이 없어요.
    Repeater {
        model: overlay.dots
        delegate: Rectangle {
            required property var model
            objectName: "missionDot_" + model.number
            visible: model.shown
            x: model.atX - width / 2
            y: model.atY - height / 2
            width: Theme.missionDotSize
            height: Theme.missionDotSize
            radius: width / 2
            color: model.markState === 2 ? Theme.missionCurrent : Theme.missionLine
        }
    }
    // + 손잡이는 편집 중에만 모델에 있고, 줄 표식(z: index)보다 아래에 그려져요.
    Repeater {
        model: overlay.handles
        delegate: Rectangle {
            required property var model
            objectName: "missionHandle_" + model.markId
            visible: model.shown
            x: model.atX - width / 2
            y: model.atY - height / 2
            width: Theme.missionHandleSize
            height: Theme.missionHandleSize
            radius: width / 2
            color: Theme.missionMarkInk
            border.color: Theme.missionMark
            border.width: Theme.lineWidth
            Rectangle { anchors.centerIn: parent; width: Theme.missionHandleSize / 2; height: Theme.lineWidth * 2; color: Theme.missionMark }
            Rectangle { anchors.centerIn: parent; width: Theme.lineWidth * 2; height: Theme.missionHandleSize / 2; color: Theme.missionMark }
        }
    }
    // 줄 표식과 편집기의 H(번호 0, 모델의 첫째라 z 0)예요. 크기 0의 항목을 그린 자리(3D면 기둥 꼭대기)에 두고 가운데에 그려요.
    Repeater {
        model: overlay.marks
        delegate: Item {
            id: mark
            required property var model
            required property int index
            readonly property bool home: model.number === 0
            readonly property int markState: model.markState
            readonly property real size: home ? Theme.mapHomeSize : Theme.missionMarkSize
            objectName: home ? "missionHome" : "missionMark_" + model.markId
            x: model.atX
            y: model.atY
            z: index
            visible: model.shown
            // 지나간 표식은 옅게, 이륙 표식은 지도의 홈 표식과 겹쳐 늘 또렷하게 둬요.
            opacity: markState === 3 && model.kind !== 0 ? Theme.missionFlownOpacity : 1
            Rectangle {
                visible: mark.model.lifted
                x: mark.model.groundX - mark.model.atX - width / 2
                y: mark.model.groundY - mark.model.atY - height / 2
                width: Theme.missionMarkSize / 2
                height: Theme.missionMarkSize / 2
                radius: width / 2
                color: Theme.mapShadow
            }
            Rectangle {
                id: circle
                x: -width / 2
                y: -height / 2
                width: mark.size
                height: mark.size
                radius: width / 2
                border.width: Theme.lineWidth * 2
                color: mark.home ? Theme.mapHome : mark.markState === 1 ? Theme.missionSelected
                    : mark.markState === 2 ? Theme.missionCurrent : Theme.missionMark
                border.color: mark.home ? Theme.mapVehicleOutline : mark.markState === 1 ? Theme.missionMark
                    : mark.markState === 2 ? Theme.missionMarkInk : mark.model.atHome ? Theme.mapHome : Theme.missionMarkInk
                Text {
                    objectName: mark.home ? "" : "missionMarkNumber"
                    anchors.centerIn: parent
                    text: mark.home ? qsTr("H") : String(mark.model.number)
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.captionSize
                    font.bold: true
                    color: mark.home ? Theme.mapHomeInk : mark.markState === 1 ? Theme.missionMark : Theme.missionMarkInk
                }
            }
            // 이륙 줄의 고도 글은 왼쪽이라 같은 점의 기체 고도 글(오른쪽)과 겹치지 않아요.
            Text {
                objectName: "missionMarkAltitude"
                visible: text !== ""
                text: mark.model.label
                x: mark.model.kind === 0 ? -circle.width / 2 - Theme.mapLabelGap - width : circle.width / 2 + Theme.mapLabelGap
                y: -height / 2
                font.family: Theme.fontFamily
                font.pixelSize: Theme.captionSize
                color: Theme.osdInk
                style: Text.Outline
                styleColor: Theme.osdShadow
            }
        }
    }
    FocusScope {
        id: keys
        objectName: "missionKeys"
        enabled: missionLayer.editing
        Keys.onPressed: (event) => {
            const control = (event.modifiers & Qt.ControlModifier) !== 0
            if (event.key === Qt.Key_Delete || event.key === Qt.Key_Backspace) MissionEditController.remove(MissionEditController.selectedId)
            else if (control && event.key === Qt.Key_Z) { if (event.modifiers & Qt.ShiftModifier) MissionEditController.redo(); else MissionEditController.undo() }
            else if (control && event.key === Qt.Key_Y) MissionEditController.redo()
            else if (event.key === Qt.Key_Escape) { if (MissionEditController.dragId() !== 0) MissionEditController.endDrag(false); else MissionEditController.leave() }
            else return
            event.accepted = true
        }
    }
    MissionOverlay {
        id: overlay
        objectName: "missionOverlay"
        anchors.fill: parent
        enabled: missionLayer.editing && !missionLayer.mapPane.selecting
        center: missionLayer.mapPane.map.center
        zoom: missionLayer.mapPane.map.zoomLevel
        tilt: missionLayer.mapPane.map.tilt
        fieldOfView: missionLayer.mapPane.map.fieldOfView
        markRadius: Theme.missionMarkReach
        handleRadius: Theme.missionHandleReach
        handleMinLength: Theme.missionHandleMinLength
        poleMinLength: Theme.missionMarkSize / 2 + Theme.mapPoleMinLength
        arrowSize: Theme.missionArrowSize
        HoverHandler {                                                               // 끌 수 있는지 보이게 옮길 수 있는 표식과 손잡이는 편 손, 그 밖의 표식은 가리키는 손으로 둬요.
            id: hover
            cursorShape: overlay.markAt(hover.point.position, true) !== 0 || overlay.handleAt(hover.point.position) !== 0 ? Qt.OpenHandCursor : Qt.PointingHandCursor
        }
        TapHandler {
            objectName: "missionTap"
            acceptedButtons: Qt.LeftButton
            gesturePolicy: TapHandler.ReleaseWithinBounds
            onPressedChanged: if (pressed) missionLayer.focusKeys()
            onTapped: (eventPoint) => {
                const id = overlay.markAt(eventPoint.position, false)
                if (id !== 0) { MissionEditController.select(id); return }
                if (overlay.markAt(eventPoint.position, true) !== 0) return          // H만 있는 자리예요. H는 고를 수 없고 끌기로만 옮겨서 누름은 무시해요.
                const beforeId = overlay.handleAt(eventPoint.position)
                if (beforeId !== 0) MissionEditController.insertBefore(beforeId, missionLayer.coordinateAt(overlay.handlePosition(beforeId), 0, beforeId))
            }
        }
        DragHandler {
            id: drag
            objectName: "missionDrag"
            property int itemId: 0                                                   // 끄는 줄 id나 kHomeRow예요. 0이면 이 몸짓은 아무것도 하지 않아요(끌 수 없는 곳에서 시작했거나 Esc·편집기가 끌기를 끝냈어요).
            property point grab
            target: null
            acceptedButtons: Qt.LeftButton
            cursorShape: itemId !== 0 ? Qt.ClosedHandCursor : Qt.ArrowCursor
            function begin(press) {
                let id = overlay.markAt(press, true)
                let at = overlay.markPosition(id)
                if (id !== 0) {
                    if (!MissionEditController.beginDrag(id)) return
                } else {
                    if (overlay.markAt(press, false) !== 0) return                   // 옮길 수 없는 표식이에요. 그 아래의 손잡이로 점을 넣지 않게 여기서 멈춰요.
                    const beforeId = overlay.handleAt(press)
                    if (beforeId === 0) return
                    at = overlay.handlePosition(beforeId)
                    id = MissionEditController.beginInsertDrag(beforeId, missionLayer.coordinateAt(at, 0, beforeId))
                    if (id === 0) return
                }
                grab = Qt.point(press.x - at.x, press.y - at.y)
                itemId = id
            }
            function apply() {
                if (!active || itemId === 0) return
                const at = Qt.point(centroid.position.x - grab.x, centroid.position.y - grab.y)
                MissionEditController.dragTo(itemId, missionLayer.coordinateAt(at, itemId, 0))   // 무효 좌표는 편집기가 거부해 점이 앞 자리에 남고, 끌기는 이어져 손이 돌아오면 다시 따라와요.
            }
            onActiveChanged: {
                if (active) {
                    missionLayer.mapPane.follow = false
                    itemId = 0
                    begin(centroid.pressPosition)
                    apply()
                } else if (itemId !== 0) {
                    itemId = 0
                    MissionEditController.endDrag(true)
                }
            }
            onCentroidChanged: apply()
        }
    }
    Connections {
        target: missionLayer.mapPane
        function onOwnerTapped(coordinate, position) {
            if (missionLayer.mapPane.tapOwner !== "mission") return
            missionLayer.focusKeys()
            const now = Date.now()
            const near = Math.hypot(position.x - missionLayer.lastTapAt.x, position.y - missionLayer.lastTapAt.y) <= MissionEditController.doubleTapPx
            if (near && now - missionLayer.lastTapMs < Application.styleHints.mouseDoubleClickInterval) return
            missionLayer.lastTapMs = now
            missionLayer.lastTapAt = position
            MissionEditController.addAt(coordinate)
        }
    }
    Connections {                                  // 끄는 동안 지도가 움직여도 끌던 점이 손 아래에 남도록 자리를 다시 셈해요.
        target: missionLayer.mapPane.map
        enabled: drag.active
        function onCenterChanged() { drag.apply() }
        function onZoomLevelChanged() { drag.apply() }
        function onTiltChanged() { drag.apply() }
    }
    Connections {
        target: MissionEditController
        function onEditingChanged() { if (missionLayer.editing && missionLayer.mapPane.showControls) missionLayer.focusKeys() }
        function onKeysWanted() { if (missionLayer.mapPane.showControls) missionLayer.focusKeys() }
        function onDragChanged() { if (drag.itemId !== 0 && MissionEditController.dragId() !== drag.itemId) drag.itemId = 0 }
        function onViewWanted() {
            if (!missionLayer.mapPane.showControls) return
            const map = missionLayer.mapPane.map
            const fit = overlay.viewFit(map.minimumZoomLevel, map.maximumZoomLevel)
            if (fit.center === undefined) return
            missionLayer.mapPane.follow = false
            map.zoomLevel = fit.zoom
            map.center = fit.center
        }
    }
}
