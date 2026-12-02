// [0.7.0 6.12 6.14 6.15] specs/features/0.7.0-mission-code.md
// [0.7.0 6.5-17 6.5-18 6.5-19 6.5-21 6.5-25 6.5-32 6.5-33 6.5-34 6.5-35 6.5-36 6.5-44 6.6 T14 T19 T44] specs/features/0.7.0-mission.md
/** 우 사이드바의 미션 탭이에요(id mission, order 60). 위는 이름·편집·기체 종류, 가운데는 줄 목록과 입력란, 아래는 늘 보이는 발이에요.
 * 입력: MissionEditController(title·starred·editing·empty·hasWaypoint·rows·selectedIndex·warningText)와
 *       MissionController(job·syncText·syncLevel·resultText·resultLevel·hasVehicle·canSend·sendHint·readAgain·canRead·sysid)예요.
 * 출력: missionTabTitle·missionTabStar·missionEdit, MissionKind, missionList(줄)·MissionFields(입력란)·missionEmpty·missionAddHint,
 *       발에 missionJob(진행 상자)·missionSync(상태 줄)·missionResult(결과 줄)·missionWarning(경고 줄)·missionTabSend·missionReadAgain이에요.
 *       탭은 칸 높이 그대로이고 스크롤하는 것은 가운데뿐이라, 발은 늘 다 보이고 줄이 생겨도 목록의 위 끝은 움직이지 않아요.
 * 실패: 기체가 없으면 단추 줄이, 글이 없으면 그 줄이 숨어요. 흐린 보내기에 마우스를 올리면 이유를 풍선으로 보여요.
 * 흐름:
 * 1. missionEdit — takeKeys → MissionEditController.enter 또는 leave로 편집을 켜거나 꺼요.
 * 2. missionTabSend — takeKeys → MissionController.send(sysid) → MissionService::send로 보내요(빈 초안이면 대신 지울지 물어요).
 * 3. missionReadAgain — takeKeys → MissionController.read(sysid, false) → MissionService::read로 다시 받아요.
 * 4. missionJob의 취소 — Job::cancel, 받은 초점은 takeKeys로 지도에 돌려요.
 */
import QtQuick
import QtQuick.Controls
import QtQuick.Layouts
import Kgc.Ui
import Kgc.Mission

