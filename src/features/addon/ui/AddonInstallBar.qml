// [0.8.0 6.6] specs/features/0.8.0-addon.md
/** 앱 설정 → 플러그인 맨 위의 GitHub 설치 줄이에요(addon.html ⑤).
 * 입력: AddonController.appApiVersion·pluginsEnabled·pluginsLocked·jobRunning, AddonInstallController.armed·job·errorText예요.
 * 출력: "GitHub 주소" 이름표, 주소 칸, 설치 단추, 안내 글, 오류 글, 도는 작업의 JobView예요.
 * 실패: 주소가 비었거나 시동 중이거나 --no-plugins이거나 작업이 돌면 설치는 흐리고, 앞 둘은 풍선으로 까닭을 보여요.
 * 흐름:
 * 1. 설치(또는 주소 칸에서 Enter) — AddonInstallController.fetch(주소)가 받고 검사한 뒤 ⑥·⑦ 창을 열어요.
 */
import QtQuick
import QtQuick.Layouts
import Kgc.Ui
import Kgc.Addon

Column {
    id: bar
    spacing: Theme.valueLabelGap
    readonly property bool canInstall: address.text.trim() !== "" && AddonController.pluginsEnabled
        && !AddonInstallController.armed && !AddonController.jobRunning
    readonly property string blockedHint: !AddonController.pluginsEnabled
        ? (AddonController.pluginsLocked ? qsTranslate("Addon", "다른 K-GroundControl에서 플러그인 사용 중") : qsTranslate("Addon", "플러그인 없이 시작됨"))
        : AddonInstallController.armed ? qsTranslate("Addon", "시동 중 사용 불가") : ""
    RowLayout {
        width: bar.width
        spacing: Theme.inset
        Text {
            Layout.preferredWidth: Theme.addonLabelWidth
            text: qsTranslate("Addon", "GitHub 주소")
            color: Theme.inkMuted
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize
        }
        TextBox {
            id: address
            objectName: "addonInstallAddress"
            Layout.fillWidth: true
            placeholderText: qsTranslate("Addon", "https://github.com/owner/repository")
            onAccepted: if (bar.canInstall) AddonInstallController.fetch(text.trim())
        }
        Item {
            implicitWidth: install.implicitWidth
            implicitHeight: install.implicitHeight
            ActionButton {
                id: install
                objectName: "addonInstallButton"
                anchors.fill: parent
                enabled: bar.canInstall
                kind: "primary"
                text: qsTranslate("Addon", "설치")
                onClicked: AddonInstallController.fetch(address.text.trim())
            }
            HoverHandler { id: installHover }
            HintTip { text: bar.blockedHint; visible: installHover.hovered && !install.enabled && text !== "" }
        }
    }
    Text {
        objectName: "addonInstallHint"
        x: Theme.addonLabelWidth + Theme.inset
        width: bar.width - x
        wrapMode: Text.Wrap
        text: qsTranslate("Addon", "최신 릴리스, 없으면 기본 가지 자동 받기. 이 앱의 플러그인 API: %1").arg(AddonController.appApiVersion)
        color: Theme.inkMuted
        font.family: Theme.fontFamily
        font.pixelSize: Theme.captionSize
    }
    Text {
        objectName: "addonInstallError"
        x: Theme.addonLabelWidth + Theme.inset
        width: bar.width - x
        visible: text !== ""
        wrapMode: Text.Wrap
        textFormat: Text.PlainText
        text: AddonInstallController.errorText
        color: Theme.danger
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSize
    }
    JobView {
        objectName: "addonInstallJob"
        x: Theme.addonLabelWidth + Theme.inset
        width: bar.width - x
        visible: job !== null
        job: AddonInstallController.job
    }
}
