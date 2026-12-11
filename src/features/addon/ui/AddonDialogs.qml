// [0.8.0 6.6] specs/features/0.8.0-addon.md
/** 설치·업데이트 확인 창(⑥⑦⑧)과 지우기·되돌리기 물음이에요. 앱 설정의 플러그인 범주가 부르는 크기 0의 항목이에요.
 * 입력: AddonInstallController.preview(창의 글을 지금 언어로 만든 값)·armed와 askRemove·askRollback의 인자예요.
 * 출력: preview가 생기면 확인 창을 열어요: 이름·만든 이·출처·호환성 줄, 판정 상자(쓸 수 있음 초록, 없음 주황), 안내 줄,
 *       아래 줄은 오른쪽부터 설치/업데이트와 취소(쓸 수 없으면 닫기 하나)예요. 물음도 같은 틀(제목, 글, 오른쪽부터 확인·취소)이에요.
 * 실패: 창이 닫히면 기다리던 받기를, 범주가 사라지면(앱 설정을 닫음) 폴더를 바꾸기 전의 작업(받기·확인 중이어도)을 취소해요(받은 것은 지워져요). 시동 중이면 확인이 흐려요.
 * 흐름:
 * 1. 설치/업데이트 — AddonInstallController.confirm(시동 검사 뒤 Job이 교체해요).
 * 2. 취소·닫기·창 닫힘 — AddonInstallController.cancel이에요.
 * 3. askRemove — 지울지 물음, 지우기를 고르면 AddonInstallController.remove(id)예요.
 * 4. askRollback — 쓸 수 있는 이전 버전이면 되돌릴지 물음 → rollback(id), 쓸 수 없으면 previewRollback(id)로 ⑦ 모양 창이에요.
 */
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Kgc.Ui
import Kgc.Addon

