// [0.6.2 5.8 T7] specs/features/0.6.2-vehicle-motion.md
// [0.5.0 5.6.9 T19 T27] specs/features/0.5.0-map.md
/** 기체마다 지나온 길(궤적)을 선으로 그리는 지도 레이어예요.
 * 입력: 얹힌 지도 부품 mapPane과 MapController의 기체 표식 목록(sysid·hasPosition·shownCoordinate)·궤적이에요.
 * 출력: 기체마다 MapPolyline "mapTrail_<sysid>"(받은 점만)와 "mapTrailTip_<sysid>"(마지막 점에서 그린 기체까지 두 점)예요.
 *       만들 때 그 기체의 궤적을 받고, 그린 기체가 닿은 점이 더해지면 끝에 붙여요. 그래서 궤적 끝은 늘 그린 기체에 닿아 있어요.
 * 실패: 궤적 최대 점 수를 넘는 점은 오래된 쪽부터 지워요. 궤적 지우기에는 선을 비워요. 점이나 위치가 없으면 끝 선은 비어 있어요.
 */
import QtQuick
import QtLocation
import Kgc.Ui
import Kgc.Map

MapItemGroup {
    property var mapPane
    // Repeater는 지도에 얹히지 않으므로 MapItemView로 기체마다 선을 만들어요.
    MapItemView {
        model: MapController.vehicles
        delegate: MapItemGroup {
            id: trail
            required property var model
            readonly property int sysid: model.sysid
            // 선의 마지막 점이에요. 비어 있으면 null이에요.
            property var lastPoint: null
            MapPolyline {
                id: trailLine
                objectName: "mapTrail_" + trail.sysid
                line.color: Theme.mapTrail
                line.width: Theme.mapTrailWidth
                Component.onCompleted: {
                    path = MapController.trailOf(trail.sysid)
                    trail.lastPoint = pathLength() > 0 ? coordinateAt(pathLength() - 1) : null
                }
                Connections {
                    target: MapController
                    function onTrailPointAdded(sysid, coordinate) {
                        if (sysid !== trail.sysid) return
                        trailLine.addCoordinate(coordinate)
                        while (trailLine.pathLength() > MapController.trailMaxPoints) trailLine.removeCoordinate(0)
                        trail.lastPoint = coordinate
                    }
                    function onTrailsCleared() {
                        trailLine.path = []
                        trail.lastPoint = null
                    }
                    // 최대 점 수를 줄이면 서비스의 궤적과 같은 규칙으로 넘는 점을 앞에서 지워요.
                    function onTrailMaxPointsChanged() {
                        while (trailLine.pathLength() > MapController.trailMaxPoints) trailLine.removeCoordinate(0)
                    }
                }
            }
            // 긴 선의 끝을 프레임마다 옮기면 점이 많을 때 느려서, 끝만 따로 두 점으로 그려요.
            // 줄이 없어지는 동안 model의 값이 undefined여도 빈 선이 되게 hasPosition은 true와 견줘요.
            MapPolyline {
                objectName: "mapTrailTip_" + trail.sysid
                line.color: Theme.mapTrail
                line.width: Theme.mapTrailWidth
                path: trail.lastPoint !== null && trail.model.hasPosition === true ? [trail.lastPoint, trail.model.shownCoordinate] : []
            }
        }
    }
}
