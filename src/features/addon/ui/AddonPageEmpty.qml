// [0.8.0 6.1] specs/features/0.8.0-addon.md
/** 좌 메뉴 플러그인 쪽에 항목이 없을 때의 안내예요.
 * 입력: AddonController.pluginsEnabled·pluginsLocked예요(--no-plugins거나 다른 앱이 기록 폴더 잠금을 쥐면 pluginsEnabled가 거짓, 뒤의 것이면 pluginsLocked도 참).
 * 출력: 폴더가 비었으면 "플러그인 없음"과 설명, 그 아래 폴더 열기 단추예요. --no-plugins로 시작했으면 "플러그인 없이 시작됨"과 설명만,
 *       같은 데이터 폴더의 다른 K-GroundControl이 잠금을 쥐었으면 "다른 K-GroundControl에서 플러그인 사용 중"과 설명만(둘 다 단추 없음)이에요.
 * 실패: 없어요.
 * 흐름:
 * 1. 폴더 열기 — AddonController.openFolder로 플러그인 폴더를 열어요.
 */
import QtQuick
import Kgc.Ui
import Kgc.Addon

Column {
    id: empty
    objectName: "addonPageEmpty"
    spacing: Theme.inset
    EmptyState {
        width: parent.width
        title: AddonController.pluginsEnabled ? qsTranslate("Addon", "플러그인 없음")
            : AddonController.pluginsLocked ? qsTranslate("Addon", "다른 K-GroundControl에서 플러그인 사용 중")
            : qsTranslate("Addon", "플러그인 없이 시작됨")
        detail: AddonController.pluginsEnabled ? qsTranslate("Addon", "플러그인 폴더에 개별 플러그인 폴더를 넣은 뒤 다시 읽기")
            : AddonController.pluginsLocked ? qsTranslate("Addon", "다른 K-GroundControl 종료 후 재시작하면 플러그인 불러오기 가능")
            : qsTranslate("Addon", "--no-plugins 없이 재시작하면 플러그인 불러오기 가능")
    }
    ActionButton {
        objectName: "addonEmptyOpenFolder"
        visible: AddonController.pluginsEnabled
        width: parent.width
        kind: "secondary"
        text: qsTranslate("Addon", "폴더 열기")
        icon.source: "qrc:/kgc/icons/folder.svg"
        onClicked: AddonController.openFolder()
    }
}
