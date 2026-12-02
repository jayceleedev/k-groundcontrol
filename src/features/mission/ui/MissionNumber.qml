// [0.7.0 6.11] specs/features/0.7.0-mission-code.md
// [0.7.0 6.1-31 6.5-27 6.5-28 T19] specs/features/0.7.0-mission.md
/** 고른 줄의 값을 고치는 숫자 칸이에요. NumberBox에 어느 줄의 값인지를 붙여, 다른 줄을 눌러도 적던 값은 자기 줄에 들어가요.
 * 입력: row(고른 줄 id), source(모델의 값), NumberBox의 from·to·decimals·unit이에요. value에는 바인딩하지 않아요.
 * 출력: Enter나 초점을 잃을 때 보이는 자리수(decimals)로 맞춘 값이 채운 값과 다르면 edited(초점을 얻은 때의 줄 id, 값)를 내요.
 * 실패: 범위 밖이거나 숫자가 아닌 글은 내지 않고, 초점이 떠나면 모델의 값으로 돌아가요. Esc는 적던 글을 버리고 키를 지도로 돌려요.
 * 흐름:
 * 1. 초점을 얻음 — 그때의 줄 id와 채운 값을 기억해요.
 * 2. NumberBox.valueModified — 보이는 값이 채운 값과 다르면 edited(rowId, 값)로 부른 쪽이 편집기 함수를 불러요.
 * 3. 초점을 잃음 — 다음 차례에 모델의 값으로 다시 채워요.
 */
import QtQuick
import Kgc.Ui
import Kgc.Mission

NumberBox {
    id: box
    property int row: 0                         // 고른 줄 id
    property real source: Number.NaN            // 모델의 값
    property int rowId: 0                       // 초점을 얻은 때의 줄, 0 = 버림
    property real filled: Number.NaN            // 칸에 채운 값
    signal edited(int rowId, real value)
    // NumberBox의 글은 value가 바뀔 때만 따라가므로 NaN을 먼저 넣는다(FlyTakeoff와 같은 방식).
    function refill() { filled = source; value = Number.NaN; value = source }
    function refillWhenIdle() { if (!activeFocus) refill() }
    onActiveFocusChanged: { if (activeFocus) { rowId = row; filled = source } else Qt.callLater(refillWhenIdle) }
    onRowChanged: refill()
    onSourceChanged: refillWhenIdle()
    Component.onCompleted: refill()
    onValueModified: (next) => {
        const shown = Number(next.toFixed(decimals))
        if (rowId === 0 || shown === Number(filled.toFixed(decimals))) return
        filled = shown
        edited(rowId, shown)
    }
    Keys.onEscapePressed: { rowId = 0; refill(); MissionEditController.takeKeys() }
}
