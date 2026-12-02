// [0.7.0 4.5 T5] specs/features/0.7.0-mission-code.md
#include "MissionPlaces.h"
#include "Constants.h"
#include "MissionRows.h"
#include <kgc/app/geo/Geodesy.h>
#include <kgc/comm/mavlink/Mavlink.h>
#include <QGeoCoordinate>
#include <algorithm>
#include <cmath>
namespace kgc::mission {
namespace {
using kgc::app::geo::distanceMeters;
using kgc::app::geo::isKnownPosition;
using kgc::vehicle::firmware::MissionItem;
using kgc::vehicle::firmware::TakeoffPlace;
using kgc::vehicle::firmware::VehicleClass;
using kgc::vehicle::firmware::usesDegrees;
constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
// 경로 선을 잇는 명령이에요(이륙은 따로 셈해요).
bool pathCommand(std::uint16_t command)
{
    switch (command) {
    case MAV_CMD_NAV_WAYPOINT: case MAV_CMD_NAV_LOITER_UNLIM: case MAV_CMD_NAV_LOITER_TURNS: case MAV_CMD_NAV_LOITER_TIME:
    case MAV_CMD_NAV_LOITER_TO_ALT: case MAV_CMD_NAV_SPLINE_WAYPOINT: case MAV_CMD_NAV_LAND: case MAV_CMD_NAV_VTOL_LAND:
        return true;
    default:
        return false;
    }
}
bool landingCommand(std::uint16_t command) { return command == MAV_CMD_NAV_LAND || command == MAV_CMD_NAV_VTOL_LAND; }
bool liftCommand(std::uint16_t command) { return command == MAV_CMD_NAV_TAKEOFF || command == MAV_CMD_NAV_VTOL_TAKEOFF; }
// 아는 자리만 적어요. (0, 0)과 NaN은 모르는 자리라 위도·경도가 NaN으로 남아요.
RowPlace placeAt(double latDeg, double lonDeg)
{
    RowPlace place;
    if (!isKnownPosition(latDeg, lonDeg)) return place;
    place.known = true;
    place.latDeg = latDeg;
    place.lonDeg = lonDeg;
    place.onPath = true;
    return place;
}
RowPlace placeAt(const PlanPlace& point) { return placeAt(point.latDeg, point.lonDeg); }
// 앞쪽 이륙 자리: 첫 점 쪽으로 그 거리의 절반(100~300 m), 첫 점이 없으면 기수(모르면 북) 쪽으로 300 m예요.
PlanPlace aheadOf(const QList<MissionEntry>& entries, const PlaceInput& input)
{
    if (!input.takeoffHome.known()) return {};
    const QGeoCoordinate from(input.takeoffHome.latDeg, input.takeoffHome.lonDeg);
    double distance = kTakeoffAheadMaxM;
    double azimuth = std::isnan(input.headingDeg) ? 0.0 : input.headingDeg;
    if (const auto point = firstPoint(entries)) {
        const double toPoint = distanceMeters(input.takeoffHome.latDeg, input.takeoffHome.lonDeg, point->latDeg, point->lonDeg);
        distance = std::clamp(toPoint / 2, kTakeoffAheadMinM, kTakeoffAheadMaxM);
        azimuth = from.azimuthTo(QGeoCoordinate(point->latDeg, point->lonDeg));
    }
    const QGeoCoordinate at = from.atDistanceAndAzimuth(distance, azimuth);
    return {at.latitude(), at.longitude(), kNaN};
}
// 첫 줄의 이륙(줄 종류 Takeoff)이에요. Ignored면 틀과 자기 자리를 보지 않고 이륙 H에 그려요.
RowPlace takeoffRowPlace(const QList<MissionEntry>& entries, const PlaceInput& input)
{
    const MissionEntry& entry = entries.first();
    const TakeoffPlace use = input.rules.takeoffPlace(input.vehicleClass, entry.item.command);
    if (use == TakeoffPlace::Ignored) {
        RowPlace place = placeAt(input.takeoffHome);
        place.automatic = true;
        return place;
    }
    if (!usesDegrees(entry.item.frame)) return {};
    RowPlace place;
    if (entry.ownPlace) {
        place = placeAt(entry.item.param5, entry.item.param6);
    } else {
        place = placeAt(use == TakeoffPlace::Ahead ? aheadOf(entries, input) : input.takeoffHome);
        place.automatic = true;
    }
    place.draggable = place.known;
    return place;
}
// 자동 착륙: 멀티콥터는 앞에서 가장 가까운 경로 줄(이륙 포함)의 자리이고, 없으면 H예요. 그 밖 종류는 H예요.
RowPlace automaticLandingPlace(const QList<RowPlace>& before, const PlaceInput& input)
{
    if (input.vehicleClass == VehicleClass::Multicopter) {
        for (auto it = before.crbegin(); it != before.crend(); ++it)
            if (it->known && it->onPath) return placeAt(it->latDeg, it->lonDeg);
    }
    return placeAt(input.home);
}
RowPlace ownRowPlace(const MissionEntry& entry, RowKind kind)
{
    if (!usesDegrees(entry.item.frame)) return {};
    RowPlace place = placeAt(entry.item.param5, entry.item.param6);
    const bool endOnGrid = kind == RowKind::End && entry.item.frame == MAV_FRAME_GLOBAL_RELATIVE_ALT;
    place.draggable = place.known && (kind == RowKind::Waypoint || endOnGrid);
    return place;
}
RowPlace placeOfRow(const QList<MissionEntry>& entries, const MissionRows& rows, qsizetype index,
                    const QList<RowPlace>& before, const PlaceInput& input)
{
    const MissionEntry& entry = entries.at(index);
    const MissionItem& item = entry.item;
    const RowKind kind = rows.kinds.at(index);
    if (kind == RowKind::Locked) return {};
    if (kind == RowKind::Takeoff) return takeoffRowPlace(entries, input);
    if (kind == RowKind::End && landingCommand(item.command) && !entry.ownPlace) {
        if (!usesDegrees(item.frame)) return {};
        RowPlace place = automaticLandingPlace(before, input);
        place.draggable = place.known && item.frame == MAV_FRAME_GLOBAL_RELATIVE_ALT;
        place.automatic = true;
        return place;
    }
    if (pathCommand(item.command)) return ownRowPlace(entry, kind);
    if (item.command == MAV_CMD_DO_SET_ROI_LOCATION || item.command == MAV_CMD_DO_SET_ROI) {
        RowPlace place = usesDegrees(item.frame) ? placeAt(item.param5, item.param6) : RowPlace{};
        place.onPath = false;
        return place;
    }
    // 앞에 명령 줄이 있는 목록의 첫 비행 줄인 이륙: 온 그대로 가고 옮길 수 없어요.
    if (rows.startsWithTakeoff && index == rows.lo - 1 && liftCommand(item.command)) {
        if (input.rules.takeoffPlace(input.vehicleClass, item.command) == TakeoffPlace::Ignored) return placeAt(input.takeoffHome);
        return usesDegrees(item.frame) ? placeAt(item.param5, item.param6) : RowPlace{};
    }
    return {};
}
double heightOf(const MissionItem& item, const RowPlace& place, const PlaceInput& input)
{
    if (!place.known) return kNaN;
    // ArduPilot 쿼드플레인은 이륙 고도를 틀과 상관없이 지금 자리 위 높이로 올라요.
    if (liftCommand(item.command) && input.vehicleClass == VehicleClass::Vtol
        && input.rules.takeoffPlace(input.vehicleClass, item.command) == TakeoffPlace::Ignored)
        return item.param7;
    if (item.frame == MAV_FRAME_GLOBAL_RELATIVE_ALT) return item.param7;
    if (item.frame == MAV_FRAME_GLOBAL) return item.param7 - (std::isnan(input.home.altAmslM) ? 0.0 : input.home.altAmslM);
    return 0;
}
// ①·③의 흔들림 막기: 지난 H에서 10 m 안이면 그 위도·경도를 그대로 써요.
PlanPlace steadied(const PlanPlace& vehicle, const PlanPlace& inUse)
{
    if (!inUse.known()) return vehicle;
    if (distanceMeters(inUse.latDeg, inUse.lonDeg, vehicle.latDeg, vehicle.lonDeg) > kHomeHysteresisM) return vehicle;
    return {inUse.latDeg, inUse.lonDeg, std::isnan(inUse.altAmslM) ? vehicle.altAmslM : inUse.altAmslM};
}
}
bool PlanPlace::known() const
{
    return isKnownPosition(latDeg, lonDeg);
}
HomeChoice planHome(const HomeInput& input)
{
    if (input.hasVehicle && !input.armed && input.vehicle.known()) return {steadied(input.vehicle, input.inUse)};
    if (input.hasVehicle && input.vehicleHome.known()) return {input.vehicleHome};
    if (input.hasVehicle && input.vehicle.known()) return {steadied(input.vehicle, input.inUse)};
    if (input.planned.known()) return {input.planned, true};
    if (input.firstPoint && input.firstPoint->known()) {
        const QGeoCoordinate beside = QGeoCoordinate(input.firstPoint->latDeg, input.firstPoint->lonDeg)
                                          .atDistanceAndAzimuth(kHomeBesideM, 0);
        return {{beside.latitude(), beside.longitude(), kNaN}, true, true};
    }
    return {};
}
QList<RowPlace> rowPlaces(const QList<MissionEntry>& entries, const MissionRows& rows, const PlaceInput& input)
{
    QList<RowPlace> places;
    places.reserve(entries.size());
    for (qsizetype i = 0; i < entries.size(); ++i) {
        RowPlace place = placeOfRow(entries, rows, i, places, input);
        place.heightM = heightOf(entries.at(i).item, place, input);
        places << place;
    }
    return places;
}
std::optional<PlanPlace> firstPoint(const QList<MissionEntry>& entries)
{
    for (const MissionEntry& entry : entries) {
        const MissionItem& item = entry.item;
        if (entry.locked || !entry.ownPlace || !pathCommand(item.command) || !usesDegrees(item.frame)) continue;
        if (isKnownPosition(item.param5, item.param6)) return PlanPlace{item.param5, item.param6, kNaN};
    }
    return std::nullopt;
}
void markOwnPlaces(QList<MissionEntry>& entries, const PlanPlace& reference)
{
    if (entries.isEmpty()) return;
    MissionEntry& first = entries.first();
    if (!first.locked && liftCommand(first.item.command)) {
        const MissionItem& item = first.item;
        const bool far = !reference.known()
            || distanceMeters(reference.latDeg, reference.lonDeg, item.param5, item.param6) > kHomeHysteresisM;
        first.ownPlace = usesDegrees(item.frame) && isKnownPosition(item.param5, item.param6) && far;
    }
    MissionEntry& last = entries.last();
    if (!last.locked && landingCommand(last.item.command))
        last.ownPlace = std::isfinite(last.item.param5) && std::isfinite(last.item.param6);
}
}
