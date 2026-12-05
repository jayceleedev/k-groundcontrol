// [0.8.0 6.3] specs/features/0.8.0-addon.md
/** 모든 플러그인의 지도 도형을 앱 엔진에서 그려요(레이어 addonShapes, 순서 28: 미션 27 위, 기체 30 아래).
 * 입력: mapPane(MapLayerSlot 약속)과 AddonController.mapCircles·mapLines·mapPolygons·mapMarkers(검사한 도형, ≤ 10 Hz로 다시 만듦)예요.
 * 출력: 원 MapCircle, 선 MapPolyline, 다각형 MapPolygon, 표식 MapQuickItem(앱이 그린 아이콘 그림과 글)이에요.
 *       색은 "#rrggbb"·"#aarrggbb"면 그대로, 아니면 약속한 Theme 색 이름으로 읽어요(이름은 parseShapes가 이미 걸렀어요).
 * 실패: 도형을 누를 수 없어요(지도 누르기는 지도가 받아요).
 */
import QtQuick
import QtLocation
import Kgc.Ui
import Kgc.Addon

MapItemGroup {
    id: shapesLayer
    // objectName은 MapPane이 만들 때 "mapLayer_addonShapes"로 줘요(여기 둔 값은 덮여요).
    property var mapPane
    function shapeColor(text) { return text.startsWith("#") ? text : Theme[text] }
    MapItemView {
        model: AddonController.mapCircles
        delegate: MapCircle {
            required property var modelData
            center: modelData.center
            radius: modelData.radiusM
            color: modelData.fill === "" ? "transparent" : shapesLayer.shapeColor(modelData.fill)
            border.color: shapesLayer.shapeColor(modelData.color)
            border.width: modelData.width * Theme.uiScale
        }
    }
    MapItemView {
        model: AddonController.mapLines
        delegate: MapPolyline {
            required property var modelData
            path: modelData.path
            line.color: shapesLayer.shapeColor(modelData.color)
            line.width: modelData.width * Theme.uiScale
        }
    }
    MapItemView {
        model: AddonController.mapPolygons
        delegate: MapPolygon {
            required property var modelData
            path: modelData.path
            color: modelData.fill === "" ? "transparent" : shapesLayer.shapeColor(modelData.fill)
            border.color: shapesLayer.shapeColor(modelData.color)
            border.width: modelData.width * Theme.uiScale
        }
    }
    MapItemView {
        model: AddonController.mapMarkers
        delegate: MapQuickItem {
            required property var modelData
            coordinate: modelData.at
            anchorPoint.x: Theme.iconSize / 2
            anchorPoint.y: Theme.iconSize / 2
            sourceItem: Row {
                spacing: Theme.mapLabelGap
                IconGlyph { width: Theme.iconSize; height: Theme.iconSize; source: modelData.icon; color: shapesLayer.shapeColor(modelData.color) }
                Text {
                    visible: text !== ""
                    textFormat: Text.PlainText
                    text: modelData.text
                    color: shapesLayer.shapeColor(modelData.color)
                    style: Text.Outline
                    styleColor: Theme.mapShadow
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize
                    anchors.verticalCenter: parent.verticalCenter
                }
            }
        }
    }
}
