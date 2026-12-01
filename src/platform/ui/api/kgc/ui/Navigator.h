// [0.7.0 2.8] specs/features/0.7.0-mission-code.md
// [0.0.1 T1] specs/features/0.0.1-shell.md
#pragma once
#include <QObject>

namespace kgc::ui {
/** 패널과 우 탭을 이름으로 열도록 요청해요.
 * 입력: 없음.
 * 출력: 없음.
 * 실패: 없음.
 */
class Navigator : public QObject {
    Q_OBJECT
public:
/** 탐색 요청 통로를 만들어요.
 * 입력: 부모.
 * 출력: 없음.
 * 실패: 없음.
 */
    explicit Navigator(QObject* parent = nullptr);
/** 패널 열기 요청을 전달해요.
 * 입력: 패널 식별자와 인자.
 * 출력: 없음.
 * 실패: 없음.
 * 흐름:
 * 1. openRequested — 창에 패널 열기 요청을 알려요.
 */
    Q_INVOKABLE void open(const QString& panelId, const QString& arg = {});
/** 우 탭 열기 요청을 전달해요(open과 다른 이름 공간이에요).
 * 입력: 우 탭 식별자 tabId예요.
 * 출력: 우 사이드바가 그 탭을 골라요.
 * 실패: 없는 id면 우 사이드바가 아무것도 하지 않아요.
 * 흐름:
 * 1. tabRequested — 우 사이드바에 탭 열기 요청을 알려요.
 */
    Q_INVOKABLE void openTab(const QString& tabId);
signals:
/** 패널을 여는 쪽에 요청을 알려요.
 * 입력: 패널 식별자와 인자.
 * 출력: 없음.
 * 실패: 없음.
 */
    void openRequested(const QString& panelId, const QString& arg);
/** 우 탭을 고르는 쪽에 요청을 알려요.
 * 입력: 우 탭 식별자 tabId예요.
 * 출력: 없음.
 * 실패: 없음.
 */
    void tabRequested(const QString& tabId);
};
}
