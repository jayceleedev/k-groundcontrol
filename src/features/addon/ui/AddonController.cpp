// [0.8.0 5.8 5.9 8.4] specs/features/0.8.0-addon-code.md
// [0.8.0 6.4] specs/features/0.8.0-addon.md
// [0.8.0 8.4] specs/features/0.8.0-addon-code.md
#include "AddonController.h"
#include "AddonHost.h"
#include "AddonListModel.h"
#include "AddonLook.h"
#include "Constants.h"
#include "Events.h"
#include "IconRaster.h"
#include "Manifest.h"
#include "PluginCatalog.h"
#include "ProblemLog.h"
#include "ProblemModel.h"
#include <kgc/addon/Errors.h>
#include <kgc/app/i18n/Translator.h>
#include <kgc/app/log/Log.h>
#include <kgc/app/paths/Paths.h>
#include <kgc/app/scheduler/Timeout.h>
#include <kgc/ui/EngineGuard.h>
#include <QClipboard>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDateTime>
#include <QDir>
#include <QGeoCoordinate>
#include <QGuiApplication>
#include <QUrl>
#include <utility>
namespace kgc::addon {
namespace {
constexpr ApiVersion kControllerApi{kApiMajor, kApiMinor};
}

AddonController::AddonController(AddonHost& host, kgc::app::i18n::Translator& translator, QObject* parent)
    : QObject(parent), host_(host), translator_(translator), list_(new AddonListModel(host, this)), problems_(new ProblemModel(host, this))
{
    Q_ASSERT(!instance_);
    instance_ = this;
    // 시작의 폴더 읽기가 이미 끝났을 수 있어 지금 목록부터 읽어요. 그 뒤는 아래 신호로 따라가요.
    list_->reset();
    connect(&host_.catalog(), &PluginCatalog::changed, this, [this](const QString& name) {
        list_->changed(name);
        if (name != expandedId_) return;
        emit detailsChanged();
        problems_->refresh();
    });
    connect(&host_.catalog(), &PluginCatalog::wasReset, this, [this] {
        list_->reset();
        emit detailsChanged();
    });
    connect(&host_.problems(), &ProblemLog::changed, this, [this](const QString& name) {
        list_->changed(name);
        if (name == expandedId_) problems_->refresh();
    });
    // 글은 읽을 때 지금 언어로 만들어요: 모든 줄·자세히·문제 줄을 다시 읽게 해요.
    connect(&translator_, &kgc::app::i18n::Translator::languageChanged, this, [this] {
        list_->refreshAll();
        emit detailsChanged();
        problems_->refresh();
    });
    // 알림: 이름은 지금 언어의 제목이고 이름·글을 한 번에 채워요. 뜬 알림마다 로그 한 줄이에요(화면 컨트롤러의 유일한 로그).
    connect(&host_, &AddonHost::notified, this, [this](const QString& name, const QString& text, const QString& level) {
        const PluginRecord* record = host_.catalog().find(name);
        const QString title = record && record->found.manifest ? textIn(record->found.manifest->name, translator_.language()) : QString();
        emit pluginToast(pluginToastText(title.isEmpty() ? name : title, text), level);
        KGC_LOG_INFO(kCategory, AddonEvent::PluginNotified, "Plugin notification: %1, %2, %3", name, level, text);
    });
    // 도형: 바뀐 플러그인을 적어 두고 100 ms 뒤 한 번 다시 만들어요. 차례가 바뀌면(▲▼) 읽지 않고 다시 늘어놓기만 해요.
    shapesTimeout_ = new kgc::app::scheduler::Timeout(QStringLiteral("addonShapes"), this);
    connect(shapesTimeout_, &kgc::app::scheduler::Timeout::expired, this, &AddonController::rebuildShapes);
    connect(&host_, &AddonHost::shapesChanged, this, [this](const QString& name) {
        shapesDirty_.insert(name);
        shapesTouched(name);
    });
    connect(&host_, &AddonHost::catalogChanged, this, &AddonController::shapesTouched);
}

AddonController* AddonController::create(QQmlEngine* engine, QJSEngine*)
{
    return kgc::ui::appEngineOnly(engine, instance_.data());
}

QAbstractItemModel* AddonController::plugins() const { return list_; }

QAbstractItemModel* AddonController::problems() const { return problems_; }

QString AddonController::appApiVersion() const { return apiText(kControllerApi); }

bool AddonController::pluginsEnabled() const { return host_.pluginsEnabled(); }

bool AddonController::pluginsLocked() const { return host_.recordsLocked(); }

QString AddonController::expandedId() const { return expandedId_; }

void AddonController::setExpandedId(const QString& id)
{
    if (id == expandedId_) return;
    expandedId_ = id;
    problems_->setPlugin(id);
    emit expandedChanged();
    emit detailsChanged();
}

QVariantList AddonController::mapCircles() const { return circles_; }

QVariantList AddonController::mapLines() const { return lines_; }

QVariantList AddonController::mapPolygons() const { return polygons_; }

QVariantList AddonController::mapMarkers() const { return markers_; }

QVariantMap AddonController::details() const
{
    const PluginRecord* record = host_.catalog().find(expandedId_);
    if (!record) return {};
    const Found& found = record->found;
    const auto& manifest = found.manifest;
    return {
        {QStringLiteral("id"), found.folderName},
        {QStringLiteral("version"), manifest ? manifest->version : QString()},
        {QStringLiteral("description"), manifest ? textIn(manifest->description, translator_.language()) : QString()},
        {QStringLiteral("folder"), QDir::toNativeSeparators(found.folder)},
        // 이유는 FolderScan의 영어 글 그대로예요(번역 안 함).
        {QStringLiteral("reasonText"), record->state == PluginState::Invalid ? found.detail : QString()},
        {QStringLiteral("compatibilityText"), compatibilityText(manifest ? manifest->apiVersion : QString(), kControllerApi)},
    };
}

void AddonController::openFolder()
{
    const QString folder = kgc::app::paths::Paths::plugins();
    if (!folder.isEmpty()) QDesktopServices::openUrl(QUrl::fromLocalFile(folder));
}

void AddonController::reload() { host_.reload(); }

void AddonController::moveUp(const QString& id)
{
    const bool written = host_.move(id, -1);
    list_->moved(id, -1);
    recordWritten(written);
}

void AddonController::moveDown(const QString& id)
{
    const bool written = host_.move(id, 1);
    list_->moved(id, 1);
    recordWritten(written);
}

void AddonController::setOn(const QString& id, bool on) { recordWritten(host_.setOff(id, !on)); }

void AddonController::copyProblems(const QString& id)
{
    // 복사 글의 판과 API는 지금 plugin.json의 것이고, 못 읽었으면 "?"예요(§6.5).
    const PluginRecord* record = host_.catalog().find(id);
    const bool known = record && record->found.manifest;
    const QString unknown = QStringLiteral("?");
    const AppInfo app{known ? record->found.manifest->version : unknown, known ? record->found.manifest->apiVersion : unknown,
                      QStringLiteral(KGC_VERSION), apiText(kControllerApi), QStringLiteral("folder")};
    QGuiApplication::clipboard()->setText(host_.problems().copyText(id, app));
    emit toast(QCoreApplication::translate("Addon", QT_TRANSLATE_NOOP("Addon", "문제 복사 완료")));
}

void AddonController::clearProblems(const QString& id) { recordWritten(host_.problems().clear(id)); }

void AddonController::recordWritten(bool written)
{
    if (!written) emit toast(errorText(make(AddonError::RecordFailed)));
}

void AddonController::shapesTouched(const QString&)
{
    if (shapesPending_) return;
    shapesPending_ = true;
    shapesTimeout_->start(kShapesPeriod);
}

void AddonController::rebuildShapes()
{
    shapesPending_ = false;
    // 바뀐 플러그인만 다시 검사해요: 다른 플러그인이 바뀔 때마다 같은 문제를 다시 남기지 않게요. 문제는 한 번 읽기에 첫 하나예요.
    for (const QString& name : std::exchange(shapesDirty_, {})) {
        const QVariantList raw = host_.shapesOf(name);
        const PluginRecord* record = host_.catalog().find(name);
        if (raw.isEmpty() || !record) {
            shapesKept_.remove(name);
            continue;
        }
        // 폴더는 AddonHost가 그림 거부의 상대 경로를 셀 때와 같은 꼴(링크를 풀지 않은 절대 경로)로 줘요.
        const ShapeSet set = parseShapes(raw, record->found.folder);
        shapesKept_.insert(name, set.shapes);
        for (const QString& text : set.problems) {
            Problem problem;
            problem.time = QDateTime::currentDateTime();
            problem.lastTime = problem.time;
            problem.version = record->found.manifest ? record->found.manifest->version : QString();
            problem.app = QStringLiteral(KGC_VERSION);
            problem.kind = QStringLiteral("runtime");
            problem.text = text;
            host_.problems().add(name, problem);
        }
    }
    QVariantList circles, lines, polygons, markers;
    for (const PluginRecord& record : host_.catalog().records()) {   // order.json 차례, 플러그인 안에서는 항목 차례
        const QString name = record.found.folderName;
        for (const Shape& shape : shapesKept_.value(name)) {
            QVariantList& list = shape.kind == QLatin1StringView("circle")    ? circles
                                 : shape.kind == QLatin1StringView("line")    ? lines
                                 : shape.kind == QLatin1StringView("polygon") ? polygons
                                                                              : markers;
            list.append(shapeValue(name, shape));
        }
    }
    circles_ = circles;
    lines_ = lines;
    polygons_ = polygons;
    markers_ = markers;
    emit mapShapesChanged();
}

QVariantMap AddonController::shapeValue(const QString& name, const Shape& shape)
{
    if (shape.kind == QLatin1StringView("marker")) {
        // 플러그인의 SVG는 앱 UI 스레드에서 그리지 않아요: 일꾼이 그린 그림 주소이고, 아직 없거나 거부면 빈 주소(글만)예요.
        const QUrl icon = shape.icon.isEmpty() ? QUrl() : host_.icons().markerUrl(name, shape.icon.toLocalFile());
        return {{QStringLiteral("at"), QVariant::fromValue(shape.points.value(0))}, {QStringLiteral("icon"), icon},
                {QStringLiteral("text"), shape.text}, {QStringLiteral("color"), shape.color}};
    }
    QVariantMap value{{QStringLiteral("color"), shape.color}, {QStringLiteral("width"), shape.width}};
    if (shape.kind == QLatin1StringView("circle")) {
        value.insert(QStringLiteral("center"), QVariant::fromValue(shape.points.value(0)));
        value.insert(QStringLiteral("radiusM"), shape.radiusM);
    } else {
        QVariantList path;
        for (const QGeoCoordinate& point : shape.points) path.append(QVariant::fromValue(point));
        value.insert(QStringLiteral("path"), path);
    }
    if (shape.kind != QLatin1StringView("line")) value.insert(QStringLiteral("fill"), shape.fill);
    return value;
}
}
