// [0.8.3 F18 T89] specs/features/0.8.3-addon-search.md
/** 등록된 플러그인을 찾아 설치할 수 있게 해요.
 * 입력: AddonSearchController의 query·results와 목록 받기 상태예요.
 * 출력: 검색 칸과 목록, 받는 중 표시, 빈 상자와 주소 설치 줄이에요.
 * 실패: 아직 목록이 없으면 까닭과 다시 시도를 보여요. 앞서 받은 목록이 있으면 남겨 두고 실패를 알려요.
 * 흐름:
 * 1. 검색 칸 편집 — AddonSearchController.query를 바꿔 받은 목록을 걸러요.
 * 2. 새로 고침이나 다시 시도 — AddonSearchController.refresh로 목록을 다시 받아요.
 * 3. 결과 줄과 주소 줄 — AddonSearchRow와 AddonInstallBar에서 설치를 시작해요.
 */
import QtQuick
import QtQuick.Layouts
import Kgc.Ui
import Kgc.Addon

Column {
    id: view
    objectName: "addonFindView"
    property alias searchField: search
    spacing: Theme.inset
    readonly property bool loaded: AddonSearchController.loaded
    readonly property bool firstFailure: !loaded && AddonSearchController.failed
    readonly property string failureText: qsTranslate("Addon", "플러그인 목록 받기 실패")
    readonly property string failureReason: AddonSearchController.failureReason

    RowLayout {
        width: view.width
        spacing: Theme.inset
        TextBox {
            id: search
            objectName: "addonSearchField"
            Layout.fillWidth: true
            placeholderText: qsTranslate("Addon", "이름, 설명, 만든 이")
            Accessible.name: placeholderText
            text: AddonSearchController.query
            onTextEdited: AddonSearchController.query = text
        }
        IconButton {
            objectName: "addonSearchRefresh"
            name: "refresh"
            hint: qsTranslate("Addon", "목록 새로 고침")
            enabled: !AddonSearchController.loading
            onClicked: AddonSearchController.refresh()
        }
    }
    Text {
        id: retainedError
        objectName: "addonSearchError"
        width: view.width
        visible: view.loaded && AddonSearchController.failed
        text: view.failureReason === "" ? view.failureText : view.failureText + ". " + view.failureReason
        textFormat: Text.PlainText
        elide: Text.ElideRight
        color: Theme.danger
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSize
        HoverHandler { id: errorHover }
        HintTip { text: retainedError.text; visible: errorHover.hovered && retainedError.truncated }
    }
    Row {
        objectName: "addonSearchLoading"
        visible: !view.loaded && AddonSearchController.loading
        spacing: Theme.inset
        BusySpinner { anchors.verticalCenter: parent.verticalCenter }
        Text {
            anchors.verticalCenter: parent.verticalCenter
            text: qsTranslate("Addon", "플러그인 목록 받는 중")
            color: Theme.inkMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize
        }
    }
    Column {
        objectName: "addonSearchList"
        width: view.width
        visible: searchRows.count > 0
        spacing: Theme.inset
        Repeater {
            id: searchRows
            model: AddonSearchController.results
            delegate: AddonSearchRow {
                width: view.width
                installAllowed: installBar.installAllowed
                blockedHint: installBar.blockedHint
            }
        }
    }
    EmptyState {
        objectName: "addonSearchEmpty"
        width: view.width
        visible: view.firstFailure || (view.loaded && searchRows.count === 0)
        title: view.firstFailure ? view.failureText : AddonSearchController.empty
            ? qsTranslate("Addon", "등록된 플러그인 없음") : qsTranslate("Addon", "검색 결과 없음")
        detail: view.firstFailure ? view.failureReason : ""
    }
    ActionButton {
        objectName: "addonSearchRetry"
        visible: view.firstFailure
        kind: "secondary"
        text: qsTranslate("Addon", "다시 시도")
        onClicked: AddonSearchController.refresh()
    }
    Rectangle {
        width: view.width
        height: Theme.lineWidth
        color: Theme.line
    }
    Text {
        width: view.width
        text: qsTranslate("Addon", "목록에 없는 플러그인 설치")
        wrapMode: Text.Wrap
        color: Theme.inkMuted
        font.family: Theme.fontFamily
        font.pixelSize: Theme.captionSize
    }
    AddonInstallBar { id: installBar; width: view.width }
}