Item {
    id: missionTab
    objectName: "missionTab"
    ColumnLayout {
        id: head
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: Theme.inset }
        spacing: Theme.inset
        RowLayout {
            Layout.fillWidth: true
            spacing: Theme.inset
            // 이름이 줄어도 별표는 그 뒤에 늘 온전히 보여요.
            Item {
                Layout.fillWidth: true
                implicitHeight: title.implicitHeight
                Text {
                    id: title
                    objectName: "missionTabTitle"
                    width: Math.min(implicitWidth, parent.width - star.implicitWidth)
                    text: { const language = translator.language; return MissionEditController.title }
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.titleSize
                    font.bold: true
                    color: Theme.ink
                    elide: Text.ElideRight
                }
                Text {
                    id: star
                    objectName: "missionTabStar"
                    x: title.width
                    text: MissionEditController.starred ? "*" : ""
                    font: title.font
                    color: title.color
                }
                HoverHandler { id: titleHover }
                HintTip { text: title.text; visible: titleHover.hovered && title.truncated }
            }
            ActionButton {
                objectName: "missionEdit"
                kind: "secondary"
                text: MissionEditController.editing ? qsTr("완료") : qsTr("편집")
                icon.source: MissionEditController.editing ? "qrc:/kgc/icons/check.svg" : "qrc:/kgc/icons/pencil.svg"
                focusPolicy: Qt.NoFocus
                onClicked: {
                    MissionEditController.takeKeys()
                    if (MissionEditController.editing) MissionEditController.leave()
                    else MissionEditController.enter()
                }
            }
        }
        MissionKind { Layout.fillWidth: true }
    }
    Flickable {
        id: middle
        objectName: "missionMiddle"
        readonly property real fieldsHeight: fields.visible ? fields.implicitHeight + Theme.inset : 0
        anchors { left: parent.left; right: parent.right; top: head.bottom; bottom: foot.top }
        anchors.leftMargin: Theme.inset             // 오른쪽은 스크롤 막대가 그 자리를 쓰므로 가로 여백은 왼쪽에만 둬요.
        anchors.topMargin: Theme.inset
        anchors.bottomMargin: foot.height > 0 ? Theme.inset : 0
        clip: true
        contentWidth: width - Theme.inset
        contentHeight: Math.max(height, Theme.missionRowHeight * 4 + fieldsHeight)
        flickableDirection: Flickable.VerticalFlick
        boundsBehavior: Flickable.StopAtBounds
        interactive: contentHeight > height
        ScrollBar.vertical: ScrollBar {
            objectName: "missionScrollBar"
            implicitWidth: Theme.scrollBarWidth
            padding: 0
            policy: ScrollBar.AlwaysOn
            visible: middle.interactive
            contentItem: Rectangle { radius: width / 2; color: Theme.lineStrong }
        }
        // 프로토타입처럼 목록은 테두리를 두른 바탕 위에 있어요. 고른 줄의 바탕이 테두리를 가리지 않게 테두리는 목록 위에 따로 그려요.
        Rectangle {
            visible: list.visible
            width: list.width
            height: list.height
            color: Theme.surface
        }
        ListView {
            id: list
            objectName: "missionList"
            visible: MissionEditController.editing || !MissionEditController.empty
            width: middle.contentWidth
            height: middle.contentHeight - middle.fieldsHeight
            clip: true
            boundsBehavior: Flickable.StopAtBounds
            interactive: contentHeight > height
            model: MissionEditController.rows
            currentIndex: MissionEditController.selectedIndex
            highlightMoveDuration: 0
            onHeightChanged: positionViewAtIndex(currentIndex, ListView.Contain)   // 입력란이나 발이 커져 목록이 줄어도 고른 줄이 보이게 해요.
            delegate: MissionRow { width: list.width }
            // 편집 중이고 웨이포인트가 없을 때만 마지막 줄(가짜 줄도 줄로 봐요) 바로 아래에 안내를 보여요.
            footer: Item {
                readonly property bool shown: MissionEditController.editing && !MissionEditController.hasWaypoint
                width: list.width
                height: shown ? addHint.implicitHeight + Theme.inset * 2 : 0
                Text {
                    id: addHint
                    objectName: "missionAddHint"
                    visible: parent.shown
                    anchors.centerIn: parent
                    width: parent.width
                    text: qsTr("지도를 눌러 웨이포인트 추가")
                    font.family: Theme.fontFamily
                    font.pixelSize: Theme.fontSize
                    color: Theme.inkMuted
                    horizontalAlignment: Text.AlignHCenter
                    wrapMode: Text.Wrap
                }
            }
        }
        Rectangle {
            visible: list.visible
            width: list.width
            height: list.height
            color: "transparent"
            border.color: Theme.line
        }
        EmptyState {
            objectName: "missionEmpty"
            visible: MissionEditController.empty && !MissionEditController.editing
            width: list.width
            height: list.height
            title: qsTr("미션 없음")
            detail: qsTr("상단바 미션 메뉴에서 새 미션 선택")
        }
        MissionFields {
            id: fields
            y: list.height + Theme.inset
            width: middle.contentWidth
        }
    }
    ColumnLayout {
        id: foot
        objectName: "missionFoot"
        anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: Theme.inset }
        spacing: Theme.inset
        FocusScope {
            Layout.fillWidth: true
            implicitHeight: jobView.implicitHeight
            visible: MissionController.job !== null
            onActiveFocusChanged: if (activeFocus) MissionEditController.takeKeys()   // 진행 상자의 취소 단추가 초점을 가져가도 단축키가 계속 듣도록 키를 지도로 돌려요.
            JobView { id: jobView; objectName: "missionJob"; width: parent.width; job: MissionController.job; showError: false }
        }
        RowLayout {
            visible: syncText.text !== ""
            Layout.fillWidth: true
            spacing: Theme.inset
            // 점과 아이콘은 줄을 바꾼 글의 첫 줄 가운데에 맞춰요.
            FontMetrics { id: lineMetrics; font: syncText.font }
            StatusDot { id: syncDot; level: MissionController.syncLevel; Layout.alignment: Qt.AlignTop; Layout.topMargin: (lineMetrics.height - height) / 2 }
            Text {
                id: syncText
                objectName: "missionSync"
                Layout.fillWidth: true
                text: { const language = translator.language; return MissionController.syncText }
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize
                color: syncDot.color
                wrapMode: Text.Wrap
            }
        }
        Text {
            objectName: "missionResult"
            visible: text !== ""
            Layout.fillWidth: true
            text: { const language = translator.language; return MissionController.resultText }
            font.family: Theme.fontFamily
            font.pixelSize: Theme.fontSize
            color: MissionController.resultLevel === "danger" ? Theme.danger : Theme.inkMuted
            wrapMode: Text.Wrap
        }
        RowLayout {
            visible: warning.text !== ""
            Layout.fillWidth: true
            spacing: Theme.inset / 2
            IconGlyph {
                name: "alert-triangle"
                color: Theme.warn
                Layout.preferredWidth: Theme.flatIconSize
                Layout.preferredHeight: Theme.flatIconSize
                Layout.alignment: Qt.AlignTop
                Layout.topMargin: (lineMetrics.height - height) / 2
            }
            Text {
                id: warning
                objectName: "missionWarning"
                Layout.fillWidth: true
                text: { const language = translator.language; return MissionEditController.warningText }
                font.family: Theme.fontFamily
                font.pixelSize: Theme.fontSize
                color: Theme.warn
                wrapMode: Text.Wrap
            }
        }
        RowLayout {
            visible: MissionController.hasVehicle
            Layout.fillWidth: true
            spacing: Theme.inset
            // 흐린 단추는 마우스 올림을 받지 못해, 이유 풍선은 감싼 항목의 HoverHandler로 보여요.
            Item {
                implicitWidth: tabSend.implicitWidth
                implicitHeight: tabSend.implicitHeight
                ActionButton {
                    id: tabSend
                    objectName: "missionTabSend"
                    anchors.fill: parent
                    kind: "primary"
                    text: qsTr("보내기")
                    icon.source: "qrc:/kgc/icons/upload.svg"
                    enabled: MissionController.canSend
                    focusPolicy: Qt.NoFocus
                    onClicked: { MissionEditController.takeKeys(); MissionController.send(MissionController.sysid) }
                }
                HoverHandler { id: sendHover }
                HintTip {
                    text: { const language = translator.language; return MissionController.sendHint }
                    visible: sendHover.hovered && text !== ""
                }
            }
            ActionButton {
                objectName: "missionReadAgain"
                visible: MissionController.readAgain
                kind: "secondary"
                text: qsTr("다시 받기")
                icon.source: "qrc:/kgc/icons/refresh.svg"
                enabled: MissionController.canRead
                focusPolicy: Qt.NoFocus
                onClicked: { MissionEditController.takeKeys(); MissionController.read(MissionController.sysid, false) }
            }
            Item { Layout.fillWidth: true }
        }
    }
}
