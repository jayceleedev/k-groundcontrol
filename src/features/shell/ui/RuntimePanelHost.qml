// [0.8.0 4.9] specs/features/0.8.0-addon-code.md
// [0.8.0 6.2] specs/features/0.8.0-addon.md
/** 가운데 패널 몸통에 둘째 쪽 항목의 창(다른 엔진의 네이티브 자식 창)을 붙여 보여줘요.
 * 입력: entry(CenterArea의 selectedRuntime: panelId·problemText·detailPanel·detailArg, 없으면 null), runtimePanelRegistry예요.
 * 출력: 창을 받으면 WindowContainer로 이 항목 자리에 붙여요. 앱 팝업·대화 상자·토스트·풍선이 이 자리와 겹치는 동안은
 *       창을 찍은 정지 그림을 보이고 창은 숨겨요(겹침이 끝나면 살아 있는 창으로 돌아가요). 창을 받지 못하면 오류 카드예요.
 * 실패: 등록부가 창을 주지 않으면(멈춘 플러그인, 불러오기 실패) 오류 카드와 자세히 단추만 보여요.
 * 흐름:
 * 1. entry가 바뀜 — 붙어 있던 창을 떼고(플러그인 창·컨테이너 숨김 → window = null → release) 새 id로 window(id)를 불러요.
 * 2. 앱 팝업이 겹침 — snapshot(id)의 그림을 보이고, 앱 창의 다음 frameSwapped에서 창을 숨겨요.
 * 3. 겹침이 끝남 — 창을 다시 보이고, 그 창의 다음 frameSwapped에서 그림을 치워요. 숨길 때 셸 창으로 간 키보드 초점은 돌려주지 않아요
 *    (requestActivate를 부르지 않아요: 누름 없는 활성화라 창 지킴 G3이 되돌려요). 사용자가 몸통을 누르면 다시 플러그인 창으로 가요.
 * 4. detachRequested(id) — 공급자가 지우기 전에 같은 차례에서 떼요(release는 부르지 않음).
 * 5. itemReset(id) — 다시 window(id)를 불러 창이 오면 보이고, 오지 않으면 오류 카드예요.
 * 6. 자세히 — navigator.open(detailPanel, detailArg)로 앱 설정 → 플러그인의 그 플러그인 자세히를 열어요.
 */
import QtQuick
import QtQuick.Controls
import Kgc.Ui

