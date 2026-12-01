// [0.7.0 2.7] specs/features/0.7.0-mission-code.md
// [0.6.1 5.12 T8 T9] specs/features/0.6.1-map-tilt.md
// [0.6.0 5.11.10 T19] specs/features/0.6.0-fly.md
/** 지도를 한 번 누른 곳에 여기로 가기 창과 점선 미리 보기를 여는 지도 레이어예요(id flyGoTo, order 90 — 다른 레이어 위).
 * 입력: 얹힌 지도 부품 mapPane(그 tapped·follow·map)과 FlyController의 canGoTo·readinessChanged·vehicleChanged예요.
 *       창의 previewAltitude(MapPole), mapPane의 tilted·tiltedChanged와 map 높이(창 자리)도 읽어요.
 * 출력: 여기로 가기를 할 수 있을 때 누른 좌표 point에 창 flyGoToWindowItem과 미리 보기 flyGoToPreview를 보여요.
 *       3D에서는 미리 보기가 창의 고도(확정 값)의 점선 기둥(flyGoToPreviewPole) 꼭대기에 있어요.
 *       창은 좌표에 붙어 지도와 함께 움직이고, 기본은 2D에서 점의 오른쪽 위, 3D에서 오른쪽 아래예요(자리가 없으면 왼쪽으로,
 *       위아래 반대로 뒤집어요). 창을 연 채 3D를 켜거나 끄면 창 자리만 다시 정해요(적은 고도는 그대로).
 *       창을 열면 이 지도 부품의 따라가기를 꺼요(닫아도 다시 켜지 않아요). 지도 부품마다 따로 열려요.
 * 실패: 여기로 가기를 할 수 없으면 누르기에 창이 열리지 않아요. 열린 채 할 수 없게 되거나 활성 기체가 바뀌면 닫혀요.
 *       지도 누르기의 주인이 생기면 닫혀요.
 * 흐름:
 * 1. MapPane.tapped — 끌지 않은 한 번 누르기의 좌표가 와요.
 * 2. openAt — canGoTo를 보고 point를 정해요. 이미 열려 있으면 창만 옮기고 적어 둔 고도는 그대로예요.
 * 3. FlyGoToWindow.prepare — 화면 점·지도 폭·높이·3D인지(tilted)로 자리를 정하고(2D는 점의 오른쪽 위, 3D는 오른쪽 아래가
 *    기본이고 자리가 없으면 뒤집어요), 새로 열 때만 고도와 기체를 정해요.
 * 4. 창의 flyGoToConfirm(길게 누르기) → FlyController.goTo → FlyService::goTo, 보냈으면 sent로 창이 닫혀요.
 */
import QtQuick
import QtQuick.Shapes
import QtLocation
import QtPositioning
import Kgc.Ui
import Kgc.Map
import Kgc.Fly

