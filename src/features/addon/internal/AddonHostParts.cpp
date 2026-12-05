// [0.8.0 4.8 4.10 4.12] specs/features/0.8.0-addon-code.md
// [0.8.0 4.12 5.4.6] specs/features/0.8.0-addon-code.md
// [0.8.0 6.7-15 T38] specs/features/0.8.0-addon.md
// [0.8.0 5.3] specs/features/0.8.0-addon-code.md
// [0.8.0 3.1 4.5 4.6 4.15 4.17] specs/features/0.8.0-addon-code.md
// [0.8.0 1.12 4.2 4.8 4.9 4.10 4.11 4.12] specs/features/0.8.0-addon-code.md
#include "AddonHostPrivate.h"
#include "AddonEngine.h"
#include "ConsoleTap.h"
#include "Events.h"
#include "MessageHub.h"
#include "PluginCommands.h"
#include "PluginCatalog.h"
#include "ProblemLog.h"
#include "ShortcutMatch.h"
#include "Watchdog.h"
#include "WindowGuard.h"
#include <kgc/addon/ModuleId.h>
#include <kgc/app/log/Log.h>
#include <kgc/app/log/LogSink.h>
#include <QCoreApplication>
#include <QFileInfo>
#include <QFontDatabase>
#include <QGuiApplication>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
#include <QStyleHints>
#include <functional>
namespace kgc::addon {
namespace {
// 패널 창의 틀이에요. 플러그인 엔진의 Theme으로 팔레트·글꼴·바탕을 맞춰 테마·배율을 바꾸면 함께 바뀌어요.
// 단색 테마는 앱 패널 머리줄과 같은 surface, 유리 테마는 자식 창에서 비칠 수 없어 불투명한 window예요.
constexpr auto kPanelFrameQml = R"(import QtQuick
import QtQuick.Controls.Basic
import Kgc.Ui
Control {
    anchors.fill: parent
    padding: 0
    palette.window: Theme.glass ? Theme.window : Theme.surface
    palette.windowText: Theme.ink
    palette.base: Theme.surface
    palette.text: Theme.ink
    palette.button: Theme.surface
    palette.buttonText: Theme.ink
    palette.highlight: Theme.accent
    palette.highlightedText: Theme.accentInk
    palette.placeholderText: Theme.inkMuted
    font.family: Theme.fontFamily
    font.pixelSize: Theme.fontSize
    background: Rectangle { color: Theme.glass ? Theme.window : Theme.surface }
}
)";

// 틀을 플러그인 엔진에서 만들어 창의 contentItem에 붙여요. 주소는 가로채기가 허용하는 이름일 뿐 그런 자원은 없어요.
QQuickItem* addonPanelFrame(QQmlEngine* engine, QQuickWindow* window)
{
    QQmlComponent component(engine);
    component.setData(QByteArray(kPanelFrameQml), QUrl(QStringLiteral("qrc:/kgc-addon/PanelFrame.qml")));
    QObject* object = component.beginCreate(engine->rootContext());
    auto* frame = qobject_cast<QQuickItem*>(object);
    if (!frame) {
        if (object) component.completeCreate();
        delete object;
        return nullptr;
    }
    QQmlEngine::setObjectOwnership(frame, QQmlEngine::CppOwnership);
    frame->setParentItem(window->contentItem());
    component.completeCreate();
    return frame;
}

// 로그의 멈춘 까닭 낱말이에요(StopReason 차례).
QString stopWord(StopReason reason)
{
    switch (reason) {
    case StopReason::PanelClosed: return QStringLiteral("panel closed");
    case StopReason::Reload: return QStringLiteral("reload");
    case StopReason::Unresponsive: return QStringLiteral("not responding");
    case StopReason::WorkerScript: return QStringLiteral("WorkerScript");
    case StopReason::Window: return QStringLiteral("window");
    case StopReason::Off: return QStringLiteral("off");
    case StopReason::Update: return QStringLiteral("update");
    case StopReason::Removal: return QStringLiteral("removal");
    case StopReason::Exit: return QStringLiteral("exit");
    }
    return {};
}

// 프로세스 값 하나를 걸 때의 값으로 지켜요. 직접 연결이라 플러그인 코드로 돌아가기 전에 되돌리고, 되돌림이 낸 신호는 같은 값이라 지나가요.
template<class Sender, class Signal, class Get, class Set>
QMetaObject::Connection keepProcessValue(Sender* sender, Signal signal, QObject* context, Get get, Set set, const QString& name)
{
    return QObject::connect(sender, signal, context, [kept = get(), get, set, name] {
        if (get() == kept) return;
        set(kept);
        KGC_LOG_WARN(kCategory, AddonEvent::AppIdentityRestored, "Plugin changed app identity: %1", name);
    }, Qt::DirectConnection);
}

// 이름·판이에요. 앱 코드는 시작 뒤 이 값을 바꾸지 않으므로(조직 이름은 비어 있음) 바꾼 것은 플러그인이에요.
QList<QMetaObject::Connection> keepAppIdentity(QObject* context)
{
    auto* app = QCoreApplication::instance();
    QList<QMetaObject::Connection> kept;
    using App = QCoreApplication;
    kept << keepProcessValue(app, &App::applicationNameChanged, context, &App::applicationName, &App::setApplicationName, QStringLiteral("name"))
         << keepProcessValue(app, &App::applicationVersionChanged, context, &App::applicationVersion, &App::setApplicationVersion, QStringLiteral("version"))
         << keepProcessValue(app, &App::organizationNameChanged, context, &App::organizationName, &App::setOrganizationName, QStringLiteral("organization"))
         << keepProcessValue(app, &App::organizationDomainChanged, context, &App::organizationDomain, &App::setOrganizationDomain, QStringLiteral("domain"));
    // 표시 이름은 따로 정하지 않으면 이름을 따라가서 플러그인이 이름만 바꿔도 여기가 이름 지킴보다 먼저 불려요. 그때도 다르면 되돌리고 줄을 남겨요(§4.17).
    kept << keepProcessValue(qGuiApp, &QGuiApplication::applicationDisplayNameChanged, context, &QGuiApplication::applicationDisplayName,
                             &QGuiApplication::setApplicationDisplayName, QStringLiteral("displayName"));
    return kept;
}

// QML이 쓸 수 있는(WRITE가 있는) 스타일 힌트 여섯이에요. 색 구성은 요청을 지워 운영체제의 것으로 돌리고, 그 뒤 값이
// 다르면 플러그인의 요청이었어요(운영체제가 바꾼 것이면 아무것도 바뀌지 않아 줄도 없어요).
QList<QMetaObject::Connection> keepStyleHints(QObject* context)
{
    QStyleHints* hints = QGuiApplication::styleHints();
    QList<QMetaObject::Connection> kept;
    using H = QStyleHints;
    kept << keepProcessValue(hints, &H::showShortcutsInContextMenusChanged, context, std::bind_front(&H::showShortcutsInContextMenus, hints),
                             std::bind_front(&H::setShowShortcutsInContextMenus, hints), QStringLiteral("showShortcutsInContextMenus"))
         << keepProcessValue(hints, &H::contextMenuTriggerChanged, context, std::bind_front(&H::contextMenuTrigger, hints),
                             std::bind_front(&H::setContextMenuTrigger, hints), QStringLiteral("contextMenuTrigger"))
         << keepProcessValue(hints, &H::useHoverEffectsChanged, context, std::bind_front(&H::useHoverEffects, hints),
                             std::bind_front(&H::setUseHoverEffects, hints), QStringLiteral("useHoverEffects"))
         << keepProcessValue(hints, &H::mouseQuickSelectionThresholdChanged, context, std::bind_front(&H::mouseQuickSelectionThreshold, hints),
                             std::bind_front(&H::setMouseQuickSelectionThreshold, hints), QStringLiteral("mouseQuickSelectionThreshold"))
         << keepProcessValue(hints, &H::toolTipWakeUpDelayChanged, context, std::bind_front(&H::toolTipWakeUpDelay, hints),
                             std::bind_front(&H::setToolTipWakeUpDelay, hints), QStringLiteral("toolTipWakeUpDelay"));
    kept << QObject::connect(hints, &QStyleHints::colorSchemeChanged, context, [hints](Qt::ColorScheme scheme) {
        hints->unsetColorScheme();
        if (hints->colorScheme() != scheme)
            KGC_LOG_WARN(kCategory, AddonEvent::AppIdentityRestored, "Plugin changed app identity: %1", QStringLiteral("colorScheme"));
    }, Qt::DirectConnection);
    return kept;
}
}

