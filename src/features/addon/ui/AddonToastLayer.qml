// [0.8.0 6.3] specs/features/0.8.0-addon.md
/** 플러그인이 보낸 알림(Addon.notify)을 지도 부품 위 띠에 보여요(레이어 addonToast, 순서 85).
 * 입력: mapPane(MapLayerSlot 약속)과 AddonController.pluginToast(text, level; 글은 이름까지 채운 것)예요.
 * 출력: 가운데 지도 부품(showControls)에서만, 지도 부품 위 끝에서 inset 아래, 앱 창 가로 가운데의 fly 토스트 칸
 *       (dialogWidth) 오른쪽부터 패널 닫기 단추 왼쪽까지의 자리에 오른쪽으로 붙여 "<플러그인 이름>: <글>"을 6초 보여요.
 *       두 줄을 넘으면 끝을 …로 줄여요(두 줄이면 열린 패널 몸통에 닿지 않아요). warning은 글 앞에 고리 두른 주황 점이에요.
 *       글은 글자 그대로 보이고, 앱의 내림 목록·대화 상자 아래에 그려져요(z −1).
 *       새 알림은 보이던 것을 바꾸고 6초를 다시 세요.
 * 실패: 다른 지도 부품(showControls 거짓)에서는 아무것도 하지 않아요.
 * 흐름:
 * 1. pluginToast — 글과 수준을 바꾸고 자리를 정해 열고 TimerBox(Theme.flyToastMs)를 다시 시작해요.
 */
import QtQuick
import QtQuick.Controls
import QtLocation
import Kgc.Ui
import Kgc.Addon

MapItemGroup {
    id: toastLayer
    property var mapPane
    property bool warning: false
    Popup {
        id: toastPopup
        objectName: "addonToast"
        parent: Overlay.overlay
        // 앱의 내림 목록·대화 상자(z 0)가 언제 열렸든 이 토스트 위에 그려져요(Overlay는 z가 먼저예요).
        z: -1
        // 오른쪽 끝 = 지도 부품 오른쪽 − (panelInset + inset + frameButtonSize + inset): 열린 패널의 닫기 단추를 덮지 않아요.
        // 왼쪽 끝 = 앱 창 가운데 + dialogWidth / 2 + inset: 가운데의 fly 토스트(폭 ≤ dialogWidth)와 겹치지 않아요.
        // 쓸 수 있는 폭은 place()가 정해요: 바인딩으로 두면 좌 메뉴 폭이 바뀔 때 지도 부품의 새 폭과 옛 자리를 섞어 읽어요.
        property real room: 0
        function place() {
            const pane = toastLayer.mapPane
            const at = pane.mapToItem(parent, 0, 0)
            const right = at.x + pane.width - Theme.panelInset - Theme.inset * 2 - Theme.frameButtonSize
            room = right - (parent.width + Theme.dialogWidth) / 2 - Theme.inset
            x = right - width
            y = at.y + Theme.inset
        }
        width: Math.max(0, Math.min(implicitWidth, room))
        modal: false; focus: false; closePolicy: Popup.NoAutoClose; padding: 0; background: null
        contentItem: Toast {
            id: toast
            objectName: "addonToastText"
            wrapMode: Text.Wrap
            maximumLineCount: 2
            elide: Text.ElideRight
            textFormat: Text.PlainText
            leftPadding: toastLayer.warning ? Theme.inset * 2 + dot.width : Theme.inset
            StatusDot {
                id: dot
                visible: toastLayer.warning
                level: "warn"
                // 다크 테마의 ink 바탕에서는 warn 점만으로 잘 안 보여 토스트 글색 고리를 둘러요.
                border.width: Theme.lineWidth
                border.color: Theme.inkInverse
                x: Theme.inset
                anchors.verticalCenter: parent.verticalCenter
            }
        }
        onAboutToShow: place()
        onWidthChanged: if (visible) place()
        onHeightChanged: if (visible) place()
    }
    TimerBox { id: toastTimer; interval: Theme.flyToastMs; onTriggered: toastPopup.close() }
    // 좌 메뉴를 펴고 접거나 창 크기가 바뀌면 다음 차례에 자리를 다시 정해요.
    Connections {
        target: toastLayer.mapPane
        enabled: toastPopup.visible
        function onWidthChanged() { Qt.callLater(toastPopup.place) }
        function onHeightChanged() { Qt.callLater(toastPopup.place) }
    }
    Connections {
        target: AddonController
        function onPluginToast(text, level) {
            if (!toastLayer.mapPane.showControls) return
            toastLayer.warning = level === "warning"
            toast.text = text
            toastPopup.open()
            toastTimer.restart()
        }
    }
}
