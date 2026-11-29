// [0.6.2 5.7 T3 T5 T6] specs/features/0.6.2-vehicle-motion.md
// [0.6.1 5.11 T7] specs/features/0.6.1-map-tilt.md
// [0.6.0 5.9 T26] specs/features/0.6.0-fly.md
// [0.5.0 5.6.9 T18 T24] specs/features/0.5.0-map.md
/** 기체마다 기수 방향으로 돌아가는 화살표와 홈 기준 고도 글을 그리는 지도 레이어예요.
 * 입력: 얹힌 지도 부품 mapPane과 MapController의 기체 표식 목록(shownCoordinate·shownHeightM·shownHeading·active·hasPosition·
 *       altitudeText·hasHome·landed)이에요. 자리·높이·기수는 이어 그리는 값이고 고도 글은 받은 값이에요.
 *       mapPane.map의 tilt·fieldOfView·zoomLevel·center·크기를 MapPole과 screenHeading이 읽어요.
 * 출력: 기체마다 MapQuickItem "mapVehicle_<sysid>" 하나예요. 활성 기체는 mapVehicle, 다른 기체는 mapVehicleOther 색이에요.
 *       화살표 "mapVehicleArrow_<sysid>" 오른쪽에 고도 글 "mapVehicleAltitude_<sysid>"("30 m")를 모든 기체에 그려요. 글은 돌지 않아요.
 *       기둥이 그려지면(3D, 홈을 알고 착륙 상태가 땅이 아니고 고도 0.5 m 이상, 셈 유효) 화살표를 기둥 꼭대기
 *       (땅 점에서 최소 표식 반 + mapPoleMinLength)에, 땅에 그림자 점, 그 사이 기둥(mapVehiclePole_<sysid>)을 그려요.
 *       화살표 방향은 화면에서 실제 방위가 맞게 셈해요(screenHeading).
 * 실패: 위치 없음((0, 0)·NaN)이면 보이지 않아요. 고도를 모르면 글만 숨어요. 기둥을 그리지 않으면 화살표·글은 땅에 있어요.
 */
import QtQuick
import QtQuick.Shapes
import QtLocation
import Kgc.Ui
import Kgc.Map

MapItemGroup {
    id: mapVehicles
    property var mapPane
    MapItemView {
        model: MapController.vehicles
        delegate: MapQuickItem {
            id: marker
            required property var model
            objectName: "mapVehicle_" + model.sysid
            visible: model.hasPosition
            coordinate: model.shownCoordinate
            anchorPoint.x: Theme.mapVehicleSize / 2
            anchorPoint.y: Theme.mapVehicleSize / 2
            sourceItem: Item {
                width: Theme.mapVehicleSize
                height: Theme.mapVehicleSize
                // 부품의 (0, 0)이 땅 점(닻)에 오게 둬요. 착륙 상태가 땅이거나 홈을 모르면 높이를 NaN으로 넘겨 기둥을 그리지 않아요.
                MapPole {
                    id: pole
                    objectName: "mapVehiclePole_" + marker.model.sysid
                    x: Theme.mapVehicleSize / 2
                    y: Theme.mapVehicleSize / 2
                    map: mapVehicles.mapPane.map
                    // 줄이 없어질 때 model의 값이 먼저 사라지므로 형이 있는 marker.coordinate를 읽어요.
                    coordinate: marker.coordinate
                    heightM: marker.model.hasHome && !marker.model.landed ? marker.model.shownHeightM : Number.NaN
                    color: marker.model.active ? Theme.mapVehicle : Theme.mapVehicleOther
                    markerSize: Theme.mapVehicleSize
                }
                // 기둥이 없으면 topX·topY가 0이라 화살표 가운데가 땅 점이에요.
                Item {
                    id: arrow
                    objectName: "mapVehicleArrow_" + marker.model.sysid
                    x: pole.topX
                    y: pole.topY
                    width: Theme.mapVehicleSize
                    height: Theme.mapVehicleSize
                    // MapQuickItem이 sourceItem의 회전 기준을 왼쪽 위로 바꿔 놓으므로, 안쪽 Shape를 가운데 기준으로 돌려요.
                    // 기둥이 있으면 꼭대기(실제 고도)에서, 없으면 땅에서 셈해요. 위에서 보기에서는 기수를 [0, 360)으로 접은 값이에요.
                    Shape {
                        anchors.fill: parent
                        rotation: {
                            const view = mapVehicles.mapPane.map
                            return MapController.screenHeading(pole.ground, view.width, view.height, view.tilt, view.fieldOfView,
                                                               view.zoomLevel, marker.coordinate.latitude,
                                                               pole.shown ? pole.heightM : 0, marker.model.shownHeading)
                        }
                        preferredRendererType: Shape.CurveRenderer
                        ShapePath {
                            fillColor: marker.model.active ? Theme.mapVehicle : Theme.mapVehicleOther
                            strokeColor: Theme.mapVehicleOutline
                            strokeWidth: Theme.lineWidth * 2
                            joinStyle: ShapePath.RoundJoin
                            startX: Theme.mapVehicleSize * 0.5
                            startY: 0
                            PathLine { x: Theme.mapVehicleSize * 0.9; y: Theme.mapVehicleSize * 0.9 }
                            PathLine { x: Theme.mapVehicleSize * 0.5; y: Theme.mapVehicleSize * 0.7 }
                            PathLine { x: Theme.mapVehicleSize * 0.1; y: Theme.mapVehicleSize * 0.9 }
                            PathLine { x: Theme.mapVehicleSize * 0.5; y: 0 }
                        }
                    }
                }
                // 화살표 밖 형제라 화살표와 함께 돌지 않아요.
                Text {
                    objectName: "mapVehicleAltitude_" + marker.model.sysid
                    visible: text !== ""
                    text: marker.model.altitudeText
                    x: arrow.x + arrow.width + Theme.mapLabelGap
                    anchors.verticalCenter: arrow.verticalCenter
                    font.pixelSize: Theme.captionSize
                    color: Theme.osdInk
                    style: Text.Outline
                    styleColor: Theme.osdShadow
                }
            }
        }
    }
}
