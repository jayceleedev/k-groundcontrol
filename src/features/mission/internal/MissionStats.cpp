// [0.7.0 4.6 T6] specs/features/0.7.0-mission-code.md
#include "MissionStats.h"
#include "Constants.h"
#include <kgc/app/geo/Geodesy.h>
#include <kgc/comm/mavlink/Mavlink.h>
#include <cmath>
namespace kgc::mission {
MissionStats missionStats(const QList<MissionEntry>& entries, const MissionRows& rows, const QList<RowPlace>& places,
                          const PlanPlace& home, kgc::vehicle::firmware::VehicleClass vehicleClass)
{
    using kgc::vehicle::firmware::VehicleClass;
    const bool cruising = vehicleClass == VehicleClass::FixedWing || vehicleClass == VehicleClass::Vtol;
    const double speed = cruising ? kCruiseSpeedMs : kHoverSpeedMs;
    MissionStats stats;
    const RowPlace* previous = nullptr;
    for (qsizetype i = 0; i < entries.size() && i < places.size(); ++i) {
        const RowPlace& place = places.at(i);
        if (rows.kinds.value(i) == RowKind::Waypoint && entries.at(i).item.param1 > 0) stats.seconds += entries.at(i).item.param1;
        if (!place.known || !place.onPath) continue;
        if (previous) {
            const double flat = kgc::app::geo::distanceMeters(previous->latDeg, previous->lonDeg, place.latDeg, place.lonDeg);
            const double rise = place.heightM - previous->heightM;
            stats.distanceM += flat;
            stats.seconds += std::hypot(flat, std::isnan(rise) ? 0.0 : rise) / speed;
        }
        previous = &place;
    }
    // 끝 줄이 RTL이면 마지막 경로 점에서 H까지 수평으로 돌아가요. 가운데의 RTL은 더하지 않아요.
    const bool rtlLast = !rows.kinds.isEmpty() && rows.kinds.last() == RowKind::End
        && entries.last().item.command == MAV_CMD_NAV_RETURN_TO_LAUNCH;
    if (rtlLast && previous && home.known()) {
        const double back = kgc::app::geo::distanceMeters(previous->latDeg, previous->lonDeg, home.latDeg, home.lonDeg);
        stats.distanceM += back;
        stats.seconds += back / speed;
    }
    return stats;
}
}
