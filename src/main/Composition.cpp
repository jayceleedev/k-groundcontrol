// [0.8.0 1.6] specs/features/0.8.0-addon-code.md
// [0.7.0 1.6 1.9 T35 T38] specs/features/0.7.0-mission-code.md
// [0.7.0 1.6 6.16] specs/features/0.7.0-mission-code.md
// [0.7.0 1.6] specs/features/0.7.0-mission-code.md
// [0.6.0 5.13] specs/features/0.6.0-fly.md
// [0.5.0 5.8] specs/features/0.5.0-map.md
// [0.4.0 5.4 10] specs/features/0.4.0-sitl.md
// [0.3.0 6.1 6.8] specs/features/0.3.0-params.md
// [0.2.0 S3 S4] specs/features/0.2.0-fcflash.md
// [0.1.1 T8 T9 T14] specs/features/0.1.1-link-hardening.md
// [0.1.0 T10 T13 T17] specs/features/0.1.0-link.md
// [0.0.4 T41 T42 T43] specs/features/0.0.4-righttabs.md
// [0.0.4 T1 T3 T4] specs/features/0.0.4-righttabs.md
// [0.0.4 T33 T34] specs/features/0.0.4-righttabs.md
// [0.0.4 T38] specs/features/0.0.4-righttabs.md
// [0.0.3 T1 T13 T17 T21] specs/features/0.0.3-windows.md
// [0.0.1 T1–T10] specs/features/0.0.1-shell.md
#include "Composition.h"
#include <kgc/app/scheduler/Scheduler.h>
#include <kgc/comm/links/LinkManager.h>
#include <kgc/comm/rawport/PortRegistry.h>
#include <kgc/vehicle/registry/VehicleRegistry.h>
#include <kgc/vehicle/outbound/LinkHeartbeat.h>
#include <kgc/link/LinkService.h>
#include <kgc/link/Ui.h>
#include <kgc/fcFlash/FcFlashService.h>
#include <kgc/fcFlash/Ui.h>
#include <kgc/sitl/SitlService.h>
#include <kgc/sitl/Ui.h>
#include <kgc/map/MapService.h>
#include <kgc/map/Ui.h>
#include <kgc/fly/FlyService.h>
#include <kgc/fly/Ui.h>
#include <kgc/mission/MissionEditor.h>
#include <kgc/mission/MissionService.h>
#include <kgc/mission/Ui.h>
#include <kgc/params/ParamRebootReconnect.h>
#include <kgc/params/ParamService.h>
#include <kgc/params/Ui.h>
#include <kgc/addon/AddonService.h>
#include <kgc/addon/Ui.h>
#include <kgc/app/net/Http.h>
#include <kgc/vehicle/safety/ArmedPolicy.h>
#include <kgc/ui/UiRegistry.h>
#include <kgc/ui/EngineGuard.h>
#include <kgc/ui/RuntimePanelRegistry.h>
#include <kgc/ui/ThemeSwitcher.h>
#include <kgc/ui/UiSettingValues.h>
#include <kgc/shell/ShellService.h>
#include <kgc/shell/Ui.h>
#include <kgc/appSettings/AppSettingsService.h>
#include <kgc/appSettings/Ui.h>
#include <kgc/uiGallery/UiGalleryService.h>
#include <kgc/uiGallery/Ui.h>
#include <kgc/reference/ReferenceService.h>
#include <kgc/reference/Ui.h>
#include <kgc/app/i18n/Translator.h>
#include <kgc/analyze/AppLogService.h>
#include <kgc/analyze/Ui.h>
#include <kgc/secondPanel/SecondPanelService.h>
#include <kgc/secondPanel/Ui.h>
#include <kgc/vehicleInfo/Ui.h>
#include <kgc/logs/LogsViewer.h>
#include <kgc/logs/Ui.h>
#include <kgc/preflight/Ui.h>
#include <QCoreApplication>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQuickWindow>
#include <QtPlugin>
#include <QtQml/QQmlExtensionPlugin>

