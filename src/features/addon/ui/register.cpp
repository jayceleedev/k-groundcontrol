// [0.8.0 8.6] specs/features/0.8.0-addon-code.md
#include <kgc/addon/AddonService.h>
#include <kgc/addon/Ui.h>
#include <kgc/ui/RuntimePanelRegistry.h>
#include <kgc/ui/UiRegistry.h>
#include "AddonController.h"
#include "AddonHost.h"
#include "AddonUiLink.h"
#include "IconRaster.h"
#include <QQmlEngine>
#include <QUrl>
namespace kgc::addon {
namespace {
QUrl addonQml(const char* file) { return QUrl(QStringLiteral("qrc:/qt/qml/Kgc/Addon/ui/") + QLatin1StringView(file)); }
}
void registerUi(kgc::ui::UiRegistry& registry, AddonService& service)
{
    auto* link = new AddonUiLink(registry, service.host(), service.translator(), &service);     // ⓪ 엔진이 생기기 전에 테마·번역·패널 연결
    registry.engine.addImageProvider(QStringLiteral("addonIcon"), new AddonIconProvider(service.host().icons().images()));   // ⓪ 아이콘 그림(§4.16), 앱 엔진에만
    registry.runtimePanels.setPage({QT_TRANSLATE_NOOP("Menu", "플러그인"), QUrl(QStringLiteral("qrc:/kgc/icons/puzzle.svg")),
        QStringLiteral("addon"), addonQml("AddonPageHeader.qml"), addonQml("AddonPageEmpty.qml")});   // ①
    registry.runtimePanels.setProvider(&link->panels());                                            // ②
    new AddonController(service.host(), service.translator(), &service);                            // ④
}
}
