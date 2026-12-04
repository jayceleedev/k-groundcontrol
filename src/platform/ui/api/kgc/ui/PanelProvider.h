// [0.8.0 2.5.4] specs/features/0.8.0-addon-code.md
#pragma once
#include <QObject>
#include <QString>
class QQuickWindow;
namespace kgc::ui {
/** 둘째 쪽 항목의 가운데 패널 창을 내주고 거두는 공급자예요(등록부는 공급자가 누구인지 몰라요).
 * 입력: RuntimePanelRegistry가 셸의 요청을 넘겨요.
 * 출력: C++로 만든 QQuickWindow를 내주고, 셸이 떼어 낸 뒤 그 창과 내용을 지워요.
 * 실패: 창을 못 만들면 nullptr를 돌려줘요. 셸이 오류 카드를 보여요.
 */
class PanelProvider : public QObject {
    Q_OBJECT
public:
    using QObject::QObject;
    /** 항목의 패널 창을 내줘요. 처음 부를 때 만들고 보이는 동안은 같은 창이에요.
     * 입력: 등록부 id(공급자 앞머리가 붙은 id)예요.
     * 출력: 숨긴 채·QObject 부모 없이·C++ 소유로 둔 창이에요. objectName은 runtimePanelWindow_<id>예요.
     * 실패: 못 만들면 nullptr예요.
     */
    virtual QQuickWindow* panelWindow(const QString& id) = 0;
    /** 셸이 창을 떼어 낸 뒤 항목 → 창 → 공급자 제 규칙(엔진) 차례로 지워요.
     * 입력: 등록부 id예요.
     * 출력: 없음.
     * 실패: 모르는 id면 아무것도 하지 않아요.
     */
    virtual void releasePanel(const QString& id) = 0;
};
}
