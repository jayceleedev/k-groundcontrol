// [0.7.0 6.12 6.15] specs/features/0.7.0-mission-code.md
// [0.7.0 6.1-49 6.1-50 6.5-20 T14 T22] specs/features/0.7.0-mission.md
/** 종류를 아는 기체가 없을 때 미션 탭에서 초안의 기체 종류(펌웨어와 종류)를 고르는 두 칸이에요.
 * 입력: MissionEditController의 kindChoosable·firmwareNames·firmwareIndex·classNames·classIndex예요.
 * 출력: 이름 "기체 종류"와 한 줄에 반씩 펌웨어(missionFirmware)·종류(missionClass) 내림 목록이에요.
 * 실패: 종류를 아는 기체가 붙어 있으면 숨어요. 편집기가 거부한 고르기는 고른 자리가 되돌아가요.
 * 흐름:
 * 1. missionFirmware — MissionEditController.chooseFirmware(자리) → MissionEditor::chooseKind로 한 단계에 종류를 바꿔요.
 * 2. missionClass — MissionEditController.chooseClass(자리) → MissionEditor::chooseKind로 한 단계에 종류를 바꿔요.
 */
import QtQuick
import Kgc.Ui
import Kgc.Mission

Column {
    id: kind
    objectName: "missionKind"
    visible: MissionEditController.kindChoosable
    spacing: Theme.valueLabelGap
    Text {
        width: kind.width
        text: qsTr("기체 종류")
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSize
        color: Theme.inkMuted
        elide: Text.ElideRight
    }
    Row {
        width: kind.width
        spacing: Theme.inset
        MissionCombo {
            objectName: "missionFirmware"
            width: (kind.width - Theme.inset) / 2
            model: MissionEditController.firmwareNames
            choice: MissionEditController.firmwareIndex
            onChosen: (index) => MissionEditController.chooseFirmware(index)
        }
        MissionCombo {
            objectName: "missionClass"
            width: (kind.width - Theme.inset) / 2
            model: { const language = translator.language; return MissionEditController.classNames }
            choice: MissionEditController.classIndex
            onChosen: (index) => MissionEditController.chooseClass(index)
        }
    }
}
