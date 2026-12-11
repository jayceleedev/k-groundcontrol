// [0.8.0 8.9] specs/features/0.8.0-addon-code.md
// [0.8.0 6.1] specs/features/0.8.0-addon.md
/** 좌 메뉴 플러그인 쪽의 머리줄이에요(addon.html ②).
 * 입력: AddonController.jobRunning이에요.
 * 출력: "폴더에 있는 플러그인"(잘리면 마우스를 올릴 때 온 글)과 폴더 열기·다시 읽기 아이콘 단추예요.
 * 실패: 설치 작업이 도는 동안 다시 읽기는 흐려요.
 * 흐름:
 * 1. 폴더 열기 — AddonController.openFolder로 플러그인 폴더를 파일 관리자에서 열어요.
 * 2. 다시 읽기 — AddonController.reload로 폴더를 다시 읽고 모든 플러그인을 새 엔진으로 다시 시작해요.
 */
import QtQuick
import Kgc.Ui
import Kgc.Addon

Item {
    id: header
    objectName: "addonPageHeader"
    implicitHeight: Theme.frameButtonSize
    Text {
        id: title
        objectName: "addonPageTitle"
        anchors.left: parent.left
        anchors.right: tools.left
        anchors.rightMargin: Theme.choiceGap
        anchors.verticalCenter: parent.verticalCenter
        elide: Text.ElideRight
        text: qsTranslate("Addon", "폴더에 있는 플러그인")
        color: Theme.inkMuted
        font.family: Theme.fontFamily
        font.pixelSize: Theme.captionSize
        // 좁은 메뉴에서 글이 잘리면 마우스를 올릴 때 온 글을 보여요.
        HoverHandler { id: titleHover }
        HintTip { text: title.text; visible: titleHover.hovered && title.truncated }
    }
    Row {
        id: tools
        anchors.right: parent.right
        spacing: Theme.choiceGap
        IconButton {
            objectName: "addonOpenFolder"
            width: Theme.frameButtonSize
            height: Theme.frameButtonSize
            padding: 0
            icon.width: Theme.frameIconSize
            icon.height: Theme.frameIconSize
            name: "folder"
            hint: qsTranslate("Addon", "플러그인 폴더 열기")
            onClicked: AddonController.openFolder()
        }
        IconButton {
            objectName: "addonReload"
            width: Theme.frameButtonSize
            height: Theme.frameButtonSize
            padding: 0
            icon.width: Theme.frameIconSize
            icon.height: Theme.frameIconSize
            name: "refresh"
            hint: qsTranslate("Addon", "다시 읽기")
            enabled: !AddonController.jobRunning
            onClicked: AddonController.reload()
        }
    }
}
