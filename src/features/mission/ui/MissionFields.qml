// [0.7.0 6.11 6.12 T37] specs/features/0.7.0-mission-code.md
// [0.7.0 6.3-13 6.3-14 6.5-31 T37] specs/features/0.7.0-mission.md
// [0.7.0 6.12 6.14] specs/features/0.7.0-mission-code.md
// [0.7.0 6.1-31 6.1-32 6.5-26 6.5-27 6.5-28 6.5-29 6.5-30 T19 T20] specs/features/0.7.0-mission.md
/** 미션 탭에서 고른 줄의 입력란이에요(편집 중이거나 "길게 눌러 여기부터"가 보일 때 보여요).
 * 입력: MissionEditController의 fieldKind·fieldTitle·altitudeShown·altitude·altitudeFrom·altitudeTo·altitudeWarning·
 *       holdShown·hold·holdTo·canApplyAltitude·detailText·selectedId·editing과 MissionController의 goFromShown·canGoFrom·goFromHint예요.
 * 출력: "2 웨이포인트"처럼 번호와 이름, 편집 중이고 프레임 3의 이륙·웨이포인트면 고도 칸과 그 경고, 대기 시간을 지키는 웨이포인트면
 *       대기 시간 칸, 고도 칸이 있으면 "모든 웨이포인트에 이 고도 적용", 읽기 전용 줄이면 그 값,
 *       기체가 시작을 지원하면 "길게 눌러 여기부터"와 흐린 이유예요. 글은 폭 안에서 줄을 바꿔요.
 * 실패: 고른 줄이 없거나 편집이 꺼진 채 여기부터가 보이지 않으면 숨어요. 범위 밖 값은 칸이 거부하고 지금 값으로 돌아가요.
 * 흐름:
 * 1. missionAltitude — edited(줄, m) → MissionEditController.setAltitude → MissionEditor::setAltitude로 고도를 바꿔요.
 * 2. missionHold — edited(줄, 초) → MissionEditController.setHold → MissionEditor::setHold로 대기 시간을 바꿔요.
 * 3. missionApplyAltitude — takeKeys → MissionEditController.applyAltitude → MissionEditor::applyAltitude로 모든 웨이포인트에 그 고도를 써요.
 * 4. missionGoFrom — 길게 다 누르면 MissionController.goFrom(누른 때의 기체·시동·줄·목록 판) → MissionService::goFrom으로 그 줄부터 날게 해요.
 */
import QtQuick
import QtQuick.Layouts
import Kgc.Ui
import Kgc.Mission

Column {
    id: fields
    objectName: "missionFields"
    spacing: Theme.inset
    visible: MissionEditController.fieldKind !== -1 && (MissionEditController.editing || MissionController.goFromShown)
    Text {
        width: fields.width
        text: { const language = translator.language; return MissionEditController.fieldTitle }
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSize
        font.bold: true
        color: Theme.ink
        wrapMode: Text.Wrap
    }
    Text {
        visible: MissionEditController.editing && MissionEditController.altitudeShown
        width: fields.width
        text: qsTr("고도(홈 기준)")
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSize
        color: Theme.inkMuted
        wrapMode: Text.Wrap
    }
    MissionNumber {
        objectName: "missionAltitude"
        visible: MissionEditController.editing && MissionEditController.altitudeShown
        row: MissionEditController.selectedId
        source: MissionEditController.altitude
        from: MissionEditController.altitudeFrom
        to: MissionEditController.altitudeTo
        decimals: 1
        unit: qsTr("m")
        onEdited: (rowId, value) => MissionEditController.setAltitude(rowId, value)
    }
    // 프로토타입의 경고 줄처럼 작은 경고 아이콘을 글의 첫 줄 가운데에 맞춰 앞에 둬요.
    RowLayout {
        visible: MissionEditController.editing && MissionEditController.altitudeShown && altitudeWarning.text !== ""
        width: fields.width
        spacing: Theme.inset / 2
        FontMetrics { id: warningMetrics; font: altitudeWarning.font }
        IconGlyph {
            name: "alert-triangle"
            color: Theme.warn
            Layout.preferredWidth: Theme.flatIconSize
            Layout.preferredHeight: Theme.flatIconSize
            Layout.alignment: Qt.AlignTop
            Layout.topMargin: (warningMetrics.height - height) / 2
        }
        Text {
            id: altitudeWarning
            objectName: "missionAltitudeWarning"
            Layout.fillWidth: true
            text: { const language = translator.language; return MissionEditController.altitudeWarning }
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize
            color: Theme.warn
            wrapMode: Text.Wrap
        }
    }
    Text {
        visible: MissionEditController.editing && MissionEditController.holdShown
        width: fields.width
        text: qsTr("대기 시간")
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSize
        color: Theme.inkMuted
        wrapMode: Text.Wrap
    }
    MissionNumber {
        objectName: "missionHold"
        visible: MissionEditController.editing && MissionEditController.holdShown
        row: MissionEditController.selectedId
        source: MissionEditController.hold
        from: 0
        to: MissionEditController.holdTo
        unit: qsTr("s")
        onEdited: (rowId, value) => MissionEditController.setHold(rowId, value)
    }
    ActionButton {
        objectName: "missionApplyAltitude"
        visible: MissionEditController.editing && MissionEditController.altitudeShown
        width: fields.width
        kind: "secondary"
        text: qsTr("모든 웨이포인트에 이 고도 적용")
        enabled: MissionEditController.canApplyAltitude
        focusPolicy: Qt.NoFocus
        onClicked: { MissionEditController.takeKeys(); MissionEditController.applyAltitude() }
    }
    Text {
        objectName: "missionDetail"
        visible: text !== ""
        width: fields.width
        text: { const language = translator.language; return MissionEditController.detailText }
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSize
        color: Theme.inkMuted
        wrapMode: Text.Wrap
    }
    MissionHoldButton {
        objectName: "missionGoFrom"
        visible: MissionController.goFromShown
        width: fields.width
        text: qsTr("길게 눌러 여기부터")
        enabled: MissionController.canGoFrom
        onConfirmed: MissionController.goFrom(pressedSysid, pressedArmed, pressedRow, pressedRevision)
    }
    Text {
        objectName: "missionGoFromHint"
        visible: text !== ""
        width: fields.width
        text: { const language = translator.language; return MissionController.goFromHint }
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSize
        color: Theme.inkMuted
        wrapMode: Text.Wrap
    }
}
