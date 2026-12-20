// [0.8.3 8] specs/features/0.8.3-addon-search.md
// [0.8.0 4.1 7.9] specs/features/0.8.0-addon-code.md
// [0.8.0 4.1 8.4] specs/features/0.8.0-addon-code.md
// [0.8.0 4.1 4.10 5.8 5.9] specs/features/0.8.0-addon-code.md
// [0.8.0 4.1 5.4 5.5 5.7] specs/features/0.8.0-addon-code.md
// [0.8.0 6.1 8.4] specs/features/0.8.0-addon-code.md
// [0.8.0 5.3] specs/features/0.8.0-addon-code.md
// [0.8.0 4.1] specs/features/0.8.0-addon-code.md
#pragma once
#include <kgc/addon/AddonService.h>
#include <QObject>
#include <QString>
#include <QVariantList>
#include <memory>
class QQmlEngine;
class QQuickWindow;
namespace kgc::addon {
class PluginCatalog; class ProblemLog; class SettingsStore; class MessageHub; class Watchdog; class IconRaster;
class PluginCommands; class ModeGate; class ParamGate; class Installer; class PluginIndex;
enum class StopReason { PanelClosed, Reload, Unresponsive, WorkerScript, Window, Off, Update, Removal, Exit };   // 로그 낱말은 §4.12
// 플러그인을 지휘해요: 시작, 첫 맥박의 부분, 다시 읽기, 하나 다시 읽기, 패널, 멈춤, 붙잡기, 끄기·켜기.
class AddonHost : public QObject {
    Q_OBJECT
public:
    AddonHost(const AddonDeps& deps, QObject* parent);
    ~AddonHost() override;
    void start();
    void startParts();
    void reload();
    void reloadOne(const QString& name);
    QQuickWindow* openPanel(const QString& name);
    void closePanel(const QString& name);
    void stop(const QString& name, StopReason reason);
    void checkEngines();
    bool isPluginEngine(const QQmlEngine* engine) const;
    QString pluginOf(const QQmlEngine* engine) const;            // 그 엔진의 플러그인 이름, 앱 엔진·모르는 엔진은 ""
    bool pluginsEnabled() const;                                  // --no-plugins가 아니고 기록 폴더 잠금을 잡음(§6.1)
    bool recordsLocked() const;                                   // --no-plugins 없이 시작했는데 기록 폴더 잠금을 못 잡음(§6.1)
    bool isOff(const QString& name) const;                        // 끈 목록(order.off)에 있음 — 앱 설정 줄의 스위치(on)가 읽음
    void shutdown();
    bool move(const QString& name, int delta);                    // ▲▼: moveBy → order.json → 등록부 차례; 거짓 = order.json 쓰기 실패
    bool setOff(const QString& name, bool off);                   // 끄기·켜기; 거짓 = order.json 쓰기 실패
    PluginCatalog& catalog() const;                               // ui/의 목록·자세히·항목이 읽음(§6.8)
    ProblemLog& problems() const;                                 // 문제 목록·복사·지우기(§6.5)
    SettingsStore& settings() const;                              // 자기 설정(§6.6) — AddonApi의 setting·setSetting·removeSetting·settingKeys
    MessageHub& messages() const;                                 // 받기(§5.3) — MessageSubscription의 subscribe·unsubscribe
    Watchdog* watchdog() const;                                   // --no-plugins면 null — 표면이 플러그인 JS를 부르기 직전 touch(§4.7)
    IconRaster& icons() const;                                    // 아이콘 그림(§4.16) — 목록·항목의 icon, 표식
    kgc::vehicle::registry::VehicleRegistry& vehicles() const;    // AddonApi·AddonVehicle(§5.2)
    kgc::app::i18n::Translator& translator() const;               // Addon.language
    PluginCommands& commands() const;                             // 명령·원시 메시지(§5.4·§5.6)
    ModeGate& modes() const;                                      // 모드(§5.5)
    ParamGate& params() const;                                    // 파라미터(§5.7)
    Installer& installer() const;                                 // 설치·업데이트·되돌리기·지우기(§7.9) — AddonInstallController
    PluginIndex& index() const;                                   // 등록된 플러그인 목록(검색 스펙 §8) — AddonSearchController
    void forgetOrder(const QString& name);                        // 메모리의 order·off에서 그 이름을 빼고 order.json을 씀 — 설치 앞 준비·지우기 성공
    void notify(const QString& name, const QString& text, const QString& level);   // notified를 낸다(2초 한도는 AddonApi, §5.8-1)
    QVariantList shapesOf(const QString& name) const;             // 그 플러그인 MapShapes 뿌리의 shapes(없으면 빈 목록)
signals:
    void engineCreated(QQmlEngine* engine, const QString& name);
    void engineDestroying(QQmlEngine* engine);
    void panelReleasing(const QString& name);
    void catalogChanged(const QString& name);
    void notified(const QString& name, const QString& text, const QString& level);   // §5.8-1
    void shapesChanged(const QString& name);                                          // §5.9-1
private slots:
    void layerShapesChanged();   // 지도 레이어 뿌리(MapShapes)의 shapesChanged → 그 플러그인의 shapesChanged(sender로 찾아요)
private:
    struct Private;
    std::unique_ptr<Private> d_;
};
}