Q_IMPORT_QML_PLUGIN(Kgc_FcFlashPlugin)
Q_IMPORT_QML_PLUGIN(Kgc_SitlPlugin)
Q_IMPORT_QML_PLUGIN(Kgc_MapPlugin)
Q_IMPORT_QML_PLUGIN(Kgc_FlyPlugin)
Q_IMPORT_QML_PLUGIN(Kgc_MissionPlugin)
Q_IMPORT_QML_PLUGIN(Kgc_AddonPlugin)
Q_IMPORT_QML_PLUGIN(Kgc_ParamsPlugin)
Q_IMPORT_QML_PLUGIN(Kgc_LinkPlugin)
Q_IMPORT_QML_PLUGIN(Kgc_UiPlugin)
Q_IMPORT_QML_PLUGIN(Kgc_ShellPlugin)
Q_IMPORT_QML_PLUGIN(Kgc_AppSettingsPlugin)
Q_IMPORT_QML_PLUGIN(Kgc_UiGalleryPlugin)
Q_IMPORT_QML_PLUGIN(Kgc_ReferencePlugin)
Q_IMPORT_QML_PLUGIN(Kgc_AnalyzePlugin)
Q_IMPORT_QML_PLUGIN(Kgc_SecondPanelPlugin)
Q_IMPORT_QML_PLUGIN(Kgc_VehicleInfoPlugin)
Q_IMPORT_QML_PLUGIN(Kgc_LogsPlugin)
Q_IMPORT_QML_PLUGIN(Kgc_PreflightPlugin)
// 지도 부품이 쓰는 Qt Location 정적 플러그인(provider kgc)이에요. 이름공간 없는 클래스 이름으로 여기 한 번만 넣어요.
Q_IMPORT_PLUGIN(KgcGeoServiceFactory)

// 정적 라이브러리의 자원을 링커가 버리지 않도록 전역에서 참조해요.
static void initKgcResources() { Q_INIT_RESOURCE(kgc); Q_INIT_RESOURCE(tabler_icons); }

