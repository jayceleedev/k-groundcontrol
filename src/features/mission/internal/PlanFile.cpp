// [0.7.0 4.9 T7] specs/features/0.7.0-mission-code.md
#include "PlanFile.h"
#include "Constants.h"
#include "PlanItems.h"
#include <kgc/mission/Errors.h>
#include <kgc/comm/mavlink/Mavlink.h>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <cmath>
#include <limits>
namespace kgc::mission {
namespace {
std::unexpected<PlanFailure> planFailure(MissionError error, int item = 0)
{
    return std::unexpected(PlanFailure{make(error), item});
}
double numberOrNaN(const QJsonValue& value)
{
    return value.isDouble() ? value.toDouble() : std::numeric_limits<double>::quiet_NaN();
}
// 위도·경도가 수가 아니거나 (0, 0)이면 고도까지 모르는 홈이에요.
PlanPlace plannedHomeOf(const QJsonArray& home)
{
    const PlanPlace place{numberOrNaN(home.at(0)), numberOrNaN(home.at(1)), numberOrNaN(home.at(2))};
    return place.known() ? place : PlanPlace{};
}
// 뿌리와 mission 객체를 보고 그 mission을 돌려줘요. 검사 차례는 plan.md의 끝 줄이에요.
// 읽고 쓰는 판은 plan.md의 것(뿌리 1, mission 2)이에요.
std::expected<QJsonObject, PlanFailure> missionOf(const QJsonObject& root)
{
    if (root.value(QLatin1String("fileType")).toString() != QLatin1String("Plan")) return planFailure(MissionError::FileNotPlan);
    const QJsonValue version = root.value(QLatin1String("version"));
    if (version.isDouble() && version.toDouble() > 1) return planFailure(MissionError::FileVersion);
    if (!version.isDouble() || version.toDouble() != 1) return planFailure(MissionError::FileNotPlan);
    const QJsonValue mission = root.value(QLatin1String("mission"));
    if (!mission.isObject()) return planFailure(MissionError::FileNotPlan);
    const QJsonValue missionVersion = mission.toObject().value(QLatin1String("version"));
    if (missionVersion.isDouble() && missionVersion.toDouble() > 2) return planFailure(MissionError::FileVersion);
    return mission.toObject();
}
// 점프(177)의 대상은 같은 doJumpId를 가진 첫 SimpleItem이에요.
std::expected<void, PlanFailure> linkJumps(QList<MissionEntry>& entries, const QJsonArray& items, const QList<double>& jumpIds)
{
    QHash<double, int> firstById;
    for (qsizetype i = 0; i < entries.size(); ++i) {
        const QJsonValue id = items.at(i).toObject().value(QLatin1String("doJumpId"));
        if (!entries.at(i).locked && id.isDouble() && !firstById.contains(id.toDouble())) firstById.insert(id.toDouble(), int(i));
    }
    for (qsizetype i = 0; i < entries.size(); ++i) {
        if (entries.at(i).locked || entries.at(i).item.command != MAV_CMD_DO_JUMP) continue;
        const auto target = firstById.constFind(jumpIds.at(i));
        if (std::isnan(jumpIds.at(i)) || target == firstById.constEnd()) return planFailure(MissionError::FileJump, int(i) + 1);
        entries[i].jumpTarget = entries.at(*target).id;
    }
    return {};
}
std::expected<QList<MissionEntry>, PlanFailure> entriesOf(const QJsonArray& items)
{
    QList<MissionEntry> entries;
    QList<double> jumpIds;
    for (qsizetype i = 0; i < items.size(); ++i) {
        double jumpId = std::numeric_limits<double>::quiet_NaN();
        const auto entry = items.at(i).isObject() ? entryOfObject(items.at(i).toObject(), &jumpId) : std::nullopt;
        if (!entry) return planFailure(MissionError::FileItem, int(i) + 1);
        entries << *entry;
        jumpIds << jumpId;
    }
    if (const auto linked = linkJumps(entries, items, jumpIds); !linked) return std::unexpected(linked.error());
    return entries;
}
QJsonArray plannedHomeArray(const PlanPlace& home)
{
    if (!home.known()) return {0, 0, 0};
    return {home.latDeg, home.lonDeg, std::isnan(home.altAmslM) ? 0.0 : home.altAmslM};
}
}
std::expected<PlanContent, PlanFailure> parsePlan(const QByteArray& bytes)
{
    const QJsonDocument document = QJsonDocument::fromJson(bytes);
    if (!document.isObject()) return planFailure(MissionError::FileNotPlan);
    const auto mission = missionOf(document.object());
    if (!mission) return std::unexpected(mission.error());
    const QJsonValue items = mission->value(QLatin1String("items"));
    const QJsonValue home = mission->value(QLatin1String("plannedHomePosition"));
    const QJsonValue firmware = mission->value(QLatin1String("firmwareType"));
    if (!items.isArray() || !home.isArray() || home.toArray().size() != 3 || !firmware.isDouble())
        return planFailure(MissionError::FileNotPlan);
    auto entries = entriesOf(items.toArray());
    if (!entries) return std::unexpected(entries.error());
    PlanContent content;
    content.entries = *entries;
    content.home = plannedHomeOf(home.toArray());
    content.firmwareType = firmware.toInt();
    content.vehicleType = mission->value(QLatin1String("vehicleType")).toInt();
    content.root = document.object();
    return content;
}
QByteArray writePlan(const PlanContent& content)
{
    QHash<int, int> numberOfId;
    for (qsizetype i = 0; i < content.entries.size(); ++i) numberOfId.insert(content.entries.at(i).id, int(i) + 1);
    QJsonArray items;
    for (qsizetype i = 0; i < content.entries.size(); ++i)
        items << objectOfEntry(content.entries.at(i), content.places.value(i), int(i) + 1, numberOfId);
    QJsonObject root = content.root;
    QJsonObject mission = root.value(QLatin1String("mission")).toObject();
    mission.insert(QLatin1String("version"), 2);
    mission.insert(QLatin1String("firmwareType"), content.firmwareType);
    mission.insert(QLatin1String("vehicleType"), content.vehicleType);
    mission.insert(QLatin1String("plannedHomePosition"), plannedHomeArray(content.home));
    mission.insert(QLatin1String("items"), items);
    // 우리가 쓰지 않는 값은 있으면 온 그대로, 없으면 QGC의 기본값이에요.
    if (!mission.contains(QLatin1String("cruiseSpeed"))) mission.insert(QLatin1String("cruiseSpeed"), kCruiseSpeedMs);
    if (!mission.contains(QLatin1String("hoverSpeed"))) mission.insert(QLatin1String("hoverSpeed"), kHoverSpeedMs);
    if (!mission.contains(QLatin1String("globalPlanAltitudeMode")))
        mission.insert(QLatin1String("globalPlanAltitudeMode"), 0);
    root.insert(QLatin1String("fileType"), QLatin1String("Plan"));
    root.insert(QLatin1String("version"), 1);
    root.insert(QLatin1String("groundStation"), QLatin1String("K-GroundControl"));
    root.insert(QLatin1String("mission"), mission);
    if (!root.contains(QLatin1String("geoFence")))
        root.insert(QLatin1String("geoFence"), QJsonObject{{"circles", QJsonArray{}}, {"polygons", QJsonArray{}}, {"version", 2}});
    if (!root.contains(QLatin1String("rallyPoints")))
        root.insert(QLatin1String("rallyPoints"), QJsonObject{{"points", QJsonArray{}}, {"version", 2}});
    return QJsonDocument(root).toJson(QJsonDocument::Indented);
}
}