AddonEngine* AddonHost::Private::createEngine(AddonHost& host, const QString& name)
{
    const Found found = scanned.value(name);
    EngineSetup setup;
    setup.id = name;
    setup.folder = QFileInfo(found.folder).canonicalFilePath();
    setup.panel = found.manifest ? found.manifest->panel : QString();
    setup.background = found.manifest ? found.manifest->background : QString();
    setup.mapLayer = found.manifest ? found.manifest->mapLayer : QString();
    setup.qtQmlDir = qtQmlDir;
    setup.storageDir = recordsDir.isEmpty() ? QString() : recordsDir + QLatin1Char('/') + name + QStringLiteral("/storage");
    // 앱 끝에 남긴 엔진(일꾼이 돎)은 AddonHost보다 오래 살 수 있어 그 뒤의 경고는 버려요.
    setup.report = [this, alive = alive, name](const QString& kind, const QString& file, int line, const QString& text) {
        if (*alive) report(name, kind, file, line, text);
    };
    setup.requests = [sink = requestSink](const kgc::app::net::QmlRequest& request) {
        QMetaObject::invokeMethod(QCoreApplication::instance(), [sink, request] {
            if (*sink) (*sink)(request);
        }, Qt::QueuedConnection);
    };
    auto* engine = new AddonEngine(std::move(setup), *watchdog, &host);   // E1~E7
    engines.insert(name, engine);
    if (PluginRecord* record = catalog->find(name)) record->engine = engine->engine();
    QObject::connect(engine, &AddonEngine::destroying, &host, &AddonHost::engineDestroying, Qt::DirectConnection);
    // §4.12 6: 테마를 뗀 바로 뒤, 엔진을 지우거나 붙잡기 전이에요. 운영체제와 같은 색 구성 요청은 신호가 없어 남으므로 엔진마다 지워요(§4.17).
    QObject::connect(engine, &AddonEngine::destroying, &host, [] { QGuiApplication::styleHints()->unsetColorScheme(); }, Qt::DirectConnection);
    emit host.engineCreated(engine->engine(), name);   // E8: Addon 객체와 Theme이 첫 QML보다 먼저 있어요
    // E9: 단축키는 등록할 때 판정을 복사하므로 플러그인 QML이 돌기 전에 감싼 판정을 깔아요.
    ensureShortcutMatch([&host](const QQmlEngine* other) { return host.isPluginEngine(other); });
    // 그 불러오기의 load 문제가 "불러온 뒤"에 들도록 부분보다 먼저 표시해요.
    problems->markLoaded(name);
    return engine;
}

