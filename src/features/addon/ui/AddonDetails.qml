// [0.8.0 8.10] specs/features/0.8.0-addon-code.md
// [0.8.0 6.4] specs/features/0.8.0-addon.md
/** 플러그인 줄 아래에 펼치는 자세히예요(addon.html ⑤의 '탐색 패턴').
 * 입력: pluginId·canCopy·showRollback·canRollback·blockedHint와 AddonController.details·problems예요(expandedId의 것).
 * 출력: 설명, 출처, 폴더, 이유, 호환성, 문제(시각·파일:줄·글, 이번 것은 빨강·그 전 것은 흐림, 없으면 "문제 없음"), 이전 버전과
 *       이전 버전으로 되돌리기·문제 복사·문제 지우기 단추예요. 값이 빈 줄은 보이지 않아요.
 * 실패: 문제가 없으면 복사·지우기가 흐려요.
 * 흐름:
 * 1. 문제 복사 — AddonController.copyProblems(id)가 클립보드에 쓰고 토스트 "문제 복사 완료"를 내요.
 * 2. 문제 지우기 — AddonController.clearProblems(id)예요.
 * 3. 이전 버전으로 되돌리기 — rollbackRequested(보관 버전, 지금 버전, 이 앱에서 쓸 수 있음)를 내요.
 */
import QtQuick
import QtQuick.Layouts
import Kgc.Ui
import Kgc.Addon

Rectangle {
    id: details
    property string pluginId: ""
    property bool canCopy: false
    property bool showRollback: false
    property bool canRollback: false
    property string blockedHint: ""
    readonly property var info: AddonController.details
    signal rollbackRequested(string kept, string current, bool usable)
    objectName: "addonDetails_" + pluginId
    implicitHeight: grid.implicitHeight + Theme.inset * 2
    // 막 펼친 자세히의 표(GridLayout)와 문제 줄 묶음(Column)은 다음 화면을 그릴 때에야 배치돼, 그 전에 잰 높이는 앞의 것이에요.
    // 줄을 보이게 옮기기 전에(AddonRow.forceLayout) 둘을 지금 배치해 자세히의 높이를 맞춰요. 두 번 도는 까닭: 첫 배치가 칸 폭을
    // 정하면 줄바꿈하는 글(폴더·문제 줄)의 높이가 바뀌므로, 그 높이로 한 번 더 배치해야 표의 높이가 맞아요.
    function forceLayout() {
        for (let pass = 0; pass < 2; ++pass) {
            (problemRows.parent as Column).forceLayout()
            grid.ensurePolished()
        }
    }
    color: Theme.surfaceAlt
    // 줄(AddonRow)의 아래 두 모서리와 같은 둥글기라 줄의 둥근 테두리 밖으로 바탕이 나가지 않아요.
    bottomLeftRadius: Theme.radiusMedium
    bottomRightRadius: Theme.radiusMedium
    Rectangle { width: parent.width; height: Theme.lineWidth; color: Theme.line }
    GridLayout {
        id: grid
        x: Theme.addonDetailIndent
        y: Theme.inset
        width: parent.width - x - Theme.inset
        columns: 2
        columnSpacing: Theme.inset
        rowSpacing: Theme.valueLabelGap
        component KeyText: Text {
            Layout.preferredWidth: Theme.addonLabelWidth
            Layout.alignment: Qt.AlignTop
            color: Theme.inkMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize
        }
        // 값은 플러그인이 준 글(설명·이유·출처·폴더)이라 글자 그대로 보여요(§8 머리).
        component ValueText: Text {
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            textFormat: Text.PlainText
            color: Theme.ink
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize
        }
        KeyText { visible: description.visible; text: qsTranslate("Addon", "설명") }
        ValueText { id: description; objectName: "addonDetailDescription"; visible: text !== ""; text: details.info.description ?? "" }
        KeyText { visible: source.visible; text: qsTranslate("Addon", "출처") }
        ValueText { id: source; objectName: "addonDetailSource"; visible: text !== ""; text: details.info.sourceText ?? "" }
        KeyText { text: qsTranslate("Addon", "폴더") }
        ValueText { objectName: "addonDetailFolder"; text: details.info.folder ?? ""; wrapMode: Text.WrapAnywhere }
        KeyText { visible: reason.visible; text: qsTranslate("Addon", "이유") }
        ValueText { id: reason; objectName: "addonDetailReason"; visible: text !== ""; text: details.info.reasonText ?? "" }
        KeyText { visible: compat.visible; text: qsTranslate("Addon", "호환성") }
        ValueText { id: compat; objectName: "addonDetailCompat"; visible: text !== ""; text: details.info.compatibilityText ?? "" }
        KeyText { text: qsTranslate("Addon", "문제") }
        Column {
            objectName: "addonDetailProblems"
            Layout.fillWidth: true
            Repeater {
                id: problemRows
                // 문제 목록은 펼친 플러그인 하나의 것이고 모든 줄이 함께 써요. 보이는 자세히만 문제 줄을 지어, 접힌 줄들이
                // 문제가 바뀔 때마다(모델을 새로 읽을 때마다) 보이지 않는 줄을 다시 짓지 않게 해요.
                model: details.visible ? AddonController.problems : null
                // 이번에 불러온 뒤의 문제는 빨강, 그 전 것(앞 실행·앞 불러오기)은 흐린 글이에요.
                delegate: Text {
                    required property int index
                    required property string line
                    required property bool sinceLoad
                    objectName: "addonProblem_" + index
                    width: parent.width
                    wrapMode: Text.WrapAnywhere
                    textFormat: Text.PlainText
                    text: line
                    color: sinceLoad ? Theme.danger : Theme.inkMuted
                    font.family: Theme.monoFamily
                    font.pixelSize: Theme.captionSize
                }
            }
            Text {
                objectName: "addonNoProblems"
                visible: problemRows.count === 0
                text: qsTranslate("Addon", "문제 없음")
                color: Theme.inkMuted
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize
            }
        }
        KeyText { visible: previous.visible; text: qsTranslate("Addon", "이전 버전") }
        ValueText { id: previous; objectName: "addonDetailPrevious"; visible: text !== ""; text: details.info.previousText ?? "" }
        Item { Layout.preferredWidth: Theme.addonLabelWidth; implicitHeight: buttons.implicitHeight }
        Row {
            id: buttons
            spacing: Theme.inset
            Item {
                visible: details.showRollback
                implicitWidth: rollback.implicitWidth
                implicitHeight: rollback.implicitHeight
                ActionButton {
                    id: rollback
                    objectName: "addonRollback"
                    anchors.fill: parent
                    enabled: details.canRollback
                    kind: "secondary"
                    text: qsTranslate("Addon", "이전 버전으로 되돌리기")
                    onClicked: details.rollbackRequested(details.info.previousVersion, details.info.version, details.info.previousUsable)
                }
                HoverHandler { id: rollbackHover }
                HintTip { text: details.blockedHint; visible: rollbackHover.hovered && !rollback.enabled && text !== "" }
            }
            ActionButton {
                objectName: "addonCopyProblems"
                enabled: details.canCopy
                kind: "secondary"
                text: qsTranslate("Addon", "문제 복사")
                onClicked: AddonController.copyProblems(details.pluginId)
            }
            ActionButton {
                objectName: "addonClearProblems"
                enabled: details.canCopy
                kind: "secondary"
                text: qsTranslate("Addon", "문제 지우기")
                onClicked: AddonController.clearProblems(details.pluginId)
            }
        }
    }
}
