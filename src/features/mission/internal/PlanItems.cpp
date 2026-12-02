// [0.7.0 4.9 T7] specs/features/0.7.0-mission-code.md
#include "PlanItems.h"
#include "MissionIds.h"
#include <kgc/comm/mavlink/Mavlink.h>
#include <QJsonArray>
#include <array>
#include <cmath>
#include <limits>
namespace kgc::mission {
namespace {
using kgc::vehicle::firmware::MissionItem;
std::optional<int> wholeNumber(const QJsonValue& value, int max)
{
    if (!value.isDouble()) return std::nullopt;
    const double number = value.toDouble();
    if (number < 0 || number > max || number != std::floor(number)) return std::nullopt;
    return int(number);
}
// params(없으면 옛 꼴 param1~4)에 coordinate(길이 3)를 이어 일곱 칸을 만들어요.
std::optional<QJsonArray> sevenParams(const QJsonObject& object)
{
    QJsonArray params;
    if (object.contains(QLatin1String("params"))) {
        const QJsonValue value = object.value(QLatin1String("params"));
        if (!value.isArray()) return std::nullopt;
        params = value.toArray();
    } else {
        for (const char* key : {"param1", "param2", "param3", "param4"}) {
            const QJsonValue value = object.value(QLatin1String(key));
            if (!value.isDouble()) return std::nullopt;
            params << value;
        }
    }
    const QJsonValue coordinate = object.value(QLatin1String("coordinate"));
    if (coordinate.isArray() && coordinate.toArray().size() == 3)
        for (const QJsonValue& value : coordinate.toArray()) params << value;
    if (params.size() != 7) return std::nullopt;
    return params;
}
std::array<double*, 7> cellsOf(MissionItem& item)
{
    return {&item.param1, &item.param2, &item.param3, &item.param4, &item.param5, &item.param6, &item.param7};
}
// INT 꼴의 프레임(5·6·11)은 같은 뜻의 0·3·10으로 읽어요.
std::uint8_t plainFrame(int frame)
{
    switch (frame) {
    case MAV_FRAME_GLOBAL_INT: return MAV_FRAME_GLOBAL;
    case MAV_FRAME_GLOBAL_RELATIVE_ALT_INT: return MAV_FRAME_GLOBAL_RELATIVE_ALT;
    case MAV_FRAME_GLOBAL_TERRAIN_ALT_INT: return MAV_FRAME_GLOBAL_TERRAIN_ALT;
    default: return std::uint8_t(frame);
    }
}
std::optional<MissionItem> simpleItemOf(const QJsonObject& object)
{
    const auto command = wholeNumber(object.value(QLatin1String("command")), std::numeric_limits<std::uint16_t>::max());
    const auto frame = wholeNumber(object.value(QLatin1String("frame")), std::numeric_limits<std::uint8_t>::max());
    const QJsonValue autoContinue = object.value(QLatin1String("autoContinue"));
    const auto params = sevenParams(object);
    if (!command || !frame || !autoContinue.isBool() || !params) return std::nullopt;
    MissionItem item;
    item.command = std::uint16_t(*command);
    item.frame = plainFrame(*frame);
    item.autocontinue = autoContinue.toBool();
    const auto cells = cellsOf(item);
    // params의 1~4칸은 숫자나 null이어야 하고, 5~7칸은 숫자가 아니면 NaN으로 읽어요(plan.md).
    for (qsizetype i = 0; i < qsizetype(cells.size()); ++i) {
        const QJsonValue value = params->at(i);
        if (i < 4 && !value.isDouble() && !value.isNull()) return std::nullopt;
        *cells[i] = value.isDouble() ? value.toDouble() : std::numeric_limits<double>::quiet_NaN();
    }
    return item;
}
bool sameNumber(double a, double b) { return (std::isnan(a) && std::isnan(b)) || a == b; }
// QGC의 AltitudeMode 번호예요: 1 홈 기준, 2 해수면, 4 지형(plan.md).
std::optional<int> altitudeModeOf(std::uint8_t frame)
{
    switch (frame) {
    case MAV_FRAME_GLOBAL_RELATIVE_ALT: return 1;
    case MAV_FRAME_GLOBAL: return 2;
    case MAV_FRAME_GLOBAL_TERRAIN_ALT: return 4;
    default: return std::nullopt;
    }
}
// AltitudeMode의 뜻은 QGC 판마다 달라, 줄이 읽은 그대로면 세 키를 건드리지 않아요.
void writeAltitudeKeys(QJsonObject& object, const MissionEntry& entry)
{
    const MissionItem& item = entry.item;
    const auto read = simpleItemOf(entry.json);
    if (read && read->command == item.command && read->frame == item.frame && sameNumber(read->param7, item.param7)) return;
    const auto mode = altitudeModeOf(item.frame);
    if (mode && std::isfinite(item.param7)) {
        object.insert(QLatin1String("Altitude"), item.param7);
        object.insert(QLatin1String("AltitudeMode"), *mode);
        object.insert(QLatin1String("AMSLAltAboveTerrain"), QJsonValue(QJsonValue::Null));
        return;
    }
    for (const char* key : {"Altitude", "AltitudeMode", "AMSLAltAboveTerrain"}) object.remove(QLatin1String(key));
}
QJsonValue numberOrNull(double value)
{
    return std::isfinite(value) ? QJsonValue(value) : QJsonValue(QJsonValue::Null);
}
}
std::optional<MissionEntry> entryOfObject(const QJsonObject& object, double* jumpId)
{
    const QJsonValue type = object.value(QLatin1String("type"));
    MissionEntry entry;
    entry.json = object;
    if (type == QLatin1String("ComplexItem")) {
        entry.id = nextMissionId();
        entry.locked = true;
        return entry;
    }
    if (type != QLatin1String("SimpleItem")) return std::nullopt;
    const auto item = simpleItemOf(object);
    if (!item) return std::nullopt;
    entry.id = nextMissionId();
    entry.item = *item;
    if (item->command == MAV_CMD_DO_JUMP && jumpId) *jumpId = item->param1;
    return entry;
}
QJsonObject objectOfEntry(const MissionEntry& entry, const RowPlace& place, int number, const QHash<int, int>& numberOfId)
{
    if (entry.locked) return entry.json;
    QJsonObject object = entry.json;
    MissionItem item = entry.item;
    // 점프의 첫 칸은 대상 줄의 지금 번호예요. 자동 자리 줄은 지금 쓰는 자리를 써요.
    if (item.command == MAV_CMD_DO_JUMP) {
        const auto target = numberOfId.constFind(entry.jumpTarget);
        item.param1 = target == numberOfId.constEnd() ? std::numeric_limits<double>::quiet_NaN() : double(*target);
    }
    if (place.automatic) {
        item.param5 = place.latDeg;
        item.param6 = place.lonDeg;
    }
    QJsonArray params;
    for (const double* value : cellsOf(item)) params << numberOrNull(*value);
    writeAltitudeKeys(object, entry);
    for (const char* key : {"param1", "param2", "param3", "param4", "coordinate"}) object.remove(QLatin1String(key));
    object.insert(QLatin1String("type"), QLatin1String("SimpleItem"));
    object.insert(QLatin1String("command"), int(item.command));
    object.insert(QLatin1String("frame"), int(item.frame));
    object.insert(QLatin1String("autoContinue"), item.autocontinue);
    object.insert(QLatin1String("doJumpId"), number);
    object.insert(QLatin1String("params"), params);
    return object;
}
}