bool AddonHost::Private::startOne(AddonHost& host, const QString& name)
{
    // background나 mapLayer가 있는 플러그인만 여기서 시작해요(패널만 있으면 누를 때예요).
    const PluginRecord* record = catalog->find(name);
    if (!enabled || !record || !record->found.manifest || stateFor(record->found) != PluginState::Ready) return false;
    const Manifest manifest = *record->found.manifest;
    if (manifest.background.isEmpty() && manifest.mapLayer.isEmpty()) return false;
    AddonEngine* engine = engines.contains(name) ? engines.value(name) : createEngine(host, name);
    const bool background = engine->createPart(Part::Background) != nullptr;
    if (engine->engine()->isInterrupted()) return false;   // 감시가 끊은 시작(응답 없음으로 멈출 것)이면 다른 부분·시작 줄 없이 다음 플러그인으로 가요(§4.8 ④)
    const bool layer = startLayer(host, name, *engine);
    if (stopWorker(host, name)) return false;
    refreshState(name);
    if (background || layer) KGC_LOG_INFO(kCategory, AddonEvent::PluginStarted, "Plugin started: %1 %2", name, manifest.version);
    return background || layer;
}

bool AddonHost::Private::stopWorker(AddonHost& host, const QString& name)
{
    // WorkerScript의 스레드가 생긴 엔진은 붙잡아요(일꾼이 도는 엔진을 지우면 일꾼이 끝날 때까지 멈춰요).
    const AddonEngine* engine = engines.value(name);
    if (!engine || !engine->hasWorker()) return false;
    report(name, QStringLiteral("runtime"), {}, 0, QStringLiteral("WorkerScript is not available to plugins: stopped"));
    KGC_LOG_WARN(kCategory, AddonEvent::PluginWorkerRefused, "Plugin WorkerScript refused: %1", name);
    host.stop(name, StopReason::WorkerScript);
    return true;
}

