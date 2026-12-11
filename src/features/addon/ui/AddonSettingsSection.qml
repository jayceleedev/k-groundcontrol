// [0.8.0 8.10 8.13] specs/features/0.8.0-addon-code.md
// [0.8.0 6.4] specs/features/0.8.0-addon.md
/** 앱 설정 → 플러그인 범주의 내용이에요(addon.html ⑤).
 * 입력: AddonController(plugins·appApiVersion·pluginsEnabled·pluginsLocked·expandedId·toast), [0.8.2] AddonInstallController예요.
 * 출력: [0.8.2] GitHub 설치 줄, 플러그인 API 안내, --no-plugins 알림, 목록 머리와 폴더 단추, 끄기 안내,
 *       플러그인 줄(왼쪽 플러그인 쪽과 같은 차례), 빈 목록 안내, 토스트, [0.8.2] 확인 창이에요.
 * 실패: 없어요. 하지 못한 일은 줄의 칩·흐린 단추의 풍선·토스트·설치 줄의 오류 글로 보여요.
 * 흐름:
 * 1. 플러그인 폴더 열기 — AddonController.openFolder예요.
 * 2. 줄의 지우기·되돌리기 요청 — AddonDialogs의 물음 창을 열어요([0.8.2]).
 * 3. reveal(id)(AppSettingsPanel.onArg의 "addons/<id>") — AddonController.expandedId를 쓰고, 그 줄이 화면 밖이면 보이게 옮겨요(이미 펼친 줄이어도).
 */
import QtQuick
import QtQuick.Controls
import Kgc.Ui
import Kgc.Addon

