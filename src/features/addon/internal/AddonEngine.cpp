// [0.8.0 3.5 4.10] specs/features/0.8.0-addon-code.md
// [0.8.0 4.2 4.3 4.4 4.11 4.12] specs/features/0.8.0-addon-code.md
#include "AddonEngine.h"
#include "UrlPolicy.h"
#include "Watchdog.h"
#include <QCoreApplication>
#include <QPointer>
#include <QQmlComponent>
#include <QQmlContext>
#include <QQmlEngine>
#include <QQmlError>
#include <QQmlNetworkAccessManagerFactory>
#include <QQuickItem>
#include <QThread>
#include <algorithm>
#include <array>
#include <atomic>
#include <utility>
namespace kgc::addon {
namespace {
// 가로채기가 막은 주소의 문제 종류와 글이에요(코드 스펙 §4.3의 표).
std::pair<QString, QString> blockedProblem(UrlVerdict verdict, bool code)
{
    const QString kind = code ? QStringLiteral("load") : QStringLiteral("runtime");
    switch (verdict) {
    case UrlVerdict::BlockAppModule:
    case UrlVerdict::BlockAddonUi:
    case UrlVerdict::BlockQtModule: return {kind, QStringLiteral("Module not available to plugins: %1")};
    case UrlVerdict::BlockOutside: return {kind, QStringLiteral("File outside the plugin folder refused: %1")};
    case UrlVerdict::BlockNativeQmldir: return {QStringLiteral("load"), QStringLiteral("Native qmldir refused: %1")};
    default: return {QStringLiteral("network"), QStringLiteral("Request refused: %1")};
    }
}

// 가로채기는 형 적재 스레드에서도 불려요. 다른 스레드는 이 묶음의 shared_ptr만 복사하고,
// 안의 함수는 GUI 스레드에서만 읽고 바꿔요(AddonEngine이 지워질 때 비워요).
struct EngineRelay {
    std::function<void(const QUrl& url, UrlVerdict verdict, bool code)> blocked;
};

// 부분마다 만든 뿌리와 그 문맥이에요. 패널은 틀(Control)도 함께 지워요.
struct PartSlot {
    QPointer<QObject> root;
    QPointer<QQmlContext> context;
    QPointer<QQuickItem> frame;
};
}

struct AddonEngine::Private {
    Private(EngineSetup value, Watchdog& dog) : setup(std::move(value)), watchdog(dog) {}
    EngineSetup setup;
    Watchdog& watchdog;
    QQmlEngine* engine = nullptr;
    std::shared_ptr<std::atomic<bool>> closed = std::make_shared<std::atomic<bool>>(false);
    std::shared_ptr<EngineRelay> relay = std::make_shared<EngineRelay>();
    std::array<PartSlot, 3> parts;
    bool loading = false;
    bool parked = false;

    QString fileOf(Part part) const
    {
        switch (part) {
        case Part::Panel: return setup.panel;
        case Part::Background: return setup.background;
        case Part::Layer: return setup.mapLayer;
        }
        return {};
    }

    void reportErrors(const QQmlComponent& component) const
    {
        for (const QQmlError& error : component.errors())
            setup.report(QStringLiteral("load"), error.url().toString(), error.line(), error.description());
    }

    // 부분의 뿌리를 만들어요. 틀린 뿌리는 completeCreate 뒤 지우고 문제를 남겨요(§3.5).
    QObject* createRoot(Part part, const QString& file, QQuickItem* parentItem)
    {
        QQmlComponent component(engine, QUrl::fromLocalFile(setup.folder + QLatin1Char('/') + file), QQmlComponent::PreferSynchronous);
        if (!component.isReady()) {
            reportErrors(component);
            return nullptr;
        }
        auto* context = new QQmlContext(engine->rootContext(), engine);
        QObject* root = component.beginCreate(context);
        if (!root) {
            reportErrors(component);
            delete context;
            return nullptr;
        }
        auto* item = qobject_cast<QQuickItem*>(root);
        // 지도 레이어의 뿌리는 MapShapes여야 해요. internal/은 그 형(ui/surface/)을 include하지 않으므로 이름으로 봐요.
        const bool wrongRoot = (part == Part::Panel && !item) || (part == Part::Layer && !root->inherits("kgc::addon::MapShapes"));
        if (wrongRoot) {
            component.completeCreate();
            delete root;
            delete context;
            const QString text = part == Part::Panel ? QStringLiteral("Root must be an Item: %1") : QStringLiteral("Root must be a MapShapes: %1");
            setup.report(QStringLiteral("load"), {}, 0, text.arg(file));
            return nullptr;
        }
        // QQuickControl은 비공개 형이라 틀의 contentItem 속성으로 둬요(틀의 자식으로만 두면 크기가 맞지 않아요).
        if (part == Part::Panel && parentItem) parentItem->setProperty("contentItem", QVariant::fromValue<QQuickItem*>(item));
        component.completeCreate();
        QQmlEngine::setObjectOwnership(root, QQmlEngine::CppOwnership);
        parts[static_cast<std::size_t>(part)] = {root, context, part == Part::Panel ? parentItem : nullptr};
        return root;
    }