Item {
    id: dialogs
    property string pendingId: ""
    readonly property var preview: AddonInstallController.preview
    readonly property bool pending: preview.title !== undefined
    // %1·%2를 한 번에 채워요(차례로 채우면 이름에 든 %1을 다음 값이 채워요, §8 머리).
    function fill(text, values) { return text.replace(/%([1-9])/g, (all, n) => n <= values.length ? values[n - 1] : all) }
    function askRemove(id, name) {
        pendingId = id
        removeQuestion.title = dialogs.fill(qsTranslate("Addon", "%1 플러그인을 지우시겠습니까?"), [name])
        removeQuestion.open()
    }
    function askRollback(id, name, kept, current, usable) {
        if (!usable) { AddonInstallController.previewRollback(id); return }
        pendingId = id
        rollbackQuestion.title = dialogs.fill(qsTranslate("Addon", "%1 플러그인을 %2 버전으로 되돌리시겠습니까?"), [name, kept])
        rollbackQuestion.text = dialogs.fill(qsTranslate("Addon", "버전 %1 삭제됨"), [current])
        rollbackQuestion.open()
    }
    onPendingChanged: pending ? installDialog.open() : installDialog.close()
    Component.onDestruction: AddonInstallController.cancel()   // 범주가 사라지면 교체 전의 작업을 취소해요(받기·확인 중이어도). 교체 중이면 Installer가 무시해요(§7.9 7)
    // 확인 창과 두 물음의 틀이에요: 제목, 내용, 아래 줄은 오른쪽부터 확인·취소(목업 ⑥).
    component DialogFrame: Dialog {
        parent: Overlay.overlay
        anchors.centerIn: parent
        width: Math.min(Theme.confirmDialogWidth, parent.width - Theme.panelInset)
        modal: true
        closePolicy: Popup.CloseOnEscape
        padding: Theme.panelInset
        background: Rectangle { color: Theme.surface; radius: Theme.radiusLarge; border.color: Theme.line }
    }
    component TitleText: Text {
        textFormat: Text.PlainText
        color: Theme.ink
        font.family: Theme.fontFamily
        font.pixelSize: Theme.titleSize
        font.bold: true
        padding: Theme.panelInset
        wrapMode: Text.Wrap
    }
    component ButtonRow: Row {
        layoutDirection: Qt.RightToLeft
        spacing: Theme.inset
        padding: Theme.panelInset
    }
    component Question: DialogFrame {
        id: question
        property string text
        property string confirmText: ""
        property bool danger: false
        property string confirmName: ""
        property string cancelName: ""
        signal confirmed()
        header: TitleText { text: question.title }
        contentItem: Text {
            text: question.text
            textFormat: Text.PlainText
            color: Theme.inkMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize
            wrapMode: Text.Wrap
        }
        footer: ButtonRow {
            ActionButton {
                objectName: question.confirmName
                kind: question.danger ? "danger" : "primary"
                text: question.confirmText
                onClicked: { question.close(); question.confirmed() }
            }
            ActionButton {
                objectName: question.cancelName
                kind: "secondary"
                text: qsTranslate("Addon", "취소")
                onClicked: question.close()
            }
        }
    }
    DialogFrame {
        id: installDialog
        objectName: "addonInstallDialog"
        header: TitleText { text: dialogs.preview.title ?? "" }
        contentItem: GridLayout {
            columns: 2
            columnSpacing: Theme.inset
            rowSpacing: Theme.valueLabelGap
            component KeyText: Text {
                Layout.preferredWidth: Theme.addonLabelWidth
                color: Theme.inkMuted
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize
            }
            component ValueText: Text {
                Layout.fillWidth: true
                wrapMode: Text.Wrap
                textFormat: Text.PlainText
                color: Theme.ink
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize
            }
            KeyText { text: qsTranslate("Addon", "이름") }
            ValueText { objectName: "addonDialogName"; text: dialogs.preview.name ?? "" }
            KeyText { visible: author.visible; text: qsTranslate("Addon", "만든 이") }
            ValueText { id: author; objectName: "addonDialogAuthor"; visible: text !== ""; text: dialogs.preview.author ?? "" }
            KeyText { text: qsTranslate("Addon", "출처") }
            ValueText { objectName: "addonDialogSource"; text: dialogs.preview.source ?? "" }
            KeyText { text: qsTranslate("Addon", "호환성") }
            ValueText { objectName: "addonDialogCompat"; text: dialogs.preview.compat ?? "" }
            Rectangle {
                objectName: "addonDialogVerdict"
                Layout.columnSpan: 2
                Layout.fillWidth: true
                implicitHeight: verdict.implicitHeight + Theme.inset * 2
                radius: Theme.radiusSmall
                color: dialogs.preview.verdictOk ? Theme.okSoft : Theme.warnSoft
                Text {
                    id: verdict
                    x: Theme.inset
                    y: Theme.inset
                    width: parent.width - Theme.inset * 2
                    wrapMode: Text.Wrap
                    textFormat: Text.PlainText
                    text: dialogs.preview.verdict ?? ""
                    color: dialogs.preview.verdictOk ? Theme.ok : Theme.warn
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize
                }
            }
            ValueText {
                objectName: "addonDialogNote"
                Layout.columnSpan: 2
                visible: text !== ""
                text: dialogs.preview.note ?? ""
                color: Theme.inkMuted
            }
        }
        footer: ButtonRow {
            // 흐린 확인은 마우스 올림을 받지 못해 감싼 항목에서 풍선을 보여요.
            Item {
                visible: (dialogs.preview.confirm ?? "") !== ""
                implicitWidth: confirm.implicitWidth
                implicitHeight: confirm.implicitHeight
                ActionButton {
                    id: confirm
                    objectName: "addonDialogConfirm"
                    anchors.fill: parent
                    enabled: !AddonInstallController.armed
                    kind: "primary"
                    text: dialogs.preview.confirm ?? ""
                    onClicked: AddonInstallController.confirm()
                }
                HoverHandler { id: confirmHover }
                HintTip { text: qsTranslate("Addon", "시동 중 사용 불가"); visible: confirmHover.hovered && !confirm.enabled }
            }
            ActionButton {
                objectName: "addonDialogCancel"
                kind: "secondary"
                text: dialogs.preview.dismiss ?? ""
                onClicked: AddonInstallController.cancel()
            }
        }
        onClosed: if (dialogs.pending) AddonInstallController.cancel()
    }
    Question {
        id: removeQuestion
        objectName: "addonRemoveDialog"
        danger: true
        text: qsTranslate("Addon", "폴더, 보관된 이전 버전, 설정, 문제 기록 삭제됨")
        confirmText: qsTranslate("Addon", "지우기")
        confirmName: "addonRemoveConfirm"
        cancelName: "addonRemoveCancel"
        onConfirmed: AddonInstallController.remove(dialogs.pendingId)
    }
    Question {
        id: rollbackQuestion
        objectName: "addonRollbackDialog"
        confirmText: qsTranslate("Addon", "이전 버전으로 되돌리기", "confirm")
        confirmName: "addonRollbackConfirm"
        cancelName: "addonRollbackCancel"
        onConfirmed: AddonInstallController.rollback(dialogs.pendingId)
    }
}
