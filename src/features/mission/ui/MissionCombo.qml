// [0.7.0 6.11 6.15] specs/features/0.7.0-mission-code.md
// [0.7.0 6.1-34 6.1-49 6.5-42 T18] specs/features/0.7.0-mission.md
/** 미션 탭의 내림 목록이에요. 모델이 바뀌어도(언어·종류) 고른 자리를 다시 묶고, 고른 뒤에는 키를 지도로 돌려요.
 * 입력: ComboField의 model·textRole과 choice(컨트롤러가 정한 지금 자리)예요.
 * 출력: 사용자가 고르면 chosen(자리)을 내요. 거부되면 choice가 바뀌지 않아 고른 자리가 되돌아가요.
 * 실패: 목록이 비면 고를 것이 없어요.
 * 흐름:
 * 1. activated — 자리를 choice에 다시 묶고 takeKeys로 키를 지도에 돌려요.
 * 2. chosen — 부른 쪽이 컨트롤러 함수를 불러요(줄 목록이 다시 만들어지면 이 부품이 사라지므로 마지막이에요).
 */
import QtQuick
import Kgc.Ui
import Kgc.Mission

ComboField {
    id: combo
    property int choice: -1
    signal chosen(int index)
    function rebind() { combo.currentIndex = Qt.binding(() => combo.choice) }
    currentIndex: choice
    onModelChanged: Qt.callLater(combo.rebind)
    onActivated: (index) => { combo.rebind(); MissionEditController.takeKeys(); combo.chosen(index) }   // 줄 목록이 다시 만들어지면 이 부품이 사라지므로 chosen을 마지막에 내요.
    Connections { target: combo.popup; function onClosed() { MissionEditController.takeKeys() } }
}