    void releaseAll()
    {
        for (PartSlot& slot : parts) {
            delete slot.root.data();
            delete slot.context.data();
            delete slot.frame.data();
            slot = {};
        }
    }
};

AddonEngine::AddonEngine(EngineSetup setup, Watchdog& watchdog, QObject* parent)
    : QObject(parent), d_(std::make_unique<Private>(std::move(setup), watchdog))
{
    const EngineSetup& s = d_->setup;
    auto* engine = new QQmlEngine;   // E1: 부모 없음, AddonEngine이 지워요
    d_->engine = engine;
    engine->setObjectName(QStringLiteral("addon:") + s.id);
    // E2: 그 엔진의 경고는 모두 그 플러그인의 문제예요(불러오는 중이면 load).
    engine->setOutputWarningsToStandardError(false);
    connect(engine, &QQmlEngine::warnings, this, [this](const QList<QQmlError>& warnings) {
        const QString kind = d_->loading ? QStringLiteral("load") : QStringLiteral("runtime");
        for (const QQmlError& warning : warnings) d_->setup.report(kind, warning.url().toString(), warning.line(), warning.description());
    });
    // E3: 기본 목록(앱 폴더, QML_IMPORT_PATH)을 바꿔 써서 환경 변수로 모듈을 끼워 넣지 못하게 해요.
    engine->setImportPathList({QStringLiteral("qrc:/qt/qml"), s.qtQmlDir});
    // E4: 막은 주소는 GUI 스레드에서 문제로 남겨요.
    d_->relay->blocked = [this](const QUrl& url, UrlVerdict verdict, bool code) {
        const auto [kind, text] = blockedProblem(verdict, code);
        d_->setup.report(kind, {}, 0, text.arg(url.toString()));
    };
    auto relay = d_->relay;
    auto* interceptor = new AddonUrlInterceptor(s.folder, s.qtQmlDir, [relay](const QUrl& url, UrlVerdict verdict, bool code) {
        QMetaObject::invokeMethod(QCoreApplication::instance(), [relay, url, verdict, code] {
            if (relay->blocked) relay->blocked(url, verdict, code);
        }, Qt::QueuedConnection);
    });
    engine->addUrlInterceptor(interceptor);
    // E5: https만 통과하는 공장이에요. 붙잡기가 closed를 참으로 둬요.
    QQmlNetworkAccessManagerFactory* factory = kgc::app::net::createQmlNetworkFactory(s.id, s.requests, d_->closed).release();
    engine->setNetworkAccessManagerFactory(factory);
    // E6: LocalStorage는 막혀 있지만 다른 곳에 쓰지 않게 정해 둬요.
    if (!s.storageDir.isEmpty()) engine->setOfflineStoragePath(s.storageDir);
    // 엔진은 가로채기·공장을 소유하지 않아요. 엔진이 지워진 뒤에 지워야 엔진이 지워지며 부르지 않아요.
    connect(engine, &QObject::destroyed, [interceptor, factory] {
        delete interceptor;
        delete factory;
    });
    // E7: QML이 한 줄 돌기 전에 감시에 들어요.
    watchdog.add(s.id, engine);
}

AddonEngine::~AddonEngine()
{
    d_->relay->blocked = nullptr;
    if (!d_->engine) return;
    if (!d_->parked) {
        d_->releaseAll();
        emit destroying(d_->engine);
    }
    delete d_->engine;
}

QQmlEngine* AddonEngine::engine() const { return d_->engine; }

QObject* AddonEngine::createPart(Part part, QQuickItem* parentItem)
{
    const QString file = d_->fileOf(part);
    if (file.isEmpty() || !d_->engine || d_->parked) return nullptr;
    d_->watchdog.touch(d_->setup.id);
    d_->loading = true;
    QObject* root = d_->createRoot(part, file, parentItem);
    d_->loading = false;
    return root;
}

QObject* AddonEngine::part(Part part) const { return d_->parts[static_cast<std::size_t>(part)].root; }

void AddonEngine::releasePart(Part part)
{
    // 뿌리 → 문맥 → (패널이면) 틀 차례예요. 이 차례만 남는 그림과 경고가 없었어요.
    PartSlot& slot = d_->parts[static_cast<std::size_t>(part)];
    delete slot.root.data();
    delete slot.context.data();
    delete slot.frame.data();
    slot = {};
}

bool AddonEngine::hasWorker() const
{
    if (!d_->engine) return false;
    // WorkerScript가 만든 스레드는 엔진의 직접 자식이에요. 그림 읽기 스레드도 자식이라 형 이름으로 가려요.
    const auto children = d_->engine->children();
    return std::ranges::any_of(children, [](const QObject* child) { return child->inherits("QQuickWorkerScriptEngine"); });
}

bool AddonEngine::workerFinished() const
{
    if (!d_->engine) return true;
    const auto children = d_->engine->children();
    return std::ranges::all_of(children, [](QObject* child) {
        auto* thread = qobject_cast<QThread*>(child);
        return !child->inherits("QQuickWorkerScriptEngine") || !thread || thread->isFinished();
    });
}

void AddonEngine::stop()
{
    if (!d_->engine) return;
    d_->releaseAll();
    QQmlEngine* engine = std::exchange(d_->engine, nullptr);
    emit destroying(engine);
    delete engine;
}

void AddonEngine::park()
{
    if (!d_->engine || d_->parked) return;
    d_->releaseAll();
    emit destroying(d_->engine);
    // 붙잡은 엔진의 WorkerScript가 요청을 계속 내지 않게 공장을 닫아요(그 뒤 요청은 곧바로 실패해요).
    d_->closed->store(true);
    d_->parked = true;
}

bool AddonEngine::parked() const { return d_->parked; }
}
