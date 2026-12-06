// [0.8.0 4.1 8.4] specs/features/0.8.0-addon-code.md
// [0.8.0 4.1 5.8 5.9] specs/features/0.8.0-addon-code.md
// [0.8.0 4.1 5.12] specs/features/0.8.0-addon-code.md
// [0.8.0 6.7-15 T38] specs/features/0.8.0-addon.md
// [0.8.0 6.1 8.4] specs/features/0.8.0-addon-code.md
// [0.8.0 5.3] specs/features/0.8.0-addon-code.md
// [0.8.0 4.7 4.15] specs/features/0.8.0-addon-code.md
// [0.8.0 3.1 4.1 4.8 4.13 4.14 6.1 6.4] specs/features/0.8.0-addon-code.md
#include "AddonHostPrivate.h"
#include "AddonEngine.h"
#include "ConsoleTap.h"
#include "Constants.h"
#include "Events.h"
#include "IconRaster.h"
#include "MessageHub.h"
#include "PluginCatalog.h"
#include "ProblemLog.h"
#include "SettingsStore.h"
#include "Watchdog.h"
#include "WindowGuard.h"
#include <kgc/addon/ModuleId.h>
#include <kgc/app/log/Log.h>
#include <kgc/app/paths/Paths.h>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QLibraryInfo>
#include <algorithm>
namespace kgc::addon {
namespace {
constexpr ApiVersion kAppApi{kApiMajor, kApiMinor};

// 플러그인 아이콘의 절대 경로예요. plugin.json이 없거나 아이콘을 적지 않았으면 빈 글(퍼즐 그림)이에요.
QString addonIconPath(const Found& found)
{
    if (!found.manifest || found.manifest->icon.isEmpty()) return {};
    return found.folder + QLatin1Char('/') + found.manifest->icon;
}

// 목록 기록을 ▲▼의 새 차례(shown)로 다시 놓아요. reset은 시작·다시 읽기 몫이라(wasReset이면 등록부 항목을 모두 빼고 다시 넣어요)
// 지금 자리마다 find로 얻은 기록에 새 차례의 기록을 옮겨 써요. shown에 없는 이름은 지금 차례대로 끝에 남아요.
void sortCatalog(PluginCatalog& catalog, const QStringList& shown)
{
    QList<PluginRecord> sorted = catalog.records();
    std::ranges::stable_sort(sorted, {}, [&shown](const PluginRecord& record) {
        const qsizetype at = shown.indexOf(record.found.folderName);
        return at < 0 ? shown.size() : at;
    });
    QStringList names;
    for (const PluginRecord& record : catalog.records()) names.append(record.found.folderName);
    QList<PluginRecord*> places;
    for (const QString& name : names) places.append(catalog.find(name));
    for (qsizetype at = 0; at < places.size(); ++at) *places[at] = sorted[at];
}
}

PluginState AddonHost::Private::stateFor(const Found& found) const
{
    // 기능 스펙 §6의 상태 표 차례예요: 사유 → 꺼짐 → --no-plugins → 멈춤 → 도는 중 → 준비.
    if (found.reason == Unusable::Incompatible) return PluginState::Incompatible;
    if (found.reason != Unusable::None) return PluginState::Invalid;
    if (order.off.contains(found.folderName)) return PluginState::Off;
    if (!enabled) return PluginState::NotLoaded;
    if (stopped.contains(found.folderName)) return PluginState::Stopped;
    const AddonEngine* engine = engines.value(found.folderName);
    if (engine && (engine->part(Part::Background) || engine->part(Part::Layer))) return PluginState::Running;
    return PluginState::Ready;
}

void AddonHost::Private::report(const QString& name, const QString& kind, const QString& file, int line, const QString& text)
{
    Problem problem;
    problem.time = QDateTime::currentDateTime();
    problem.lastTime = problem.time;
    const Found found = scanned.value(name);
    problem.version = found.manifest ? found.manifest->version : QString();
    // 플러그인이 바꿀 수 있는 applicationVersion() 대신 빌드의 판을 적어요.
    problem.app = QStringLiteral(KGC_VERSION);
    problem.file = placeOf(name, file);
    problem.line = problem.file.isEmpty() ? 0 : line;
    problem.kind = kind;
    problem.text = text;
    problems->add(name, problem);
}

void AddonHost::Private::readOrder()
{
    order = {};
    orderFound = RecordVersion::Readable;
    if (recordsDir.isEmpty()) return;
    QFile file(recordsDir + QStringLiteral("/order.json"));
    if (!file.exists()) return;
    if (!file.open(QIODevice::ReadOnly)) {
        orderFound = RecordVersion::Unreadable;
    } else {
        const QByteArray bytes = file.readAll();
        orderFound = recordVersion(bytes);
        if (orderFound == RecordVersion::Readable) order = parseOrder(bytes);
    }
    if (orderFound == RecordVersion::Readable || orderWarned) return;
    orderWarned = true;
    const QString why = orderFound == RecordVersion::Newer ? QStringLiteral("newer") : QStringLiteral("unreadable");
    KGC_LOG_WARN(kCategory, AddonEvent::RecordFailed, "Plugin record failed: %1, %2", QStringLiteral("order.json"), why);
}

bool AddonHost::Private::writeOrderFile()
{
    // 기록이 메모리에만 있는 실행(기록 폴더 없음)과 더 새 앱의 기록이라 쓰지 않은 것은 실패가 아니에요(토스트 없음).
    if (recordsDir.isEmpty()) return true;
    if (writeRecord(recordsDir + QStringLiteral("/order.json"), writeOrder(order), orderFound)) {
        orderFound = RecordVersion::Readable;
        return true;
    }
    if (orderFound == RecordVersion::Newer) return true;
    KGC_LOG_WARN(kCategory, AddonEvent::RecordFailed, "Plugin record failed: %1, %2", QStringLiteral("order.json"), QStringLiteral("write"));
    return false;
}

QList<Found> AddonHost::Private::readFolder()
{
    const QList<Found> found = pluginsDir.isEmpty() ? QList<Found>() : scanFolder(pluginsDir, kAppApi);
    scanned.clear();
    QList<std::pair<QString, QString>> svgs;
    for (const Found& one : found) {
        scanned.insert(one.folderName, one);
        svgs.append({one.folderName, addonIconPath(one)});
        // 폴더 읽기는 모두의 불러오기라 "오류"를 0부터 세요: 엔진이 없는 플러그인도, 이 읽기의 아이콘 문제보다 먼저예요.
        // 센 줄이 있을 때만 표시해요(안 읽은 기록을 읽은 것으로 바꾸지 않게).
        if (problems->sinceLoad(one.folderName) > 0) problems->markLoaded(one.folderName);
    }
    icons->renderIcons(svgs);
    shareFolders();
    readOrder();
    const QStringList merged = mergeOrder(order.order, present());
    if (merged != order.order) {
        order.order = merged;
        writeOrderFile();
    }
    // 기록은 불러올 수 있는 플러그인에만 생겨요.
    QStringList loadable;
    for (const Found& one : found) {
        if (one.reason == Unusable::None) loadable.append(one.folderName);
    }
    problems->load(loadable);
    settings->load(loadable);
    return found;
}

void AddonHost::Private::shareFolders()
{
    if (!consoleTap || !windowGuard) return;
    // console 메시지의 파일과 file: 주소가 어느 플러그인 폴더 안인지 보는 표예요(엔진의 폴더와 같은 정규 경로).
    QHash<QString, QString> folders;
    for (const Found& one : std::as_const(scanned)) {
        const QString canonical = QFileInfo(one.folder).canonicalFilePath();
        if (one.reason == Unusable::None && !canonical.isEmpty()) folders.insert(canonical, one.folderName);
    }
    consoleTap->setPluginFolders(folders);
    windowGuard->setPluginFolders(folders);
}

void AddonHost::Private::resetCatalog(const QList<Found>& found)
{
    QList<PluginRecord> records;
    for (const QString& name : listed(order.order, present())) {
        const auto it = std::ranges::find_if(found, [&name](const Found& one) { return one.folderName == name; });
        if (it == found.end()) continue;
        PluginRecord record;
        record.found = *it;
        record.state = stateFor(*it);
        records.append(record);
    }
    catalog->reset(records);
}

void AddonHost::Private::startWatchdog(AddonHost& host)
{
    // 스레드와 두 작업이 생기지만 첫 맥박은 app.exec() 뒤예요. 그 맥박이 부분을 시작해요.
    watchdog = new Watchdog(deps.scheduler, &host);
    QObject::connect(watchdog, &Watchdog::started, &host, &AddonHost::startParts);
    QObject::connect(watchdog, &Watchdog::pulsed, &host, &AddonHost::checkEngines);
    QObject::connect(watchdog, &Watchdog::pulsed, &host, [this] {
        if (consoleTap) consoleTap->expire();
    });
    QObject::connect(watchdog, &Watchdog::blamed, &host, [this, &host](const QString& id, qint64 stallMs) {
        if (!engines.contains(id)) return;
        report(id, QStringLiteral("unresponsive"), {}, 0, QStringLiteral("Not responding: stopped after %1 ms").arg(stallMs));
        KGC_LOG_ERROR(kCategory, AddonEvent::PluginUnresponsive, "Plugin unresponsive: %1, interrupted after %2 ms", id, stallMs);
        host.stop(id, StopReason::Unresponsive);
    });
    // 끊어도 돌아오지 않은 멈춤이 그 플러그인의 사건 안에서 시작했어요. 큐라 맥박이 돌아온 뒤에 와요.
    QObject::connect(watchdog, &Watchdog::uninterruptible, &host, [this, &host](const QString& id, qint64 stallStartMs) {
        if (!engines.contains(id)) return;
        const qint64 stallMs = Watchdog::nowMs() - stallStartMs;
        report(id, QStringLiteral("unresponsive"), {}, 0, QStringLiteral("Not responding (not interruptible): stopped after %1 ms").arg(stallMs));
        KGC_LOG_ERROR(kCategory, AddonEvent::PluginUninterruptible, "Plugin unresponsive: %1, not interruptible, stopped after %2 ms", id,
                      stallMs);
        host.stop(id, StopReason::Unresponsive);
    });
    QObject::connect(watchdog, &Watchdog::unattributed, &host, [](qint64 stallMs) {
        KGC_LOG_WARN(kCategory, AddonEvent::StallUnattributed, "GUI stall not attributed: %1 ms", stallMs);
    });
    QObject::connect(watchdog, &Watchdog::guiBusy, &host, [this](int share) {
        QStringList running = engines.keys();
        running.sort();
        KGC_LOG_WARN(kCategory, AddonEvent::GuiBusy, "GUI busy: %1% of the last 10 s, plugins running: %2", share,
                     running.join(QStringLiteral(", ")));
    });
}

AddonHost::AddonHost(const AddonDeps& deps, QObject* parent) : QObject(parent), d_(std::make_unique<Private>(deps))
{
    // 기록을 읽기 전에 기록 폴더 잠금부터 잡아요: 같은 데이터 폴더의 두 앱이 서로의 기록을 덮어쓰지 않게요.
    d_->recordsDir = kgc::app::paths::Paths::pluginRecords();
    d_->pluginsDir = kgc::app::paths::Paths::plugins();
    bool lockFailed = false;
    if (d_->recordsDir.isEmpty()) {
        KGC_LOG_WARN(kCategory, AddonEvent::RecordFailed, "Plugin record failed: %1, %2", QStringLiteral("plugin-records"),
                     QStringLiteral("unwritable"));
    } else {
        d_->lock = std::make_unique<QLockFile>(d_->recordsDir + QStringLiteral("/.lock"));
        d_->lock->setStaleLockTime(0);
        if (!d_->lock->tryLock(0)) {
            lockFailed = true;
            d_->lock.reset();
            d_->recordsDir.clear();
            KGC_LOG_WARN(kCategory, AddonEvent::RecordFailed, "Plugin record failed: %1, %2", QStringLiteral("plugin-records"),
                         QStringLiteral("locked"));
        }
    }
    d_->enabled = deps.pluginsEnabled && !lockFailed;
    d_->locked = deps.pluginsEnabled && lockFailed;
    d_->qtQmlDir = QFileInfo(QLibraryInfo::path(QLibraryInfo::QmlImportsPath)).canonicalFilePath();
    d_->settings = new SettingsStore(d_->recordsDir, this);
    d_->problems = new ProblemLog(d_->recordsDir, this);
    d_->catalog = new PluginCatalog(this);
    d_->messages = new MessageHub(deps.vehicles, deps.scheduler, [this](const QString& name, const QString& text) {
        d_->report(name, QStringLiteral("runtime"), {}, 0, text);
    }, this);
    d_->icons = new IconRaster(this);
    connect(d_->icons, &IconRaster::markerReady, this, &AddonHost::shapesChanged);   // 표식 그림이 생기면 그 도형을 다시 읽어요(§4.16)
    d_->startGates(*this);
    connect(d_->catalog, &PluginCatalog::changed, this, &AddonHost::catalogChanged);
    connect(d_->icons, &IconRaster::refused, this, [this](const QString& name, const QString& file) {
        const QString relative = QDir(d_->pluginsDir + QLatin1Char('/') + name).relativeFilePath(file);
        KGC_LOG_WARN(kCategory, AddonEvent::PluginIconRefused, "Plugin icon refused: %1, %2", name, relative);
        const auto found = d_->scanned.constFind(name);
        if (d_->enabled && found != d_->scanned.constEnd() && found->reason == Unusable::None)
            d_->report(name, QStringLiteral("load"), {}, 0, QStringLiteral("Icon refused: %1").arg(relative));
    });
    *d_->requestSink = [this](const kgc::app::net::QmlRequest& request) {
        if (request.allowed) {
            KGC_LOG_DEBUG(kCategory, AddonEvent::PluginRequest, "Plugin request: %1, %2", request.tag, request.url.toString());
            return;
        }
        d_->report(request.tag, QStringLiteral("network"), {}, 0, QStringLiteral("Request refused: %1").arg(request.url.toString()));
        KGC_LOG_WARN(kCategory, AddonEvent::PluginRequestRefused, "Plugin request refused: %1, %2", request.tag, request.url.toString());
    };
    // 고리 걸기: 플러그인을 켰고 잠금을 잡았을 때만 console 탭·창 지킴·감시·프로세스 값 지킴이 있어요(엔진도 그때만 생겨요).
    if (d_->enabled) d_->installGuards(*this);
}

AddonHost::~AddonHost()
{
    shutdown();
    *d_->alive = false;
    *d_->requestSink = nullptr;
    *d_->consoleSink = nullptr;
}

void AddonHost::start()
{
    if (!d_->deps.pluginsEnabled)
        KGC_LOG_INFO(kCategory, AddonEvent::PluginsDisabled, "Plugins disabled: --no-plugins");
    const QList<Found> found = d_->readFolder();
    d_->resetCatalog(found);
    const auto usable = std::ranges::count_if(found, [](const Found& one) { return one.reason == Unusable::None; });
    KGC_LOG_INFO(kCategory, AddonEvent::PluginsScanned, "Plugins scanned: %1 found, %2 usable", found.size(), usable);
}

void AddonHost::reload()
{
    // 흐름:
    // 1. 모든 플러그인 stop(…, Reload) — 멈출 때마다 지우며 돈 QML이 큐에 넣은 console·요청·가로채기 보고를 엔진 객체를 지우기 전에 받아
    //    앞 불러오기의 문제로 남겨요.
    // 2. 문제·자기 설정 flush, 멈춤 표시 지우기, 일꾼이 끝난 붙잡은 엔진 지우기(releaseParked).
    // 3. readFolder — 플러그인마다 "오류"를 0부터 세요(문제 기록은 남아요). 그 목록으로 resetCatalog.
    // 4. startParts — 새 엔진이라 앞의 형 캐시가 남지 않아요.
    for (const QString& name : d_->engines.keys()) stop(name, StopReason::Reload);
    d_->problems->flush();
    d_->settings->flush();
    d_->stopped.clear();
    d_->releaseParked(false);
    d_->resetCatalog(d_->readFolder());
    KGC_LOG_INFO(kCategory, AddonEvent::PluginsReloaded, "Plugins reloaded");
    if (d_->partsStarted) startParts();
}

void AddonHost::reloadOne(const QString& name)
{
    stop(name, StopReason::Reload);
    const QFileInfo entry(QDir(d_->pluginsDir).filePath(name));
    // 깨진 링크는 있는 것으로 보고 scanOne이 링크로 판정해요.
    if (d_->pluginsDir.isEmpty() || (!entry.exists() && !entry.isSymLink())) {
        d_->scanned.remove(name);
        d_->shareFolders();
        d_->catalog->remove(name);
        return;
    }
    const Found found = scanOne(d_->pluginsDir, name, kAppApi);
    d_->scanned.insert(name, found);
    d_->shareFolders();
    d_->icons->renderIcons({{name, addonIconPath(found)}});
    d_->stopped.remove(name);
    if (found.reason == Unusable::None) {
        d_->problems->load({name});
        d_->settings->load({name});
    }
    d_->catalog->rescan(name, found);
    d_->refreshState(name);
    if (d_->partsStarted) d_->startOne(*this, name);
}

bool AddonHost::move(const QString& name, int delta)
{
    const QStringList names = d_->present();
    const QStringList moved = moveBy(d_->order.order, names, name, delta);
    if (moved == d_->order.order) return true;
    d_->order.order = moved;
    const bool written = d_->writeOrderFile();
    const QStringList shown = listed(moved, names);
    KGC_LOG_DEBUG(kCategory, AddonEvent::OrderChanged, "Plugin order: %1", shown.join(QLatin1Char(',')));
    // 열린 패널·엔진은 그대로 두고 차례만 바꿔요. catalogChanged를 받은 AddonUiLink가 등록부를 setOrder해요.
    sortCatalog(*d_->catalog, shown);
    emit catalogChanged(name);
    return written;
}

bool AddonHost::setOff(const QString& name, bool off)
{
    d_->order.off = kgc::addon::setOff(d_->order.off, name, off);
    const bool written = d_->writeOrderFile();
    if (!off) {
        reloadOne(name);
    } else if (d_->engines.contains(name)) {
        stop(name, StopReason::Off);
    } else {
        d_->refreshState(name);
    }
    return written;
}

void AddonHost::shutdown()
{
    if (d_->shutDown) return;
    d_->shutDown = true;
    // 1: 고리를 먼저 풀어요(탭 → 남은 요약 → 프로세스 값 → 창 지킴의 거르개·초점 → 단축키). LogSink는 main 끝까지 살아요.
    d_->removeGuards();
    // 2: 플러그인을 모두 멈추고 붙잡은 엔진을 놓은 뒤에야 창 지킴을 지워 file·qrc 처리기를 떼요(소멸자가 먼저 떼요). 멈추며 도는
    // onDestruction의 Qt.openUrlExternally도 막은 주소·폴더 안 파일을 플랫폼(xdg-open, Windows는 셸)에 넘기지 않게요.
    for (const QString& name : d_->engines.keys()) stop(name, StopReason::Exit);
    d_->releaseParked(true);
    delete d_->windowGuard;
    d_->windowGuard = nullptr;
    d_->problems->flush();
    d_->settings->flush();
    delete d_->watchdog;
    d_->watchdog = nullptr;
}

bool AddonHost::pluginsEnabled() const { return d_->enabled; }
bool AddonHost::recordsLocked() const { return d_->locked; }
bool AddonHost::isOff(const QString& name) const { return d_->order.off.contains(name); }
PluginCatalog& AddonHost::catalog() const { return *d_->catalog; }
ProblemLog& AddonHost::problems() const { return *d_->problems; }
SettingsStore& AddonHost::settings() const { return *d_->settings; }
MessageHub& AddonHost::messages() const { return *d_->messages; }
Watchdog* AddonHost::watchdog() const { return d_->watchdog; }
IconRaster& AddonHost::icons() const { return *d_->icons; }
kgc::vehicle::registry::VehicleRegistry& AddonHost::vehicles() const { return d_->deps.vehicles; }
kgc::app::i18n::Translator& AddonHost::translator() const { return d_->deps.translator; }
PluginCommands& AddonHost::commands() const { return *d_->commands; }
ModeGate& AddonHost::modes() const { return *d_->modes; }
ParamGate& AddonHost::params() const { return *d_->params; }
void AddonHost::notify(const QString& name, const QString& text, const QString& level) { emit notified(name, text, level); }

AddonService::AddonService(const AddonDeps& deps, QObject* parent)
    : QObject(parent), d_(std::make_unique<AddonHost>(deps, nullptr))
{
}
AddonService::~AddonService() { d_->shutdown(); }
void AddonService::start() { d_->start(); }
AddonHost& AddonService::host() const { return *d_; }
kgc::app::i18n::Translator& AddonService::translator() const { return d_->translator(); }
}
