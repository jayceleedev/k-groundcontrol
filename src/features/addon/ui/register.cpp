// [0.8.3 8] specs/features/0.8.3-addon-search.md
// [0.8.0 8.6] specs/features/0.8.0-addon-code.md
// [0.8.0 8.6] specs/features/0.8.0-addon-code.md
#include <kgc/addon/AddonService.h>
#include <kgc/addon/Ui.h>
#include <kgc/ui/RuntimePanelRegistry.h>
#include <kgc/ui/Slots.h>
#include <kgc/ui/UiRegistry.h>
#include "AddonController.h"
#include "AddonHost.h"
#include "AddonInstallController.h"
#include "AddonSearchController.h"
#include "AddonUiLink.h"
#include "Constants.h"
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
    // ③ 도형은 미션(27) 위·기체(30) 아래, 토스트는 미션 도구(80) 위·여기로 가기 창(90) 아래예요.
    const auto layer = [&registry](const char* id, int order, const char* file) {
        const auto result = registry.mapLayers.registerLayer(QString::fromLatin1(id), order, addonQml(file));
        Q_ASSERT(result.has_value());
    };
    layer("addonShapes", kShapesLayerOrder, "AddonShapesLayer.qml");
    layer("addonToast", kToastLayerOrder, "AddonToastLayer.qml");
    new AddonController(service.host(), service.translator(), &service);                            // ④
    new AddonInstallController(service.host(), service.host().installer(), service.translator(), &service);   // ⑤ 설치·업데이트·되돌리기·지우기
    new AddonSearchController(service.host(), service.translator(), &service);                      // ⑥ 등록된 플러그인 찾기
}
}
