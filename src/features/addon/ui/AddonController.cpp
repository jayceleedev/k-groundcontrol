// [0.8.0 8.4] specs/features/0.8.0-addon-code.md
#include "AddonController.h"
#include "AddonHost.h"
#include <kgc/app/paths/Paths.h>
#include <kgc/ui/EngineGuard.h>
#include <QDesktopServices>
#include <QUrl>
namespace kgc::addon {
AddonController::AddonController(AddonHost& host, kgc::app::i18n::Translator& translator, QObject* parent)
    : QObject(parent), host_(host), translator_(translator)
{
    Q_ASSERT(!instance_);
    instance_ = this;
}

AddonController* AddonController::create(QQmlEngine* engine, QJSEngine*)
{
    return kgc::ui::appEngineOnly(engine, instance_.data());
}

bool AddonController::pluginsEnabled() const { return host_.pluginsEnabled(); }

bool AddonController::pluginsLocked() const { return host_.recordsLocked(); }

void AddonController::openFolder()
{
    const QString folder = kgc::app::paths::Paths::plugins();
    if (!folder.isEmpty()) QDesktopServices::openUrl(QUrl::fromLocalFile(folder));
}

void AddonController::reload() { host_.reload(); }
}