namespace kgc {
namespace {
// 슬롯·등록부를 만들어 QML 문맥에 내놓고, 기능이 등록할 묶음을 돌려줘요.
ui::UiRegistry createUiRegistry(QObject* owner, QQmlEngine& engine, app::i18n::Translator& translator)
{
    ui::markAppEngine(engine);   // 어떤 QML보다 먼저 표시해요: 바로 아래 ThemeSwitcher가 앱 엔진에서 테마 QML을 만들어요
    auto* panels = new ui::PanelRegistry(owner);
    auto* topbar = new ui::TopbarSlot(owner);
    auto* statusChips = new ui::StatusChipSlot(owner);
    auto* rightTabs = new ui::RightTabSlot(owner);
    auto* mapLayers = new ui::MapLayerSlot(owner);
    auto* bottomActions = new ui::BottomActionSlot(owner);
    auto* navigator = new ui::Navigator(owner);
    auto* runtimePanels = new ui::RuntimePanelRegistry(&engine, owner);   // 멈춘 그림 공급자 "runtimePanel"을 앱 엔진에만 달아요
    auto* themes = new ui::ThemeSwitcher(engine);                          // 기능이 다른 엔진에도 테마를 붙이도록 묶음에 넘겨요
    auto* context = engine.rootContext();
    context->setContextProperty("panelRegistry", panels);
    context->setContextProperty("topbarSlot", topbar);
    context->setContextProperty("statusChipSlot", statusChips);
    context->setContextProperty("rightTabSlot", rightTabs);
    context->setContextProperty("mapLayerSlot", mapLayers);
    context->setContextProperty("navigator", navigator);
    context->setContextProperty("bottomActionSlot", bottomActions);
    context->setContextProperty("translator", &translator);
    context->setContextProperty("uiSettingValues", new ui::UiSettingValues(owner));
    context->setContextProperty("runtimePanelRegistry", runtimePanels);
    context->setContextProperty("themeSwitcher", themes);
    return {*panels, *topbar, *statusChips, *rightTabs, *mapLayers, *bottomActions, *navigator, engine, *runtimePanels, *themes};
}
void registerPlaceholders(ui::PanelRegistry* panels)
{
    const auto registerPlaceholder = [panels](const char* id, int order, int group,
                                               const char* titleKey, const QUrl& icon) {
        const auto result = panels->registerPlaceholder(id, order, group, titleKey, icon);
        Q_ASSERT(result.has_value());
    };
    registerPlaceholder("layout", 3, 2, QT_TRANSLATE_NOOP("Menu", "기체 구성도"), QUrl("qrc:/kgc/icons/menu/layout.svg"));
    registerPlaceholder("sensors", 4, 2, QT_TRANSLATE_NOOP("Menu", "센서 보정"), QUrl("qrc:/kgc/icons/menu/sensors.svg"));
    registerPlaceholder("radio", 5, 2, QT_TRANSLATE_NOOP("Menu", "조종기"), QUrl("qrc:/kgc/icons/menu/radio.svg"));
    registerPlaceholder("flightModes", 6, 2, QT_TRANSLATE_NOOP("Menu", "비행 모드"), QUrl("qrc:/kgc/icons/menu/flightModes.svg"));
    registerPlaceholder("power", 7, 2, QT_TRANSLATE_NOOP("Menu", "배터리 · 전원"), QUrl("qrc:/kgc/icons/menu/power.svg"));
    registerPlaceholder("failsafe", 8, 2, QT_TRANSLATE_NOOP("Menu", "안전 · 페일세이프"), QUrl("qrc:/kgc/icons/menu/failsafe.svg"));
    registerPlaceholder("motors", 9, 2, QT_TRANSLATE_NOOP("Menu", "모터 시험"), QUrl("qrc:/kgc/icons/menu/motors.svg"));
    registerPlaceholder("tuning", 10, 2, QT_TRANSLATE_NOOP("Menu", "튜닝"), QUrl("qrc:/kgc/icons/menu/tuning.svg"));
    registerPlaceholder("logs", 11, 2, QT_TRANSLATE_NOOP("Menu", "로그 분석"), QUrl("qrc:/kgc/icons/menu/logs.svg"));
    registerPlaceholder("esc", 12, 3, QT_TRANSLATE_NOOP("Menu", "ESC 설정"), QUrl("qrc:/kgc/icons/menu/esc.svg"));
    registerPlaceholder("elrs", 13, 3, QT_TRANSLATE_NOOP("Menu", "ELRS 설정"), QUrl("qrc:/kgc/icons/menu/elrs.svg"));
    registerPlaceholder("tracker", 14, 3, QT_TRANSLATE_NOOP("Menu", "안테나 트래커"), QUrl("qrc:/kgc/icons/menu/tracker.svg"));
}
// 시안(specs/ui/main-screen.html)의 순서대로 상단바·하단바 자리를 잡아 두고, 기능이 생기면 같은 id·순서로 바꿔 넣어요.
void registerBarPlaceholders(ui::TopbarSlot* topbar, ui::StatusChipSlot* chips)
{
    const auto top = [topbar](const char* id, int order, const char* area, int group, const char* labelKey,
                              const char* icon, bool iconOnly = false, const char* shape = "button") {
        const auto result = topbar->registerPlaceholder(id, order, area, group, labelKey, icon, iconOnly, shape);
        Q_ASSERT(result.has_value());
    };
    top("notify.bell", 15, "right", 7, QT_TRANSLATE_NOOP("Bar", "알림"), "bell", true);
    top("ai.panel", 16, "right", 7, QT_TRANSLATE_NOOP("Bar", "AI"), "sparkles", true);
    const auto chip = [chips](const char* id, int order, const char* side, const char* labelKey) {
        const auto result = chips->registerPlaceholder(id, order, side, labelKey);
        Q_ASSERT(result.has_value());
    };
    chip("vehicleInfo.gps", 2, "left", QT_TRANSLATE_NOOP("Bar", "GPS"));
    chip("vehicleInfo.compass", 3, "left", QT_TRANSLATE_NOOP("Bar", "나침반"));
    chip("vehicleInfo.imu", 4, "left", QT_TRANSLATE_NOOP("Bar", "IMU"));
    chip("vehicleInfo.baro", 5, "left", QT_TRANSLATE_NOOP("Bar", "기압계"));
    chip("vehicleInfo.rc", 6, "left", QT_TRANSLATE_NOOP("Bar", "RC"));
    chip("vehicleInfo.telemetry", 7, "left", QT_TRANSLATE_NOOP("Bar", "TLM"));
    chip("vehicleInfo.battery", 8, "left", QT_TRANSLATE_NOOP("Bar", "배터리"));
    chip("tracker.status", 9, "right", QT_TRANSLATE_NOOP("Bar", "트래커"));
    chip("gcsposition.gps", 10, "right", QT_TRANSLATE_NOOP("Bar", "GCS GPS"));
}
// 기체가 생길 때마다 기체별 서비스를 만들고, 화면 기여는 앱 시작 때 한 번 등록해요.
void registerParams(QObject* owner, ui::UiRegistry& registry, comm::links::LinkManager* links, vehicle::registry::VehicleRegistry* vehicles,
                    vehicle::safety::ArmedPolicy* policy, app::net::Http* http)
{
    auto* reconnect = new params::ParamRebootReconnect(*links, *vehicles, owner);
    QObject::connect(vehicles, &vehicle::registry::VehicleRegistry::vehicleAdded, owner, [policy, http, reconnect](vehicle::registry::Vehicle* added) {
        new params::ParamService(*added, *policy, *http, *reconnect, added);
    });
    params::registerUi(registry, *vehicles);
}
// 기체가 생길 때마다 비행 서비스를 만들어요. 같은 vehicleAdded에서 ParamService가 먼저 생기도록 registerParams 뒤에 불러요.
void registerFly(QObject* owner, ui::UiRegistry& registry, vehicle::registry::VehicleRegistry* vehicles,
                 vehicle::safety::ArmedPolicy* policy)
{
    QObject::connect(vehicles, &vehicle::registry::VehicleRegistry::vehicleAdded, owner, [policy](vehicle::registry::Vehicle* added) {
        new fly::FlyService(*added, *policy, added);
    });
    fly::registerUi(registry, *vehicles);
}
// 기체가 생길 때마다 미션 서비스를 만들고, 전역 편집기와 화면 기여는 앱 시작 때 한 번 만들어요. ParamService가 먼저 생기도록 registerFly 뒤에 불러요.
void registerMission(ui::UiRegistry& registry, vehicle::registry::VehicleRegistry* vehicles, vehicle::safety::ArmedPolicy* policy)
{
    QObject::connect(vehicles, &vehicle::registry::VehicleRegistry::vehicleAdded, vehicles, [policy](vehicle::registry::Vehicle* added) {
        new mission::MissionService(*added, *policy, added);
    });
    mission::registerUi(registry, *new mission::MissionEditor(*vehicles, vehicles));   // 편집기는 등록부를 참조하므로 FlyController처럼 등록부를 부모로 둬 등록부보다 오래 살지 않아요.
}
// 플러그인 서비스를 만들고 화면 기여를 등록한 뒤 폴더를 읽어 목록만 채워요. 플러그인 코드는 이벤트 루프의 첫 맥박에서 시작해요(--no-plugins면 읽기만 해요).
void registerAddon(QObject* owner, ui::UiRegistry& registry, vehicle::registry::VehicleRegistry* vehicles,
                   vehicle::safety::ArmedPolicy* policy, app::net::Http* http, app::scheduler::Scheduler* scheduler,
                   app::i18n::Translator& translator, const app::boot::BootOptions& boot)
{
    auto* service = new addon::AddonService({*vehicles, *policy, *http, *scheduler, translator, !boot.noPlugins, boot.githubHost}, owner);
    addon::registerUi(registry, *service);
    service->start();
}
// 전역 부분이 없는 기체별 모듈도 기체가 없을 때부터 화면 기여가 있어 앱 시작 때 한 번 등록해요(BASE §2).
void registerVehicleViews(QObject* owner, ui::UiRegistry& registry, vehicle::registry::VehicleRegistry& vehicles)
{
    vehicleInfo::registerUi(registry, vehicles);
    logs::registerUi(registry, *new logs::LogsViewer(owner));
    preflight::registerUi(registry);
}
}
Composition::Composition(QQmlEngine& engine, appSettings::AppInfo info, app::i18n::Translator& translator,
                         app::log::LogFeed& feed, const app::boot::BootOptions& boot)
    : QObject(&engine), engine_(engine)
{
    initKgcResources();
    // 첫 자식이라 맨 먼저 지워져요: 플러그인 엔진·패널 창이 등록부·기체·Http·Scheduler보다 먼저 가요.
    auto* addonLifetime = new QObject(this);
    auto registry = createUiRegistry(this, engine, translator);
    auto* shellService = new shell::ShellService(translator, this);
    auto* appSettingsService = new appSettings::AppSettingsService(std::move(info), translator, this);
    shell::registerUi(registry, *shellService);
    appSettings::registerUi(registry, *appSettingsService);
    auto* referenceService = new reference::ReferenceService(this);
    reference::registerUi(registry, *referenceService);
    auto* galleryService = new uiGallery::UiGalleryService(this);
    uiGallery::registerUi(registry, *galleryService);
    auto* appLogService = new analyze::AppLogService(feed, this);
    analyze::registerUi(registry, *appLogService);
    auto* secondPanelService = new secondPanel::SecondPanelService(this);
    secondPanel::registerUi(registry, *secondPanelService);
    // 서비스가 포트·링크·HTTP보다 먼저 정리되어 임대 해제와 프로세스 정지 때도 의존 객체가 살아 있게 해요.
    auto* flashLifetime = new QObject(this);
    auto* sitlLifetime = new QObject(this);
    auto* mapLifetime = new QObject(this);
    auto* scheduler = new app::scheduler::Scheduler(this);
    auto* ports = new comm::rawport::PortRegistry(this);
    auto* links = new comm::links::LinkManager(*scheduler, *ports, boot.extraSerial, this);
    new vehicle::outbound::LinkHeartbeat(*links, *scheduler, this);
    auto* vehicles = new vehicle::registry::VehicleRegistry(*links, *scheduler, this);
    auto* linkService = new link::LinkService(*links, *vehicles, *scheduler, this);
    link::registerUi(registry, *linkService);
    auto* http = new app::net::Http(this);
    auto* policy = new vehicle::safety::ArmedPolicy(*vehicles);
    auto* flashService = new fcFlash::FcFlashService(*links, *vehicles, *policy, *ports, *http, *scheduler, flashLifetime);
    connect(flashService, &QObject::destroyed, this, [policy] { delete policy; });
    fcFlash::registerUi(registry, *flashService);
    sitl::registerUi(registry, *new sitl::SitlService(*links, *http, sitlLifetime));
    map::registerUi(registry, *new map::MapService(*http, *vehicles, translator, boot.tileHost, mapLifetime));
    registerParams(this, registry, links, vehicles, policy, http);
    registerFly(this, registry, vehicles, policy);
    registerMission(registry, vehicles, policy);
    registerAddon(addonLifetime, registry, vehicles, policy, http, scheduler, translator, boot);
    registerVehicleViews(this, registry, *vehicles);
    registerPlaceholders(&registry.panels);
    registerBarPlaceholders(&registry.topbar, &registry.statusChips);
    connect(&translator, &app::i18n::Translator::languageChanged, &engine, &QQmlEngine::retranslate);
}
QQuickWindow* Composition::loadShell()
{
    QQmlComponent component(&engine_, QUrl("qrc:/qt/qml/Kgc/Shell/Shell.qml"));
    auto* object = component.create();
    auto* window = qobject_cast<QQuickWindow*>(object);
    if (!window) { delete object; return nullptr; }
    window->QObject::setParent(&engine_);
    connect(window, &QQuickWindow::closing, qApp, &QCoreApplication::quit);
    window->show();
    return window;
}
// 기능 api를 아는 곳은 조립 하나라서, main은 이 함수로만 경고 출처를 받아요.
QStringList Composition::logGuardPrefixes()
{
    return analyze::AppLogService::loopGuardPrefixes();
}
}