void AddonHost::Private::releaseParked(bool exiting)
{
    for (AddonEngine* engine : std::exchange(parked, {})) {
        if (engine->workerFinished()) {
            delete engine;
        } else if (!exiting) {
            parked.append(engine);
        } else {
            // 일꾼이 도는 엔진을 지우면 일꾼이 끝날 때까지 멈춰요. 앱 끝에는 그대로 두고 알리기만 해요.
            const QString id = engine->engine() ? engine->engine()->objectName().mid(QStringLiteral("addon:").size()) : QString();
            KGC_LOG_WARN(kCategory, AddonEvent::PluginEngineLeaked, "Plugin engine left at exit: %1, worker still running", id);
            engine->setParent(nullptr);
        }
    }
}

void AddonHost::startParts()
{
    // 첫 맥박에 불려요: 감시가 이미 켜져 있어 시작하자마자 도는 플러그인도 끊을 수 있어요.
    d_->partsStarted = true;
    if (!d_->enabled) return;
    for (const PluginRecord& record : d_->catalog->records()) d_->startOne(*this, record.found.folderName);
}

QQuickWindow* AddonHost::openPanel(const QString& name)
{
    const PluginRecord* record = d_->catalog->find(name);
    if (!d_->enabled || !record || !record->found.manifest || record->found.manifest->panel.isEmpty()) return nullptr;
    const PluginState state = d_->stateFor(record->found);
    if (state != PluginState::Ready && state != PluginState::Running) return nullptr;
    if (QQuickWindow* open = d_->windows.value(name)) return open;
    AddonEngine* engine = d_->engines.value(name);
    if (!engine) engine = d_->createEngine(*this, name);
    ensureShortcutMatch([this](const QQmlEngine* other) { return isPluginEngine(other); });   // 엔진이 있어도 E9는 다시 봐요
    // 창은 C++ 소유(JS가 지우지 못하게)이고 아직 보이지 않아요. 셸의 WindowContainer가 붙이고 보여요.
    auto* window = new QQuickWindow;
    window->setObjectName(QStringLiteral("runtimePanelWindow_addon:") + name);
    QQmlEngine::setObjectOwnership(window, QQmlEngine::CppOwnership);
    // 틀보다 먼저 창 지킴에 알려요: 이 창의 사건이 그 플러그인 것으로 적히고 초점·모달을 지켜요.
    d_->windowGuard->notePanelWindow(name, window, engine->engine());
    QQuickItem* frame = addonPanelFrame(engine->engine(), window);
    if (!frame || !engine->createPart(Part::Panel, frame)) {
        delete frame;
        d_->windowGuard->forgetPanelWindow(window);
        delete window;
        return nullptr;
    }
    // 셸이 아직 창을 받지 않았으므로 떼기 요청 없이 뿌리·틀 → 창을 지우고 멈춰요(셸은 오류 카드).
    if (engine->hasWorker()) {
        engine->releasePart(Part::Panel);
        d_->windowGuard->forgetPanelWindow(window);
        delete window;
        d_->stopWorker(*this, name);
        return nullptr;
    }
    d_->windows.insert(name, window);
    if (PluginRecord* opened = d_->catalog->find(name)) opened->panelOpen = true;
    return window;
}

