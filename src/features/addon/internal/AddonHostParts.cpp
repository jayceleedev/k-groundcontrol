// [0.8.0 1.12 4.2 4.8 4.9 4.10 4.11 4.12] specs/features/0.8.0-addon-code.md
#include "AddonHostPrivate.h"
#include "AddonEngine.h"
#include "Events.h"
#include "PluginCatalog.h"
#include "ProblemLog.h"
#include "Watchdog.h"
#include <kgc/addon/ModuleId.h>
#include <kgc/app/log/Log.h>
#include <QCoreApplication>
#include <QFileInfo>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQuickItem>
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
}

AddonEngine* AddonHost::Private::createEngine(AddonHost& host, const QString& name)
{
    const Found found = scanned.value(name);
    EngineSetup setup;
    setup.id = name;
    setup.folder = QFileInfo(found.folder).canonicalFilePath();
    setup.panel = found.manifest ? found.manifest->panel : QString();
    setup.background = found.manifest ? found.manifest->background : QString();
    setup.qtQmlDir = qtQmlDir;
    setup.storageDir = recordsDir.isEmpty() ? QString() : recordsDir + QLatin1Char('/') + name + QStringLiteral("/storage");
    setup.report = [this, name](const QString& kind, const QString& file, int line, const QString& text) {
        report(name, kind, file, line, text);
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
    emit host.engineCreated(engine->engine(), name);   // E8: Addon 객체와 Theme이 첫 QML보다 먼저 있어요
    // 그 불러오기의 load 문제가 "불러온 뒤"에 들도록 부분보다 먼저 표시해요.
    problems->markLoaded(name);
    return engine;
}

bool AddonHost::Private::startOne(AddonHost& host, const QString& name)
{
    const PluginRecord* record = catalog->find(name);
    if (!enabled || !record || !record->found.manifest || record->found.manifest->background.isEmpty()) return false;
    if (stateFor(record->found) != PluginState::Ready) return false;
    const QString version = record->found.manifest->version;
    AddonEngine* engine = engines.value(name);
    if (!engine) engine = createEngine(host, name);
    const bool created = engine->createPart(Part::Background) != nullptr;
    if (stopWorker(host, name)) return false;
    refreshState(name);
    if (created) KGC_LOG_INFO(kCategory, AddonEvent::PluginStarted, "Plugin started: %1 %2", name, version);
    return created;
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
    // 창은 C++ 소유(JS가 지우지 못하게)이고 아직 보이지 않아요. 셸의 WindowContainer가 붙이고 보여요.
    auto* window = new QQuickWindow;
    window->setObjectName(QStringLiteral("runtimePanelWindow_addon:") + name);
    QQmlEngine::setObjectOwnership(window, QQmlEngine::CppOwnership);
    QQuickItem* frame = addonPanelFrame(engine->engine(), window);
    if (!frame || !engine->createPart(Part::Panel, frame)) {
        delete frame;
        delete window;
        return nullptr;
    }
    // 셸이 아직 창을 받지 않았으므로 떼기 요청 없이 뿌리·틀 → 창을 지우고 멈춰요(셸은 오류 카드).
    if (engine->hasWorker()) {
        engine->releasePart(Part::Panel);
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
    delete window.data();
    PluginRecord* record = d_->catalog->find(name);
    if (record) record->panelOpen = false;
    const bool background = record && record->found.manifest && !record->found.manifest->background.isEmpty();
    if (engine && !background) stop(name, StopReason::PanelClosed);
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
        delete window.data();
    }
    // 3: 백그라운드 뿌리, 5: 감시에서 빼기, 6·7: 테마 떼기와 엔진 지우기(WorkerScript면 붙잡기).
    engine->releasePart(Part::Background);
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
        delete engine;
    }
    if (reason == StopReason::Unresponsive || reason == StopReason::WorkerScript || reason == StopReason::Window)
        d_->stopped.insert(name);
    KGC_LOG_INFO(kCategory, AddonEvent::PluginStopped, "Plugin stopped: %1, %2", name, stopWord(reason));
    // 다시 읽기는 목록을 통째로 다시 만들고, 앱 끝에는 목록을 다시 그릴 화면이 없어요.
    if (reason != StopReason::Reload && reason != StopReason::Exit) d_->refreshState(name);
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
}
