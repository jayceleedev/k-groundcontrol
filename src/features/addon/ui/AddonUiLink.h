// [0.8.0 8.5] specs/features/0.8.0-addon-code.md
#pragma once
#include <kgc/ui/PanelProvider.h>
#include <QHash>
#include <QObject>
#include <QPointer>
#include <QSet>
#include <QString>
class QQmlEngine;
class QQuickWindow;
namespace kgc::app::i18n { class Translator; }
namespace kgc::ui { struct UiRegistry; class RuntimePanelRegistry; class ThemeSwitcher; }
namespace kgc::addon {
class AddonHost;
class AddonApi;
/** 좌 메뉴 둘째 쪽 항목의 가운데 패널 창을 AddonHost에서 받아 등록부에 건네요.
 * 입력: 등록부의 창 얻기·놓기, AddonHost의 panelReleasing·catalogChanged예요.
 * 출력: "addon:<이름>"의 패널 창, 떼기 요청(detach)과 멈춘 패널의 다시 얻기 요청(resetItem)이에요.
 * 실패: 창을 못 만들면 nullptr이고 셸이 오류 카드를 보여요.
 */
class AddonPanels : public kgc::ui::PanelProvider {
    Q_OBJECT
public:
    AddonPanels(AddonHost& host, kgc::ui::RuntimePanelRegistry& registry, QObject* parent);
    QQuickWindow* panelWindow(const QString& id) override;   // "addon:<이름>" → AddonHost::openPanel(이름)
    void releasePanel(const QString& id) override;           // → AddonHost::closePanel(이름)
private:
    AddonHost& host_;
    kgc::ui::RuntimePanelRegistry& registry_;
    QSet<QString> detached_;                                 // panelReleasing으로 뗀 이름, 그 플러그인의 다음 catalogChanged까지
};
/** addon과 platform/ui를 잇는 유일한 곳이에요: 둘째 쪽 항목, 패널 공급자, 플러그인 엔진의 Addon 객체·테마·번역.
 * 입력: 등록부 묶음, AddonHost(목록·문제·엔진 생김과 지움), Translator(언어 바뀜)예요.
 * 출력: 목록의 플러그인마다 RuntimePanelEntry("addon:<폴더 이름>"), 엔진마다 Addon 객체와 붙인 테마예요.
 * 실패: 플러그인을 켜지 않은 실행(--no-plugins, 잠금 못 잡음)에는 항목을 두지 않아요(쪽만 있어요).
 */
class AddonUiLink : public QObject {
    Q_OBJECT
public:
    AddonUiLink(kgc::ui::UiRegistry& registry, AddonHost& host, kgc::app::i18n::Translator& translator, QObject* parent);
    AddonPanels& panels();
private:
    void publish(const QString& name);                 // 카탈로그의 한 플러그인 → RuntimePanelEntry(add 또는 update; 카탈로그에 없으면 remove)
    void publishAll();                                 // wasReset(시작·다시 읽기): addon: 항목을 모두 remove한 뒤 listed 차례로 add, 그다음 setOrder
    kgc::ui::RuntimePanelRegistry& registry_;
    kgc::ui::ThemeSwitcher& themes_;
    AddonHost& host_;
    kgc::app::i18n::Translator& translator_;
    AddonPanels* panels_ = nullptr;
    QHash<QQmlEngine*, QPointer<AddonApi>> apis_;      // 살아 있는 플러그인 엔진과 그 Addon 객체
    bool removedOne_ = false;                          // 목록에서 하나가 빠졌어요: 곧 올 그 remove의 wasReset은 publishAll하지 않아요
};
}
