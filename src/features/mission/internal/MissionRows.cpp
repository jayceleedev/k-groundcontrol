// [0.7.0 4.4 T4] specs/features/0.7.0-mission-code.md
#include "MissionRows.h"
#include "Constants.h"
#include <kgc/app/geo/Geodesy.h>
#include <kgc/comm/mavlink/Mavlink.h>
#include <algorithm>
#include <cmath>
#include <limits>
namespace kgc::mission {
namespace {
using kgc::vehicle::firmware::isNavCommand;
bool takeoffCommandOf(std::uint16_t command)
{
    return command == MAV_CMD_NAV_TAKEOFF || command == MAV_CMD_NAV_VTOL_TAKEOFF;
}
bool endCommandOf(std::uint16_t command)
{
    return command == MAV_CMD_NAV_RETURN_TO_LAUNCH || command == MAV_CMD_NAV_LAND || command == MAV_CMD_NAV_VTOL_LAND;
}
// 패턴 줄은 item이 기본값이지만 명령 번호와 상관없이 비행 줄이 아니라고 분명히 봐요.
bool flyingRow(const MissionEntry& entry)
{
    return !entry.locked && isNavCommand(entry.item.command);
}
RowKind rowKindAt(const QList<MissionEntry>& entries, qsizetype index)
{
    const MissionEntry& entry = entries.at(index);
    const auto& item = entry.item;
    if (entry.locked) return RowKind::Locked;
    if (index == 0 && takeoffCommandOf(item.command)) return RowKind::Takeoff;
    if (index == entries.size() - 1 && endCommandOf(item.command)) return RowKind::End;
    if (item.command == MAV_CMD_NAV_WAYPOINT && item.frame == MAV_FRAME_GLOBAL_RELATIVE_ALT
        && kgc::app::geo::isKnownPosition(item.param5, item.param6) && std::isfinite(item.param7))
        return RowKind::Waypoint;
    return RowKind::Other;
}
// 첫 비행 줄(93 지연은 건너뛰어요)의 자리예요. 없으면 -1이에요.
qsizetype firstFlyingIndex(const QList<MissionEntry>& entries)
{
    for (qsizetype i = 0; i < entries.size(); ++i)
        if (flyingRow(entries.at(i)) && entries.at(i).item.command != MAV_CMD_NAV_DELAY) return i;
    return -1;
}
}
MissionRows missionRows(const QList<MissionEntry>& entries, std::uint16_t takeoffCommand)
{
    MissionRows rows;
    bool anyTakeoff = false;
    for (qsizetype i = 0; i < entries.size(); ++i) {
        rows.kinds << rowKindAt(entries, i);
        const MissionEntry& entry = entries.at(i);
        if (entry.locked) continue;
        anyTakeoff |= takeoffCommandOf(entry.item.command);
        rows.hasLanding |= entry.item.command == MAV_CMD_NAV_LAND || entry.item.command == MAV_CMD_NAV_VTOL_LAND;
    }
    const qsizetype first = firstFlyingIndex(entries);
    rows.startsWithTakeoff = first >= 0 && takeoffCommandOf(entries.at(first).item.command);
    rows.lo = rows.startsWithTakeoff ? int(first) + 1 : 0;
    const bool endLast = !rows.kinds.isEmpty() && rows.kinds.last() == RowKind::End;
    rows.hi = endLast ? int(entries.size()) - 1 : int(entries.size());
    rows.virtualTop = takeoffCommand != 0 && !anyTakeoff;
    rows.virtualBottom = !endLast;
    for (qsizetype i = rows.lo; i < entries.size(); ++i) {
        if (flyingRow(entries.at(i))) {
            rows.airStartRow = int(i) + 1;
            break;
        }
    }
    return rows;
}
int insertIndex(const MissionRows& rows, int selectedId, int selectedIndex)
{
    if (selectedId == kTopRow) return rows.lo;
    if (selectedId <= 0 || selectedIndex < 0) return rows.hi;
    return std::clamp(selectedIndex + 1, rows.lo, rows.hi);
}
int handleIndex(const MissionRows& rows, int beforeIndex)
{
    return std::clamp(beforeIndex, rows.lo, rows.hi);
}
double inheritedAltitude(const QList<MissionEntry>& entries, int index)
{
    for (int i = std::min<int>(index, int(entries.size())) - 1; i >= 0; --i) {
        const MissionEntry& entry = entries.at(i);
        const double altitude = entry.item.param7;
        if (flyingRow(entry) && entry.item.frame == MAV_FRAME_GLOBAL_RELATIVE_ALT
            && altitude >= kAltitudeMinM && altitude <= kAltitudeMaxM)
            return altitude;
    }
    return kFirstAltitudeM;
}
int seqOfRow(bool homeIsItem, int row)
{
    return homeIsItem ? row : row - 1;
}
int rowOfSeq(bool homeIsItem, int seq, int total)
{
    if (seq < 0 || total <= 0 || total == std::numeric_limits<std::uint16_t>::max()) return 0;
    return homeIsItem ? seq : seq + 1;
}
bool altitudeEditable(const MissionEntry& entry, RowKind kind)
{
    return (kind == RowKind::Takeoff || kind == RowKind::Waypoint) && entry.item.frame == MAV_FRAME_GLOBAL_RELATIVE_ALT;
}
}
