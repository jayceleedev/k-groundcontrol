// [0.8.3 F13 F15 F16 F17 F21 T89 T95] specs/features/0.8.3-addon-search.md
// [0.8.0 8.10 8.13] specs/features/0.8.0-addon-code.md
// [0.8.0 6.4] specs/features/0.8.0-addon.md
/** 앱 설정 → 플러그인 범주에서 설치된 플러그인과 등록 목록을 오갈 수 있게 해요.
 * 입력: AddonController의 설치 목록, AddonSearchController의 등록 목록, AddonInstallController의 작업 상태예요.
 * 출력: 전환, 공통 작업 상태와 알림, 설치됨 또는 찾기 화면, 설치와 관리의 확인 창이에요.
 * 실패: 목록 받기 오류는 찾기에, 설치와 업데이트 오류는 전환 아래에, 그 밖의 관리 오류는 토스트에 보여요.
 * 흐름:
 * 1. 전환이나 "addons//find" — showFind가 AddonSearchController.open을 부르고 검색 칸에 초점을 옮겨요.
 * 2. 설치나 업데이트 시작, 또는 새 오류 — showTop이 전환과 작업 상태가 보이게 옮겨요.
 * 3. "addons/<id>" — reveal이 설치됨으로 돌아가 플러그인 자세히를 펼쳐 그 줄을 보여요.
 * 4. 폴더 열기 — AddonController.openFolder, 지우기와 되돌리기 — AddonDialogs의 물음 창이에요.
 */
import QtQuick
import QtQuick.Controls
import Kgc.Ui
import Kgc.Addon

Section {
    id: section
    objectName: "addonSettings"
    category: "addons"
    property bool finding: false
    readonly property Flickable scrollArea: {
        let holder = section.parent
        while (holder && !(holder instanceof Flickable)) holder = holder.parent
        return holder as Flickable
    }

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
    PillGroup {
        objectName: "addonViewSwitch"
        model: [qsTranslate("Addon", "설치됨"), qsTranslate("Addon", "찾기")]
        Binding on currentIndex { value: section.finding ? 1 : 0 }
        Binding on highlightedIndex { value: currentIndex }
        onActivated: index => {
            if (index === 1) section.showFind()
            else {
                section.finding = false
                section.showTop()
            }
        }
    }
    AddonInstallStatus {
        width: section.width
        onFetchStarted: section.showTop()
    }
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
    Column {
        id: installedView
        objectName: "addonInstalledView"
        visible: !section.finding
        width: section.width
        spacing: Theme.inset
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
    }
    AddonFindView {
        id: findView
        visible: section.finding
        width: section.width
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
    function reveal(id: string) {
        section.finding = false
        AddonController.expandedId = id
        Qt.callLater(section.revealExpanded)
    }
    // 펼친 줄이 화면 밖이면 그 줄이 보이게 범주 내용을 옮겨요.
    // 줄과 범주 내용(SettingsPage의 Flickable)은 형을 밝혀 찾아요: qmllint가 pluginId·contentY를 알아보게요.
    // 막 만든 범주(앱 설정을 닫았다 열 때)나 방금 접고 편 줄은 다음 화면을 그릴 때에야 배치되므로, 재기 전에
    // 줄 안쪽부터 목록·범주·범주 묶음까지 지금 배치해요: 그러지 않으면 줄이 모두 0 자리에 있는 것으로 재요.
    function revealExpanded() {
        if (section.finding || !section.visible || !section.scrollArea) return
        let row = null
        for (let i = 0; i < rows.count; ++i) {
            const item = rows.itemAt(i) as AddonRow
            if (!item) continue
            item.forceLayout()
            if (item.pluginId === AddonController.expandedId) row = item
        }
        list.forceLayout()
        installedView.forceLayout()
        section.forceLayout()
        const page = section.parent as Column
        if (page) page.forceLayout()
        const flick = section.scrollArea
        if (!row) return
        const top = row.mapToItem(flick.contentItem, 0, 0).y
        const bottom = top + row.height
        if (top < flick.contentY) flick.contentY = top
        else if (bottom > flick.contentY + flick.height) flick.contentY = Math.min(top, Math.max(0, flick.contentHeight - flick.height))
    }
    /** 찾기 화면에서 바로 검색을 시작할 수 있게 해요.
     * 입력: 없어요.
     * 출력: 찾기 화면을 위에서 보여 주고 검색 칸에 초점을 줘요.
     * 실패: 목록 받기가 실패해도 찾기 화면을 유지해요.
     * 흐름:
     * 1. AddonSearchController.open — 이번 실행에서 아직 받지 않았으면 목록을 받아요.
     * 2. showTop과 searchField.forceActiveFocus — 검색 칸을 바로 쓸 수 있게 해요.
     */
    function showFind() {
        section.finding = true
        AddonSearchController.open()
        section.showTop()
        findView.searchField.forceActiveFocus()
    }

    /** 전환과 작업 상태가 스크롤 위에 가려지지 않게 해요.
     * 입력: 범주를 감싼 스크롤 영역이에요.
     * 출력: 범주 첫머리를 보여요.
     * 실패: 범주가 보이지 않으면 다른 범주의 스크롤은 건드리지 않아요.
     */
    function showTop() {
        if (!section.visible || !section.scrollArea) return
        section.scrollArea.cancelFlick()
        section.scrollArea.contentY = section.scrollArea.originY
    }

    // 범주나 화면을 바꿀 때는 검색 글을 이어 쓰고, 앱 설정이 닫힐 때만 비워요.
    Component.onDestruction: AddonSearchController.query = ""
    Connections { target: AddonController; function onExpandedChanged() { Qt.callLater(section.revealExpanded) } }
    Connections { target: AddonController; function onToast(text) { section.showToast(text) } }
    Connections {
        target: AddonInstallController
        function onToast(text) { section.showToast(text) }
        function onErrorTextChanged() {
            if (AddonInstallController.errorText !== "") section.showTop()
        }
    }
}
