// [0.6.1 5.7 T7 T8 T9] specs/features/0.6.1-map-tilt.md
/** 지도 위 땅 점 하나에 홈 기준 높이의 기둥과 땅 그림자 점을 그리는 부품이에요(기체·여기로 가기 목표·미리 보기가 같이 써요).
 * 입력: 그 지도 부품의 Map map, 땅 점 좌표 coordinate, 홈 기준 높이 heightM(m), 선 색 color(표식 색),
 *       점선인지 dashed(보내는 중·미리 보기), 꼭대기 표식 크기 markerSize예요. viewportRevision은 안쪽 상태예요.
 * 출력: 땅 점의 화면 위치 ground, 그리는지 shown, 땅 점 기준 꼭대기 자리 topX·topY(px, 오른쪽·아래가 +)를 내요.
 *       그리면 이 부품의 (0, 0)인 땅 점에 그림자 점(지름 markerSize의 절반)을, 땅 점에서 꼭대기까지 선을 그려요.
 *       꼭대기는 땅 점에서 최소 markerSize / 2 + Theme.mapPoleMinLength 떨어져요(표식 가장자리부터 잰 최소 길이).
 *       카메라(가운데·확대·기울기·시야각)가 바뀌면 다시 셈하고, 지도 크기가 바뀌면 한 차례 뒤에 다시 셈해요.
 * 실패: 위에서 보기, 높이 모름, 0.5 m 미만, 셈이 유효하지 않으면 아무것도 그리지 않고 꼭대기는 (0, 0)이에요.
 */
import QtQuick
import QtQuick.Shapes
import QtLocation
import QtPositioning
import Kgc.Ui
import Kgc.Map

// 쓰는 쪽은 MapQuickItem의 sourceItem 안에서 이 부품의 (0, 0)이 땅 점에 오게 놓고 표식을 (topX, topY)에 놓아요.
// 크기가 0×0이라 자식은 음수 자리에 그려지고 자르지 않아요. 그림자 → 선 → 쓰는 쪽의 표식 차례로 겹쳐요.
Item {
    id: mapPole
    required property Map map
    property var coordinate: QtPositioning.coordinate()
    property real heightM: Number.NaN
    property color color
    property bool dashed: false
    property real markerSize: 0
    // 지도 크기가 바뀐 뒤 한 차례 늦게 하나 늘어요(ground를 다시 셈하게 해요).
    property int viewportRevision: 0
    function bumpViewport() { mapPole.viewportRevision += 1 }
    // Qt Map은 크기 신호를 투영의 화면 크기를 바꾸기 전에 내므로, 그 자리에서 셈하지 않고 한 차례 미뤄요.
    Connections {
        target: mapPole.map
        function onWidthChanged() { Qt.callLater(mapPole.bumpViewport) }
        function onHeightChanged() { Qt.callLater(mapPole.bumpViewport) }
    }
    // fromCoordinate는 함수라 QML이 의존을 모르므로, 카메라 값과 viewportRevision을 읽어 바뀌면 다시 셈하게 해요.
    readonly property point ground: {
        const center = mapPole.map.center
        const zoom = mapPole.map.zoomLevel
        const tilt = mapPole.map.tilt
        const fov = mapPole.map.fieldOfView
        const revision = mapPole.viewportRevision
        return mapPole.map.fromCoordinate(mapPole.coordinate, false)
    }
    readonly property var offset: MapController.poleOffset(mapPole.ground, mapPole.map.width, mapPole.map.height, mapPole.map.tilt,
        mapPole.map.fieldOfView, mapPole.map.zoomLevel, mapPole.coordinate.latitude, mapPole.heightM,
        mapPole.markerSize / 2 + Theme.mapPoleMinLength)
    readonly property bool shown: offset.valid
    readonly property real topX: shown ? offset.dx : 0
    readonly property real topY: shown ? offset.dy : 0
    Rectangle {
        objectName: "mapPoleShadow"
        visible: mapPole.shown
        width: mapPole.markerSize / 2
        height: width
        radius: width / 2
        x: -width / 2
        y: -height / 2
        color: Theme.mapShadow
    }
    Shape {
        objectName: "mapPoleLine"
        visible: mapPole.shown
        opacity: Theme.mapPoleOpacity
        ShapePath {
            strokeColor: mapPole.color
            strokeWidth: Theme.mapPoleWidth
            strokeStyle: mapPole.dashed ? ShapePath.DashLine : ShapePath.SolidLine
            dashPattern: [2, 2]
            fillColor: "transparent"
            capStyle: ShapePath.FlatCap
            startX: 0
            startY: 0
            PathLine { x: mapPole.topX; y: mapPole.topY }
        }
    }
}
