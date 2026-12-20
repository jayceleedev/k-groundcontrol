// [0.8.3 F18 T89] specs/features/0.8.3-addon-search.md
// [0.8.3 F16 T95] specs/features/0.8.3-addon-search.md
/** 설치와 업데이트 상태를 어느 화면에서든 같은 자리에서 볼 수 있게 해요.
 * 입력: AddonInstallController의 errorText와 job이에요.
 * 출력: 오류 글과 작업 단계예요. 둘 다 없으면 자리를 차지하지 않아요. 설치와 업데이트의 받기가 시작되면 fetchStarted를 내요.
 * 실패: 설치와 업데이트를 끝내지 못한 까닭은 오류 글로 보여요.
 * 흐름:
 * 1. 취소 — JobView가 작업을 쥔 쪽에 취소를 요청해요.
 */
import QtQuick
import Kgc.Ui
import Kgc.Addon

Column {
    id: status
    signal fetchStarted()
    visible: errorLabel.text !== "" || jobView.job !== null
    spacing: Theme.valueLabelGap

    Text {
        id: errorLabel
        objectName: "addonInstallError"
        width: status.width
        visible: text !== ""
        wrapMode: Text.Wrap
        textFormat: Text.PlainText
        text: AddonInstallController.errorText
        color: Theme.danger
        font.family: Theme.fontFamily
        font.pixelSize: Theme.fontSize
    }
    JobView {
        id: jobView
        objectName: "addonInstallJob"
        width: status.width
        visible: job !== null
        job: AddonInstallController.job
        // 설치와 업데이트의 받기 단계만 취소할 수 있는 상태로 시작해요.
        onJobChanged: if (job !== null && job.cancellable) status.fetchStarted()
    }
}
