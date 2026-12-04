// [0.8.0 2.5.2] specs/features/0.8.0-addon-code.md
#pragma once
#include <QObject>
#include <QtQml/qqmlregistration.h>
namespace kgc::ui {
/** 모든 엔진(앱·플러그인)의 Kgc.Ui 부품이 읽는 화면 값이에요. 엔진마다 하나이고 그 엔진이 소유하며 읽기만 해요.
 * 입력: 앱 설정 ui.holdToConfirmMs(쓰기는 앱 설정 화면이 uiSettingValues로 해요)예요.
 * 출력: QML 싱글턴 UiValues의 holdToConfirmMs와 그 바뀜 알림이에요.
 * 실패: 없음. 저장값이 범위 밖이면 Settings가 기본값을 돌려줘요.
 */
class UiValues : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(int holdToConfirmMs READ holdToConfirmMs NOTIFY holdToConfirmMsChanged)
public:
    /** 설정 바뀜을 구독해요. 인자 없이 만들 수 있어 엔진마다 QML이 만들어요.
     * 입력: 부모 객체(QML이 만들 때는 없음)예요.
     * 출력: 없음.
     * 실패: 없음.
     */
    explicit UiValues(QObject* parent = nullptr);   // 인자 없이 만들 수 있게 둠(엔진마다 QML이 만듦)
    /** 길게 눌러 확인하는 시간을 알려줘요.
     * 입력: 없음.
     * 출력: 밀리초예요. 설정 ui.holdToConfirmMs가 바뀌면 holdToConfirmMsChanged를 내요.
     * 실패: 없음.
     */
    int holdToConfirmMs() const;                    // settings::holdToConfirmMs(); onHoldToConfirmMsChanged를 따라 알림
signals:
    /** 길게 눌러 확인하는 시간이 바뀌었음을 알려요.
     * 입력: 없음.
     * 출력: 없음.
     * 실패: 없음.
     */
    void holdToConfirmMsChanged();
};
}
