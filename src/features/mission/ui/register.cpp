// [0.7.0 1.6 6.13 T35 T38] specs/features/0.7.0-mission-code.md
// [0.7.0 6.16 1.6] specs/features/0.7.0-mission-code.md
#include <kgc/mission/Ui.h>
#include <kgc/ui/UiRegistry.h>
#include "MissionController.h"
#include "MissionEditController.h"
namespace kgc::mission {
namespace {
QUrl missionQml(const char* file) { return QUrl(QStringLiteral("qrc:/qt/qml/Kgc/Mission/") + QLatin1StringView(file)); }
}
void registerUi(kgc::ui::UiRegistry& registry, MissionEditor& editor)
{
    // 0.0.4 §15.1의 자리 표시와 같은 id·순서·묶음이에요.
    const auto topbarItem = [&registry](const char* id, int order, const char* file) {
        const auto result = registry.topbar.registerItem(QString::fromLatin1(id), order, QStringLiteral("centre"), 5, missionQml(file));
        Q_ASSERT(result.has_value());
    };
    topbarItem("mission.select", 9, "MissionSelect.qml");
    topbarItem("mission.start", 10, "MissionStart.qml");
    topbarItem("mission.progress", 11, "MissionProgress.qml");
    // 있는 탭은 10~50이라 여섯째(맨 뒤)예요.
    const auto tab = registry.rightTabs.registerTab(QStringLiteral("mission"), 60, QT_TRANSLATE_NOOP("RightTab", "미션"),
        missionQml("MissionTab.qml"), kgc::ui::RightTabPlacement::Tab);
    Q_ASSERT(tab.has_value());
    // 그림은 목표(25) 위·기체(30) 아래, 띠와 토스트는 여기로 가기 창(90) 아래예요.
    const auto layer = [&registry](const char* id, int order, const char* file) {
        const auto result = registry.mapLayers.registerLayer(QString::fromLatin1(id), order, missionQml(file));
        Q_ASSERT(result.has_value());
    };
    layer("mission", 27, "MissionLayer.qml");
    layer("missionTools", 80, "MissionToolsLayer.qml");
    new MissionEditController(editor, registry.navigator);
    new MissionController(editor, registry.topbar);
}
}