Section {
    id: section
    objectName: "addonSettings"
    category: "addons"
    // 줄마다 단추 묶음의 폭을 목록에서 가장 넓은 것으로 맞춰 칩이 한 세로줄에 서게 해요(목업 ⑤).
    // 줄은 목록(Column)의 자식에서 읽어요: 다시 읽기는 줄 수가 같아도 줄을 모두 새로 만드는데 Repeater의 count·itemAt은
    // 그때 알려 주지 않아, 새 줄의 폭 바뀜(언어·펼침)을 놓쳐요. 자식 목록은 줄이 생기고 없어질 때마다 알려 줘요.
    readonly property real actionsWidth: {
        let widest = 0
        const made = rows.parent ? rows.parent.children : []
        for (let i = 0; i < made.length; ++i) {
            const row = made[i] as AddonRow
            if (row) widest = Math.max(widest, row.actionsImplicitWidth)
        }
        return widest
    }
    AddonInstallBar { width: section.width }
    // 0.8.2부터 설치 줄의 안내가 앱의 플러그인 API를 함께 알려 이 줄은 보이지 않아요.
    Text {
        objectName: "addonApiHint"
        visible: false
        text: qsTranslate("Addon", "이 앱의 플러그인 API: %1").arg(AddonController.appApiVersion)
        color: Theme.inkMuted
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSize
    }
    Banner {
        objectName: "addonNoPluginsNote"
        visible: !AddonController.pluginsEnabled
        closable: false
        level: "info"
        // 같은 데이터 폴더의 다른 앱이 잠금을 쥔 실행은 --no-plugins로 시작하지 않았으므로 글이 달라요.
        text: AddonController.pluginsLocked ? qsTranslate("Addon", "다른 K-GroundControl에서 이 데이터 폴더 사용 중: 목록만 표시, 불러오기 안 됨")
            : qsTranslate("Addon", "--no-plugins로 시작됨: 목록만 표시, 불러오기 안 됨")
    }
    Item {
        objectName: "addonListHead"
        width: section.width
        height: Theme.controlHeight
        Text {
            id: listHead
            anchors.left: parent.left
            anchors.right: openFolder.left
            anchors.rightMargin: Theme.inset
            anchors.verticalCenter: parent.verticalCenter
            elide: Text.ElideRight
            text: qsTranslate("Addon", "설치된 플러그인 — 이 순서가 왼쪽 플러그인 목록의 순서")
            color: Theme.inkMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.captionSize
            // 좁은 창에서 글이 잘리면 마우스를 올릴 때 온 글을 보여요.
            HoverHandler { id: listHeadHover }
            HintTip { text: listHead.text; visible: listHeadHover.hovered && listHead.truncated }
        }
        ActionButton {
            id: openFolder
            objectName: "addonOpenFolderSettings"
            anchors.right: parent.right
            kind: "secondary"
            text: qsTranslate("Addon", "플러그인 폴더 열기")
            icon.source: "qrc:/kgc/icons/folder.svg"
            onClicked: AddonController.openFolder()
        }
    }
    Text {
        objectName: "addonOffHint"
        width: section.width
        wrapMode: Text.Wrap
        text: qsTranslate("Addon", "꺼진 플러그인은 켜기 전까지 불러오기 안 됨")
        color: Theme.inkMuted
        font.family: Theme.fontFamily
        font.pixelSize: Theme.captionSize
    }
    Column {
        id: list
        objectName: "addonList"
        width: section.width
        spacing: Theme.inset
        Repeater {
            id: rows
            model: AddonController.plugins
            delegate: AddonRow {
                width: section.width
                actionsWidth: section.actionsWidth
                onRemoveRequested: (id, name) => dialogs.askRemove(id, name)
                onRollbackRequested: (id, name, kept, current, usable) => dialogs.askRollback(id, name, kept, current, usable)
            }
        }
    }
    EmptyState {
        objectName: "addonListEmpty"
        visible: rows.count === 0
        width: section.width
        title: qsTranslate("Addon", "플러그인 없음")
        detail: qsTranslate("Addon", "플러그인 폴더에 개별 플러그인 폴더를 넣은 뒤 다시 읽기")
    }
    AddonDialogs { id: dialogs }
    // 범주 내용은 스크롤되므로 토스트는 창 위층에 떠요: 이 범주 가로 가운데, 가운데 패널 아래 끝에서 panelInset 위.
    Popup {
        id: toastPopup
        objectName: "addonSettingsToast"
        parent: Overlay.overlay
        function place() {
            const at = section.mapToItem(parent, section.width / 2, 0)
            x = at.x - width / 2
            y = parent.height - Theme.bottomBarHeight - Theme.panelInset * 2 - height
        }
        width: Math.min(implicitWidth, section.width)
        modal: false; focus: false; closePolicy: Popup.NoAutoClose; padding: 0; background: null
        contentItem: Toast { id: toast; objectName: "addonSettingsToastText"; wrapMode: Text.Wrap; textFormat: Text.PlainText }
        onAboutToShow: place()
        onWidthChanged: if (visible) place()
        onHeightChanged: if (visible) place()
    }
    TimerBox { id: toastTimer; interval: Theme.flyToastMs; onTriggered: toastPopup.close() }
    // 범주를 떠나면(다른 범주·다른 패널) 토스트도 닫아요.
    onVisibleChanged: if (!visible) toastPopup.close()
    function showToast(text) {
        toast.text = text
        toastPopup.open()
        toastTimer.restart()
    }
    // 다른 곳에서 연 "addons/<id>"(AppSettingsPanel.onArg): 그 줄을 펼치고 보이게 옮겨요. 이미 펼친 줄이면 expandedChanged가
    // 오지 않으므로(앱 설정을 닫았다 열면 SettingsPage가 내용을 맨 위로 돌려요) 옮기기를 여기서 직접 한 번 불러요.
    function reveal(id) {
        AddonController.expandedId = id
        Qt.callLater(section.revealExpanded)
    }
    // 펼친 줄이 화면 밖이면 그 줄이 보이게 범주 내용을 옮겨요.
    // 줄과 범주 내용(SettingsPage의 Flickable)은 형을 밝혀 찾아요: qmllint가 pluginId·contentY를 알아보게요.
    // 막 만든 범주(앱 설정을 닫았다 열 때)나 방금 접고 편 줄은 다음 화면을 그릴 때에야 배치되므로, 재기 전에
    // 줄 안쪽부터 목록·범주·범주 묶음까지 지금 배치해요: 그러지 않으면 줄이 모두 0 자리에 있는 것으로 재요.
    function revealExpanded() {
        let row = null
        for (let i = 0; i < rows.count; ++i) {
            const item = rows.itemAt(i) as AddonRow
            if (!item) continue
            item.forceLayout()
            if (item.pluginId === AddonController.expandedId) row = item
        }
        list.forceLayout()
        section.forceLayout()
        const page = section.parent as Column
        if (page) page.forceLayout()
        let holder = section.parent
        while (holder && !(holder instanceof Flickable)) holder = holder.parent
        const flick = holder as Flickable
        if (!row || !flick) return
        const top = row.mapToItem(flick.contentItem, 0, 0).y
        const bottom = top + row.height
        if (top < flick.contentY) flick.contentY = top
        else if (bottom > flick.contentY + flick.height) flick.contentY = Math.min(top, Math.max(0, flick.contentHeight - flick.height))
    }
    Connections { target: AddonController; function onExpandedChanged() { Qt.callLater(section.revealExpanded) } }
    Connections { target: AddonController; function onToast(text) { section.showToast(text) } }
    Connections { target: AddonInstallController; function onToast(text) { section.showToast(text) } }
}
