// [0.8.3 F19 T94] specs/features/0.8.3-addon-search.md
// [0.8.0 8.9] specs/features/0.8.0-addon-code.md
// [0.8.0 6.1] specs/features/0.8.0-addon.md
/** 좌 메뉴 플러그인 쪽의 머리줄이에요(addon.html ②).
 * 입력: AddonController.jobRunning과 navigator예요.
 * 출력: 찾기·폴더 열기·다시 읽기 아이콘 단추예요.
 * 실패: 설치 작업이 도는 동안 다시 읽기는 흐려요.
 * 흐름:
 * 1. 찾기 — navigator.open으로 앱 설정의 플러그인 찾기를 열어요.
 * 2. 폴더 열기 — AddonController.openFolder로 플러그인 폴더를 파일 관리자에서 열어요.
 * 3. 다시 읽기 — AddonController.reload로 폴더를 다시 읽고 모든 플러그인을 새 엔진으로 다시 시작해요.
 */
import QtQuick
import Kgc.Ui
import Kgc.Addon

Item {
    objectName: "addonPageHeader"
    implicitHeight: Theme.frameButtonSize
    component HeaderButton: IconButton {
        width: Theme.frameButtonSize
        height: Theme.frameButtonSize
        padding: 0
        icon.width: Theme.frameIconSize
        icon.height: Theme.frameIconSize
    }
    Row {
        anchors.right: parent.right
        spacing: Theme.choiceGap
        HeaderButton {
            objectName: "addonFind"
            name: "search"
            hint: qsTranslate("Addon", "플러그인 찾기")
            onClicked: navigator.open("appSettings", "addons//find")
        }
        HeaderButton {
            objectName: "addonOpenFolder"
            name: "folder"
            hint: qsTranslate("Addon", "플러그인 폴더 열기")
            onClicked: AddonController.openFolder()
        }
        HeaderButton {
            objectName: "addonReload"
            name: "refresh"
            hint: qsTranslate("Addon", "다시 읽기")
            enabled: !AddonController.jobRunning
            onClicked: AddonController.reload()
        }
    }
}
