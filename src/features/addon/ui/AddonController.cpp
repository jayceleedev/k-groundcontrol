// [0.8.0 6.4] specs/features/0.8.0-addon.md
// [0.8.0 8.4] specs/features/0.8.0-addon-code.md
#include "AddonController.h"
#include "AddonHost.h"
#include "AddonListModel.h"
#include "AddonLook.h"
#include "Constants.h"
#include "Manifest.h"
#include "PluginCatalog.h"
#include "ProblemLog.h"
#include "ProblemModel.h"
#include <kgc/addon/Errors.h>
#include <kgc/app/i18n/Translator.h>
#include <kgc/app/paths/Paths.h>
#include <kgc/ui/EngineGuard.h>
#include <QClipboard>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QDir>
#include <QGuiApplication>
#include <QUrl>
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
}
