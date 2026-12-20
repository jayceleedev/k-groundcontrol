// [0.8.3 F18 T93 B23] specs/features/0.8.3-addon-search.md
// [0.8.0 6.6] specs/features/0.8.0-addon.md
/** 찾기 맨 아래에서 등록 목록에 없는 플러그인도 주소로 설치할 수 있게 해요.
 * 입력: AddonController.appApiVersion·pluginsEnabled·pluginsLocked·jobRunning과 AddonInstallController.armed예요.
 * 출력: "GitHub 주소" 이름표, 주소 칸, 설치 단추와 안내 글이에요. 결과 줄도 installAllowed와 blockedHint를 써요.
 * 실패: 주소가 비거나 작업을 시작할 수 없으면 설치 단추를 흐리게 보여요. 시동과 플러그인 사용 제한은 풍선으로 알려요.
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
    readonly property bool installAllowed: AddonController.pluginsEnabled
        && !AddonInstallController.armed && !AddonController.jobRunning
    readonly property bool canInstall: installAllowed && address.text.trim() !== ""
    readonly property string blockedHint: !AddonController.pluginsEnabled
        ? (AddonController.pluginsLocked ? qsTranslate("Addon", "다른 K-GroundControl에서 플러그인 사용 중") : qsTranslate("Addon", "플러그인 없이 시작됨"))
        : AddonInstallController.armed ? qsTranslate("Addon", "시동 중 사용 불가") : ""
    RowLayout {
        width: bar.width
        spacing: Theme.inset
        Text {
            id: addressLabel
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
            Accessible.name: addressLabel.text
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
}
