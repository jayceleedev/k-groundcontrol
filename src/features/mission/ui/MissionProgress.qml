// [0.7.0 6.13 6.15] specs/features/0.7.0-mission-code.md
// [0.7.0 6.3-16 6.5-4 6.6-5 T38] specs/features/0.7.0-mission.md
/** 상단바의 미션 진행 글이에요(상단바 id mission.progress, 순서 11, 묶음 5).
 * 입력: MissionController.progressText예요.
 * 출력: 시동이 걸렸고 현재 줄이 기체의 전체 안이면 "WP n / 전체", 아니면 "WP —"를 상단바 글자 표시와 같은 모양으로 보여요.
 * 실패: 없어요. 누를 수 없어요.
 */
import QtQuick
import Kgc.Ui
import Kgc.Mission

Text {
    objectName: "topbar_mission.progress"
    text: { const language = translator.language; return MissionController.progressText }
    color: Theme.ink
    font.family: Theme.fontFamily
    font.pixelSize: Theme.fontSize
    height: Theme.controlHeight
    verticalAlignment: Text.AlignVCenter
}