MapItemGroup {
    // 뿌리 id를 layer로 두면 Item의 layer 속성을 가려 qmllint가 경고하므로(id-shadows-member) 레이어 id와 같은 이름을 써요.
    id: flyGoTo
    property var mapPane
    // 연 창의 좌표예요. 무효 좌표면 창이 닫힌 거예요.
    property var point: QtPositioning.coordinate()
    readonly property bool open: point.isValid
    function openAt(coordinate) {
        if (!FlyController.canGoTo) return
        const fresh = !flyGoTo.open
        point = coordinate
        flyGoTo.mapPane.follow = false
        goToWindow.prepare(flyGoTo.mapPane.map.fromCoordinate(coordinate, false), flyGoTo.mapPane.map.width,
                           flyGoTo.mapPane.map.height, flyGoTo.mapPane.tilted, fresh)
    }
    function close() { point = QtPositioning.coordinate() }
    Connections {
        target: flyGoTo.mapPane
        function onTapped(coordinate, position) { flyGoTo.openAt(coordinate) }
        // 3D를 켜고 끄면(30~60° 끌기는 tilted를 바꾸지 않아요) 연 창의 자리만 다시 정해요. 적은 고도와 기체는 그대로예요.
        // tiltChanged는 투영 카메라를 바꾼 뒤에 오므로 여기서 부르는 fromCoordinate는 이미 새 기울기로 셈해요.
        function onTiltedChanged() {
            if (flyGoTo.open)
                goToWindow.prepare(flyGoTo.mapPane.map.fromCoordinate(flyGoTo.point, false), flyGoTo.mapPane.map.width,
                                   flyGoTo.mapPane.map.height, flyGoTo.mapPane.tilted, false)
        }
        function onTapOwnerChanged() { if (flyGoTo.mapPane.tapOwner !== "") flyGoTo.close() }
    }
    Connections {
        target: FlyController
        function onReadinessChanged() { if (!FlyController.canGoTo) flyGoTo.close() }
        function onVehicleChanged() { flyGoTo.close() }
    }
    // 목표 표식과 같은 크기·색의 점선 빈 원이에요(이 지도 부품에만 있어요).
    MapQuickItem {
        objectName: "flyGoToPreview"
        visible: flyGoTo.open
        coordinate: flyGoTo.point
        anchorPoint.x: Theme.flyTargetSize / 2
        anchorPoint.y: Theme.flyTargetSize / 2
        sourceItem: Item {
            width: Theme.flyTargetSize
            height: Theme.flyTargetSize
            // 부품의 (0, 0)이 땅 점(닻)에 오게 둬요. 고도 칸 글이 범위 밖이면 높이가 NaN이라 기둥 없이 땅에 원만 있어요.
            MapPole {
                id: previewPole
                objectName: "flyGoToPreviewPole"
                x: Theme.flyTargetSize / 2
                y: Theme.flyTargetSize / 2
                map: flyGoTo.mapPane.map
                coordinate: flyGoTo.point
                heightM: goToWindow.previewAltitude
                color: Theme.flyTarget
                dashed: true
                markerSize: Theme.flyTargetSize
            }
            Item {
                id: previewMark
                objectName: "flyGoToPreviewMark"
                x: previewPole.topX
                y: previewPole.topY
                width: Theme.flyTargetSize
                height: Theme.flyTargetSize
                Shape {
                    anchors.fill: parent
                    ShapePath {
                        strokeColor: Theme.flyTarget
                        strokeWidth: Theme.flyTargetLineWidth
                        strokeStyle: ShapePath.DashLine
                        dashPattern: [2, 2]
                        fillColor: "transparent"
                        PathAngleArc {
                            centerX: Theme.flyTargetSize / 2
                            centerY: Theme.flyTargetSize / 2
                            radiusX: Theme.flyTargetSize / 2 - Theme.flyTargetLineWidth
                            radiusY: Theme.flyTargetSize / 2 - Theme.flyTargetLineWidth
                            startAngle: 0
                            sweepAngle: 360
                        }
                    }
                }
            }
        }
    }
    // flipY가 거짓이면(점 위) 창의 아래 모서리가 점 위로, 참이면(점 아래) 위 모서리가 점 아래로 inset만큼 떨어져요.
    // flipX가 거짓이면 왼쪽 모서리가 점 오른쪽으로, 참이면 오른쪽 모서리가 점 왼쪽으로 inset만큼 떨어져요.
    MapQuickItem {
        objectName: "flyGoToWindowItem"
        visible: flyGoTo.open
        coordinate: flyGoTo.point
        anchorPoint.x: goToWindow.flipX ? goToWindow.width + Theme.inset : -Theme.inset
        anchorPoint.y: goToWindow.flipY ? -Theme.inset : goToWindow.height + Theme.inset
        sourceItem: FlyGoToWindow {
            id: goToWindow
            point: flyGoTo.point
            onCancelled: flyGoTo.close()
            onSent: flyGoTo.close()
        }
    }
}
