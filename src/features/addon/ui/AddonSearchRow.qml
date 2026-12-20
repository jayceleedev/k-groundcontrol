// [0.8.3 F18 T89] specs/features/0.8.3-addon-search.md
/** 등록 목록 한 줄에서 플러그인을 살펴보고 설치할 수 있게 해요.
 * 입력: 검색 결과 한 줄과 주소 줄에서 함께 쓰는 installAllowed·blockedHint예요.
 * 출력: 이름·설명·만든 이·저장소와 GitHub 단추, 설치 단추 또는 설치됨 칩이에요.
 * 실패: 설치를 시작할 수 없으면 단추를 흐리게 하고, 까닭이 있으면 풍선으로 보여요.
 * 흐름:
 * 1. GitHub에서 보기 — AddonSearchController.openRepository가 저장소 주소를 브라우저로 넘겨요.
 * 2. 설치 — AddonInstallController.fetch가 저장소의 플러그인을 받아 확인 창을 준비해요.
 */
import QtQuick
import QtQuick.Layouts
import Kgc.Ui
import Kgc.Addon

Rectangle {
    id: row
    required property var modelData
    required property bool installAllowed
    required property string blockedHint
    readonly property string pluginId: modelData.id
    objectName: "addonSearchRow_" + pluginId
    implicitHeight: content.implicitHeight + Theme.inset * 2
    radius: Theme.radiusMedium
    color: Theme.surface
    border.color: Theme.line
    border.width: Theme.lineWidth

    component ResultText: Text {
        id: label
        textFormat: Text.PlainText
        elide: Text.ElideRight
        color: Theme.ink
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSize
        HoverHandler { id: labelHover }
        // 글이 길어도 줄을 바꾸고 원래 글의 시작에 맞춰 풍선이 왼쪽 메뉴를 가리지 않게 해요.
        HintTip {
            id: plainHint
            text: label.text
            visible: labelHover.hovered && label.truncated
            x: 0
            width: Math.min(implicitWidth, label.width, Theme.dialogWidth)
            contentItem: Text {
                text: plainHint.text
                textFormat: Text.PlainText
                font: plainHint.font
                color: Theme.inkInverse
                wrapMode: Text.Wrap
            }
        }
    }

    RowLayout {
        id: content
        anchors.fill: parent
        anchors.margins: Theme.inset
        spacing: Theme.inset
        Column {
            Layout.fillWidth: true
            Layout.minimumWidth: 0
            spacing: Theme.valueLabelGap
            ResultText {
                width: parent.width
                text: row.modelData.name
                font.bold: true
                maximumLineCount: 1
            }
            ResultText {
                width: parent.width
                visible: text !== ""
                text: row.modelData.description
                wrapMode: Text.Wrap
                maximumLineCount: 2
            }
            ResultText {
                width: parent.width
                text: row.modelData.author + " · " + row.modelData.repo
                color: Theme.inkMuted
                font.pixelSize: Theme.captionSize
                maximumLineCount: 1
            }
        }
        IconButton {
            objectName: "addonSearchOpen_" + row.pluginId
            name: "external-link"
            hint: qsTranslate("Addon", "GitHub에서 보기")
            onClicked: AddonSearchController.openRepository(row.modelData.repo)
        }
        Item {
            visible: !row.modelData.installed
            implicitWidth: install.implicitWidth
            implicitHeight: install.implicitHeight
            ActionButton {
                id: install
                objectName: "addonSearchInstall_" + row.pluginId
                anchors.fill: parent
                enabled: row.installAllowed
                kind: "primary"
                text: qsTranslate("Addon", "설치")
                onClicked: AddonInstallController.fetch(row.modelData.repo)
            }
            // 흐린 단추 대신 감싼 항목에서 마우스 올림을 받아요.
            HoverHandler { id: installHover }
            HintTip { text: row.blockedHint; visible: installHover.hovered && !install.enabled && text !== "" }
        }
        Chip {
            objectName: "addonSearchInstalled_" + row.pluginId
            visible: row.modelData.installed
            text: qsTranslate("Addon", "설치됨")
            level: "ok"
        }
    }
}
