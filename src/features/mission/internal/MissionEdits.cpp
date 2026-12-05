// [0.7.0 6.1-52] specs/features/0.7.0-mission.md
// [0.7.0 5.4] specs/features/0.7.0-mission-code.md
// [0.7.0 4.7 T6] specs/features/0.7.0-mission-code.md
#include "MissionEdits.h"
#include "Constants.h"
#include "MissionIds.h"
#include "MissionRows.h"
#include <kgc/comm/mavlink/Mavlink.h>
#include <cmath>
#include <limits>
namespace kgc::mission {
namespace {
using kgc::vehicle::firmware::MissionItem;
using kgc::vehicle::firmware::MissionRules;
using kgc::vehicle::firmware::VehicleClass;
bool landingEnd(std::uint16_t command) { return command == MAV_CMD_NAV_LAND || command == MAV_CMD_NAV_VTOL_LAND; }
bool sameItem(const MissionItem& a, const MissionItem& b)
{
    return a.command == b.command && a.frame == b.frame && a.autocontinue == b.autocontinue
        && sameNumber(a.param1, b.param1) && sameNumber(a.param2, b.param2) && sameNumber(a.param3, b.param3)
        && sameNumber(a.param4, b.param4) && sameNumber(a.param5, b.param5) && sameNumber(a.param6, b.param6)
        && sameNumber(a.param7, b.param7);
}
// 고도는 0.1 m 단위로 맞춰 비교하고 써요(§4.7 setEntryAltitude).
double tenths(double meters) { return std::round(meters * 10) / 10; }
// 끝 자리: 20은 자리가 없어 자기 자리, 멀티콥터의 21·85는 자동, 다른 종류의 21·85는 H를 알면 H에 자기 자리예요.
void placeEnd(MissionEntry& entry, VehicleClass vehicleClass, const PlanPlace& home)
{
    if (!landingEnd(entry.item.command)) {
        entry.ownPlace = true;
        return;
    }
    if (vehicleClass == VehicleClass::Multicopter || !home.known()) {
        entry.ownPlace = false;
        return;
    }
    entry.item.param5 = home.latDeg;
    entry.item.param6 = home.lonDeg;
    entry.ownPlace = true;
}
MissionEntry endEntry(std::uint16_t command, VehicleClass vehicleClass, const PlanPlace& home)
{
    MissionEntry entry;
    entry.id = nextMissionId();
    entry.item = newItem(command, vehicleClass, 0);
    placeEnd(entry, vehicleClass, home);
    return entry;
}
// 끝 줄이 있는 목록에서 그 줄의 명령을 바꿔요. 21 ↔ 85는 param1~4만 새 값이에요.
void replaceEnd(MissionEntry& last, std::uint16_t command, VehicleClass vehicleClass, const PlanPlace& home)
{
    const MissionItem fresh = newItem(command, vehicleClass, 0);
    if (landingEnd(command) && landingEnd(last.item.command)) {
        last.item.command = command;
        last.item.param1 = fresh.param1;
        last.item.param2 = fresh.param2;
        last.item.param3 = fresh.param3;
        last.item.param4 = fresh.param4;
        if (!last.ownPlace) placeEnd(last, vehicleClass, home);
    } else {
        last.item = fresh;
        placeEnd(last, vehicleClass, home);
    }
    last.fromVehicle = false;
}
// 첫 이륙 줄을 종류에 맞춰요. 이륙이 없는 종류면 그 줄을 빼요.
void adaptTakeoff(QList<MissionEntry>& entries, const MissionRules& rules, VehicleClass vehicleClass)
{
    const std::uint16_t takeoff = rules.takeoffCommand(vehicleClass);
    if (entries.isEmpty() || missionRows(entries, takeoff).kinds.first() != RowKind::Takeoff) return;
    if (takeoff == 0) {
        removeEntry(entries, 0);
        return;
    }
    MissionItem& item = entries.first().item;
    const bool keepPitch = vehicleClass == VehicleClass::FixedWing && std::isfinite(item.param1) && item.param1 > 0;
    item.command = takeoff;
    if (!keepPitch) item.param1 = newItem(takeoff, vehicleClass, kFirstAltitudeM).param1;
    entries.first().fromVehicle = false;
}
// ③ 종류가 다른 줄: 이륙 명령이 다르거나, 피치가 있어야 하는 종류의 22에 피치가 없거나, 내지 않는 끝인 줄이에요.
int wrongKindRow(const QList<MissionEntry>& entries, const MissionRows& rows, const MissionRules& rules, VehicleClass vehicleClass)
{
    if (rows.kinds.first() == RowKind::Takeoff) {
        const MissionItem& item = entries.first().item;
        const bool noPitch = rules.takeoffNeedsPitch(vehicleClass) && item.command == MAV_CMD_NAV_TAKEOFF
            && (item.param1 == 0 || std::isnan(item.param1));
        if (item.command != rules.takeoffCommand(vehicleClass) || noPitch) return 1;
    }
    if (rows.kinds.last() == RowKind::End && !rules.endCommands(vehicleClass).contains(entries.last().item.command))
        return int(entries.size());
    return 0;
}
}
MissionItem newItem(std::uint16_t command, VehicleClass vehicleClass, double altitudeM)
{
    MissionItem item;
    item.command = command;
    switch (command) {
    case MAV_CMD_NAV_WAYPOINT: case MAV_CMD_NAV_TAKEOFF: case MAV_CMD_NAV_VTOL_TAKEOFF:
    case MAV_CMD_NAV_LAND: case MAV_CMD_NAV_VTOL_LAND:
        item.frame = MAV_FRAME_GLOBAL_RELATIVE_ALT;
        item.param4 = std::numeric_limits<double>::quiet_NaN();
        item.param7 = landingEnd(command) ? 0.0 : altitudeM;
        // 고정익 22의 param1은 이륙 피치(°)예요. 피치가 있어야 하는 펌웨어(takeoffNeedsPitch)에서는 0이거나 모르면 다른 종류 경고가 나서(기능 스펙 6.1-52) 새 줄은 15를 써요.
        if (command == MAV_CMD_NAV_TAKEOFF && vehicleClass == VehicleClass::FixedWing) item.param1 = 15;
        break;
    default:
        item.frame = MAV_FRAME_MISSION;
        break;
    }
    item.autocontinue = true;
    return item;
}
QList<MissionEntry> newEntries(const MissionRules& rules, VehicleClass vehicleClass, const PlanPlace& home)
{
    const std::uint16_t takeoff = rules.takeoffCommand(vehicleClass);
    if (takeoff == 0) return {};
    MissionEntry first;
    first.id = nextMissionId();
    first.item = newItem(takeoff, vehicleClass, kFirstAltitudeM);
    first.ownPlace = false;
    QList<MissionEntry> entries{first};
    const QList<std::uint16_t> ends = rules.endCommands(vehicleClass);
    if (!ends.isEmpty()) entries << endEntry(ends.first(), vehicleClass, home);
    return entries;
}
bool moveEntry(QList<MissionEntry>& entries, const MissionRows& rows, int index, int by)
{
    if (by != -1 && by != 1) return false;
    const int to = index + by;
    const auto inside = [&rows](int at) { return at >= rows.lo && at <= rows.hi - 1; };
    if (!inside(index) || !inside(to) || to >= entries.size()) return false;
    entries.swapItemsAt(index, to);
    return true;
}
bool removeEntry(QList<MissionEntry>& entries, int index)
{
    if (index < 0 || index >= entries.size()) return false;
    const int id = entries.at(index).id;
    entries.removeAt(index);
    for (MissionEntry& entry : entries)
        if (entry.jumpTarget == id) entry.jumpTarget = 0;
    return true;
}
bool setEndCommand(QList<MissionEntry>& entries, const MissionRows& rows, std::uint16_t command, VehicleClass vehicleClass,
                   const PlanPlace& home)
{
    const bool hasEnd = !entries.isEmpty() && !rows.kinds.isEmpty() && rows.kinds.last() == RowKind::End;
    if (command == 0) return hasEnd && removeEntry(entries, int(entries.size()) - 1);
    if (!hasEnd) {
        entries << endEntry(command, vehicleClass, home);
        return true;
    }
    MissionEntry& last = entries.last();
    if (last.item.command != command) {
        replaceEnd(last, command, vehicleClass, home);
        return true;
    }
    // 같은 명령: H를 몰라 자동이던 고정익·VTOL 착륙만 H에 자기 자리를 얻어요.
    if (!landingEnd(command) || last.ownPlace || vehicleClass == VehicleClass::Multicopter || !home.known()) return false;
    placeEnd(last, vehicleClass, home);
    return true;
}
bool setEntryAltitude(MissionEntry& entry, RowKind kind, double meters)
{
    if (!altitudeEditable(entry, kind) || !std::isfinite(meters)) return false;
    const double value = tenths(meters);
    if (value < kAltitudeMinM || value > kAltitudeMaxM) return false;
    if (std::isfinite(entry.item.param7) && tenths(entry.item.param7) == value) return false;
    entry.item.param7 = value;
    entry.fromVehicle = false;
    return true;
}
void adaptEntries(QList<MissionEntry>& entries, const MissionRules& rules, VehicleClass vehicleClass, const PlanPlace& home)
{
    adaptTakeoff(entries, rules, vehicleClass);
    const MissionRows rows = missionRows(entries, rules.takeoffCommand(vehicleClass));
    if (rows.kinds.isEmpty() || rows.kinds.last() != RowKind::End) return;
    const QList<std::uint16_t> ends = rules.endCommands(vehicleClass);
    const std::uint16_t command = entries.last().item.command;
    // 내는 끝도 다시 정해 자동 착륙이 멀티콥터를 떠날 때 자기 자리가 되게 해요.
    setEndCommand(entries, rows, ends.contains(command) ? command : ends.value(0, 0), vehicleClass, home);
}
RowWarning rowWarning(const QList<MissionEntry>& entries, const MissionRows& rows, const MissionRules& rules,
                      VehicleClass vehicleClass, std::optional<double> landingValue)
{
    if (entries.isEmpty()) return {};
    for (qsizetype i = 0; i < entries.size(); ++i)
        if (entries.at(i).locked) return {MissionWarning::Pattern, int(i) + 1};
    for (qsizetype i = 0; i < entries.size(); ++i)
        if (jumpMissing(entries, int(i))) return {MissionWarning::JumpTarget, int(i) + 1};
    if (const int row = wrongKindRow(entries, rows, rules, vehicleClass)) return {MissionWarning::WrongKind, row};
    // 고정익은 84로 날아오르지 않아요(Plane이 건너뛰어요).
    const bool flatTakeoff = vehicleClass == VehicleClass::FixedWing && rows.startsWithTakeoff
        && entries.at(rows.lo - 1).item.command == MAV_CMD_NAV_VTOL_TAKEOFF;
    if (rules.needsTakeoff(vehicleClass) && (!rows.startsWithTakeoff || flatTakeoff)) return {MissionWarning::NoTakeoff, 0};
    if (rules.landingRequired(vehicleClass, landingValue, rows.startsWithTakeoff) && !rows.hasLanding)
        return {MissionWarning::NoLanding, 0};
    return {};
}
bool amendEntries(QList<MissionEntry>& entries, const QList<MissionReadBack>& rows)
{
    bool changed = false;
    for (const MissionReadBack& row : rows) {
        const int index = indexOfId(entries, row.id);
        if (index < 0 || !sameItem(entries.at(index).item, row.sent)) continue;
        entries[index].item = row.stored;
        entries[index].fromVehicle = true;
        changed = true;
    }
    return changed;
}
int indexOfId(const QList<MissionEntry>& entries, int id)
{
    if (id <= 0) return -1;
    for (qsizetype i = 0; i < entries.size(); ++i)
        if (entries.at(i).id == id) return int(i);
    return -1;
}
bool jumpMissing(const QList<MissionEntry>& entries, int index)
{
    if (index < 0 || index >= entries.size()) return false;
    const MissionEntry& entry = entries.at(index);
    return !entry.locked && entry.item.command == MAV_CMD_DO_JUMP && indexOfId(entries, entry.jumpTarget) == -1;
}
bool sameEntries(const QList<MissionEntry>& a, const QList<MissionEntry>& b)
{
    if (a.size() != b.size()) return false;
    for (qsizetype i = 0; i < a.size(); ++i) {
        const MissionEntry& left = a.at(i);
        const MissionEntry& right = b.at(i);
        if (left.locked != right.locked || !sameItem(left.item, right.item)) return false;
        if (indexOfId(a, left.jumpTarget) != indexOfId(b, right.jumpTarget)) return false;
        if (left.locked && left.json != right.json) return false;
    }
    return true;
}
bool sameNumber(double a, double b) { return (std::isnan(a) && std::isnan(b)) || a == b; }
}