Item {
    id: host
    objectName: "runtimePanelHost"
    property var entry: null
    readonly property string panelId: entry ? entry.panelId : ""
    property string shownId: ""        // 붙인(또는 붙이려 한) 항목, 빈 값 = 없음
    property bool shown: false         // 창이 붙어 있음
    property bool detached: false      // 공급자가 놓는 중(detachRequested 뒤 itemReset 전): 오류 카드도 숨김
    property bool overlapped: false    // 앱의 팝업류가 이 자리와 겹침
    property bool freezing: false      // 그림을 보였고 앱 창의 다음 프레임을 기다림
    property bool thawing: false       // 창을 다시 보였고 그 창의 다음 프레임을 기다림
    onPanelIdChanged: attach()
    onOverlappedChanged: overlapped ? freeze() : thaw()
    onWidthChanged: Qt.callLater(recheck)
    onHeightChanged: Qt.callLater(recheck)
    Component.onCompleted: attach()
    Component.onDestruction: detach(true)

    function attach() {
        if (panelId !== "" && panelId === shownId && !detached) return
        detach(true)
        if (panelId === "") return
        shownId = panelId
        open()
    }
    function open() {
        detached = false
        const window = runtimePanelRegistry.window(shownId)
        shown = window !== null
        if (!shown) return
        container.window = window
        recheck()
        // 이미 겹쳐 있으면 겹침이 끝날 때(thaw) 처음 보여요. 아직 그려지지 않은 창은 찍지 않아요.
        if (!overlapped) container.visible = true
    }
    // 차례: 플러그인 창·컨테이너 숨김 → window = null → (release면) 공급자가 항목 → 창 → 엔진을 지움.
    function detach(release) {
        if (shownId === "") return
        const id = shownId
        unplug()
        shownId = ""
        detached = false
        if (release) runtimePanelRegistry.release(id)
    }
    function unplug() {
        // 컨테이너는 제 창을 다음 다듬기(updatePolish)에서야 숨기므로, 부모 없이 보이는 창이 잠깐도 없게 창부터 숨겨요(창 지킴 G1).
        if (container.window) container.window.visible = false
        container.visible = false
        container.window = null
        still.visible = false
        still.source = ""
        shown = false
        freezing = false
        thawing = false
    }
    function freeze() {
        thawing = false
        if (!shown || !container.visible) return
        const url = runtimePanelRegistry.snapshot(shownId)
        if (url.toString() === "") { container.visible = false; return }
        still.source = url
        still.visible = true
        freezing = true
    }
    function thaw() {
        if (freezing) { freezing = false; still.visible = false; still.source = ""; return }
        if (!shown) return
        container.visible = true
        thawing = true
    }
    function recheck() {
        const layer = host.Overlay.overlay
        if (!layer || !shown) { overlapped = false; return }
        const mine = host.mapToItem(null, 0, 0, host.width, host.height)
        let hit = false
        for (const item of layer.visibleChildren) {
            const box = item.mapToItem(null, 0, 0, item.width, item.height)
            if (box.width > 0 && box.height > 0 && box.x < mine.x + mine.width && mine.x < box.x + box.width
                    && box.y < mine.y + mine.height && mine.y < box.y + box.height) { hit = true; break }
        }
        overlapped = hit
    }
    Connections {
        target: runtimePanelRegistry
        function onDetachRequested(id) { if (id === host.shownId) { host.unplug(); host.detached = true } }
        function onItemReset(id) { if (id === host.shownId) { host.unplug(); host.open() } }
    }
    // frameSwapped는 그리기 스레드에서 나지만 QML 처리기는 GUI 스레드에서 돌아요(threaded render loop에서 잼).
    Connections {
        target: host.Window.window
        enabled: host.freezing
        function onFrameSwapped() { host.freezing = false; if (host.overlapped) container.visible = false }
    }
    Connections {
        target: container.window
        enabled: host.thawing
        function onFrameSwapped() { host.thawing = false; if (!host.overlapped) { still.visible = false; still.source = "" } }
    }
    Connections {
        target: host.Overlay.overlay
        function onVisibleChildrenChanged() { Qt.callLater(host.recheck) }
    }
    // 열린 팝업이 움직이거나 커져도(토스트 글이 바뀜) 다시 봐요.
    Instantiator {
        model: host.Overlay.overlay ? host.Overlay.overlay.visibleChildren : []
        delegate: Connections {
            required property var modelData
            target: modelData
            function onXChanged() { Qt.callLater(host.recheck) }
            function onYChanged() { Qt.callLater(host.recheck) }
            function onWidthChanged() { Qt.callLater(host.recheck) }
            function onHeightChanged() { Qt.callLater(host.recheck) }
        }
    }
    // 정지 그림은 창과 같은 자리·크기라서 숨긴 창 자리에 그대로 보여요(앱 장면 안, 창 아래).
    Image {
        id: still
        objectName: "runtimePanelSnapshot"
        anchors.fill: parent
        visible: false
        cache: false
        smooth: false
        asynchronous: false
    }
    WindowContainer {
        id: container
        objectName: "runtimePanelContainer"
        anchors.fill: parent
        visible: false
    }
    Card {
        objectName: "runtimePanelError"
        visible: host.shownId !== "" && !host.shown && !host.detached
        anchors.top: parent.top
        anchors.horizontalCenter: parent.horizontalCenter
        width: Math.min(parent.width, Theme.dialogWidth)
        title: qsTranslate("Shell", "열기 실패")
        Text {
            objectName: "runtimePanelErrorText"
            width: parent.width
            visible: text !== ""
            text: host.entry ? host.entry.problemText : ""
            textFormat: Text.PlainText
            color: Theme.inkMuted
            font.family: Theme.monoFamily
            font.pixelSize: Theme.fontSize
            wrapMode: Text.Wrap
        }
        ActionButton {
            objectName: "runtimePanelDetails"
            kind: "secondary"
            text: qsTranslate("Shell", "자세히")
            onClicked: navigator.open(host.entry.detailPanel, host.entry.detailArg)
        }
    }
}