void AddonHost::closePanel(const QString& name)
{
    // 셸이 이미 컨테이너를 숨기고 window = null로 둔 뒤예요: 뿌리·틀 → 창 → (패널만 있으면) 엔진 차례예요.
    QPointer<QQuickWindow> window = d_->windows.take(name);
    AddonEngine* engine = d_->engines.value(name);
    if (engine) engine->releasePart(Part::Panel);
    if (d_->windowGuard) d_->windowGuard->forgetPanelWindow(window);
    delete window.data();
    PluginRecord* record = d_->catalog->find(name);
    if (record) record->panelOpen = false;
    const bool keep = record && record->found.manifest   // 백그라운드나 지도 레이어가 있으면 엔진은 계속 돌아요
                      && (!record->found.manifest->background.isEmpty() || !record->found.manifest->mapLayer.isEmpty());
    if (engine && !keep) stop(name, StopReason::PanelClosed);
}

void AddonHost::stop(const QString& name, StopReason reason)
{
    AddonEngine* engine = d_->engines.value(name);
    if (!engine) return;
    // 1·2: 열린 패널은 셸이 먼저 떼어 낸 뒤 뿌리·틀 → 창 차례로 지워요.
    if (QPointer<QQuickWindow> window = d_->windows.take(name)) {
        emit panelReleasing(name);
        // 앱 끝에는 셸 QML이 돌지 않아 떼기 요청에 아무도 창을 숨기지 않으므로 스스로 숨겨요(코드 §1.12).
        // 셸이 이미 숨긴 창이면 아무 일도 없어요.
        if (window) window->hide();
        engine->releasePart(Part::Panel);
        if (d_->windowGuard) d_->windowGuard->forgetPanelWindow(window);
        delete window.data();
    }
    // 3: 지도 레이어·백그라운드 뿌리와 남은 구독·묶음(5.3-11), 5: 감시에서 빼기, 6·7: 테마 떼기·색 구성 요청 지우기(destroying에 이음)와 엔진 지우기(WorkerScript면 붙잡기).
    d_->releaseLayer(*this, name, *engine);
    engine->releasePart(Part::Background);
    d_->messages->forget(name);
    // 4: 명령 큐를 결과 없이 멈추고 바꾼 스트림을 되돌려요(앱 끝이면 곧바로 보내요). Addon 표면은 6의 engineDestroying에서 닫혀요.
    d_->commands->stop(name, reason == StopReason::Exit);
    if (d_->watchdog) d_->watchdog->remove(name);
    d_->engines.remove(name);
    if (PluginRecord* record = d_->catalog->find(name)) {
        record->panelOpen = false;
        record->engine = nullptr;
    }
    if (reason == StopReason::WorkerScript) {
        engine->park();
        d_->parked.append(engine);
    } else {
        engine->stop();
    }
    if (reason == StopReason::Unresponsive || reason == StopReason::WorkerScript || reason == StopReason::Window)
        d_->stopped.insert(name);
    KGC_LOG_INFO(kCategory, AddonEvent::PluginStopped, "Plugin stopped: %1, %2", name, stopWord(reason));
    // 다시 읽기는 곧이어 "오류"를 0부터 세므로, 지우며 돈 QML(onDestruction)이 큐에 넣은 console·요청·가로채기 보고를 먼저 받아요.
    // 목록은 다시 읽기가 통째로 다시 만들고 앱 끝에는 다시 그릴 화면이 없어, 그 둘은 상태를 다시 쓰지 않아요.
    if (reason == StopReason::Reload) QCoreApplication::sendPostedEvents(QCoreApplication::instance(), QEvent::MetaCall);
    else if (reason != StopReason::Exit) d_->refreshState(name);
    // 가로채기 보고는 엔진 객체의 다리(relay)를 거쳐 닿고 그 소멸자가 다리를 끊어요. 그래서 엔진 객체는 위에서 보고를 받은 뒤에 지워요.
    if (reason != StopReason::WorkerScript) delete engine;
}

void AddonHost::checkEngines()
{
    // 맥박마다 봐요: 부분을 만든 뒤에 생긴 WorkerScript도 잡아요.
    for (const QString& name : d_->engines.keys()) d_->stopWorker(*this, name);
}

bool AddonHost::isPluginEngine(const QQmlEngine* engine) const
{
    if (!engine) return false;
    if (!pluginOf(engine).isEmpty()) return true;
    return std::ranges::any_of(d_->parked, [engine](const AddonEngine* parked) { return parked->engine() == engine; });
}

QString AddonHost::pluginOf(const QQmlEngine* engine) const
{
    if (!engine) return {};
    for (auto it = d_->engines.cbegin(); it != d_->engines.cend(); ++it) {
        if (it.value()->engine() == engine) return it.key();
    }
    return {};
}

void AddonHost::Private::installGuards(AddonHost& host)
{
    // ① console 탭: 플러그인 파일의 console.warn·error는 큐로 GUI 스레드에 넘겨 문제로 남겨요.
    *consoleSink = [this](const QString& id, const QString& file, int line, const QString& text) {
        report(id, QStringLiteral("console"), file, line, text);
    };
    consoleTap = std::make_shared<ConsoleTap>([sink = consoleSink](const QString& id, const QString& file, int line, const QString& text) {
        QMetaObject::invokeMethod(QCoreApplication::instance(), [sink, id, file, line, text] {
            if (*sink) (*sink)(id, file, line, text);
        }, Qt::QueuedConnection);
    });
    kgc::app::log::LogSink::setQtMessageTap([tap = consoleTap](QtMsgType type, const QMessageLogContext& context, const QString& text) {
        return tap->take(type, context, text);
    });
    // ② 창 지킴: 감시보다 먼저 생기므로 사건 표시는 감시가 생긴 뒤부터 넘겨요.
    windowGuard = new WindowGuard([&host](const QQmlEngine* engine) { return host.pluginOf(engine); },
        [this](const QString& id, const QString& kind, const QString& text) { report(id, kind, {}, 0, text); },
        [&host](const QString& id) { host.stop(id, StopReason::Window); },
        [this](const QQmlEngine* engine) { if (watchdog) watchdog->noteDelivery(engine); }, &host);
    windowGuard->install();
    // ③ 감시 ④ 프로세스 값 지킴
    startWatchdog(host);
    guardProcessValues(host);
}

void AddonHost::Private::removeGuards()
{
    if (!consoleTap) return;
    kgc::app::log::LogSink::setQtMessageTap({});
    consoleTap->flush();
    for (const QMetaObject::Connection& connection : std::exchange(processGuards, {})) QObject::disconnect(connection);
    windowGuard->uninstall();
    dropShortcutMatch();
}

void AddonHost::Private::guardProcessValues(AddonHost& host)
{
    processGuards << keepAppIdentity(&host) << keepStyleHints(&host);
    // 글꼴: 앱은 응용 글꼴을 쓰지 않아요. Qt는 글꼴을 표에 넣은 바로 뒤 이 신호를 내므로 플러그인 글꼴로 앱 글이 그려지는 때가 없어요.
    // 지우기가 낸 신호는 같은 처리기로 다시 오고 지울 글꼴이 없어 지나가요.
    processGuards << QObject::connect(qGuiApp, &QGuiApplication::fontDatabaseChanged, &host, [this] {
        QStringList families;
        for (int id = 0;; ++id) {
            const QStringList at = QFontDatabase::applicationFontFamilies(id);
            if (at.isEmpty()) break;
            families << at;
        }
        if (!QFontDatabase::removeAllApplicationFonts()) return;
        const QString names = families.join(QStringLiteral(", "));
        if (fontsLogged.contains(names)) return;
        fontsLogged.insert(names);
        KGC_LOG_WARN(kCategory, AddonEvent::PluginFontRemoved, "Plugin font removed: %1", names);
    }, Qt::DirectConnection);
}
}
