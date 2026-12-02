// [0.7.0 5.4 T8] specs/features/0.7.0-mission-code.md
// [0.7.0 3.7] specs/features/0.7.0-mission-code.md
#include "MissionCodec.h"
#include "Constants.h"
#include "MissionEdits.h"
#include "MissionIds.h"
#include "MissionRows.h"
#include <kgc/app/constants/mavlink.h>
#include <kgc/app/geo/Geodesy.h>
#include <kgc/comm/mavlink/Mavlink.h>
#include <kgc/mission/Errors.h>
#include <cmath>
#include <limits>
namespace kgc::mission {
namespace {
using kgc::app::constants::kCoordinateScale;
using kgc::app::geo::isKnownPosition;
using kgc::vehicle::firmware::MissionItem;
using kgc::vehicle::firmware::MissionRules;
using kgc::vehicle::firmware::TakeoffPlace;
using kgc::vehicle::firmware::VehicleClass;
using kgc::vehicle::firmware::usesDegrees;
constexpr auto kWireUnset = std::numeric_limits<std::int32_t>::max();
constexpr auto kWireLowest = std::numeric_limits<std::int32_t>::min();
// §3.7: 도인 틀은 도 × 1e7을, 아니면 수 그대로를 반올림해요. NaN과 int32 밖의 수는 "안 씀"인 INT32_MAX예요.
std::int32_t wireCoordinate(double value, std::uint8_t frame)
{
    const double rounded = std::round(usesDegrees(frame) ? value * kCoordinateScale : value);
    if (!(rounded <= double(kWireUnset) && rounded >= double(kWireLowest))) return kWireUnset;
    return std::int32_t(rounded);
}
// §3.7: 받은 정수를 param5·6으로 되돌려요. INT32_MAX·INT32_MIN은 도인 틀에서도 NaN이에요.
double receivedCoordinate(std::int32_t value, std::uint8_t frame)
{
    if (value == kWireUnset || value == kWireLowest) return std::numeric_limits<double>::quiet_NaN();
    return usesDegrees(frame) ? value / kCoordinateScale : double(value);
}
// 보내는 꼴을 거친 항목이 이 펌웨어의 자리 항목인지예요(자리 항목은 위도·경도가 뜻이 있어요).
bool placeItem(const MissionRules& rules, const MissionItem& wire)
{
    return rules.isPlace(wire.command) && usesDegrees(wire.frame);
}
// E5: 앱이 정한 자리를 알고 틀이 도이면 그 자리를 넣어요. 넣었으면 참이에요.
bool placeAutomatic(MissionItem& item, const MissionPlan& plan, qsizetype index)
{
    if (index >= plan.places.size()) return false;
    const RowPlace& place = plan.places.at(index);
    if (!place.automatic || !place.known || !usesDegrees(item.frame)) return false;
    item.param5 = place.latDeg;
    item.param6 = place.lonDeg;
    return true;
}
// S11: 점프가 가리키는 줄 번호(1부터, 없으면 0)예요. 두 목록의 id가 달라도 같은 줄이면 같은 수가 돼요.
double jumpRow(const QList<MissionEntry>& entries, const MissionEntry& entry)
{
    return double(indexOfId(entries, entry.jumpTarget) + 1);
}
// Q1: 기체가 값을 바꿔 저장할 수 있는데 그 값을 미리 셈할 수 없는 줄이에요.
bool readBackRow(const MissionRules& rules, VehicleClass vehicleClass, const MissionEntry& entry)
{
    return !entry.fromVehicle && !rules.normalised(vehicleClass, rules.wireForm(entry.item));
}
MissionWire wireOf(const MissionItem& item)
{
    MissionWire wire;
    wire.command = item.command;
    wire.frame = item.frame;
    wire.autocontinue = item.autocontinue ? 1 : 0;
    wire.param1 = float(item.param1);
    wire.param2 = float(item.param2);
    wire.param3 = float(item.param3);
    wire.param4 = float(item.param4);
    wire.x = wireCoordinate(item.param5, item.frame);
    wire.y = wireCoordinate(item.param6, item.frame);
    wire.z = float(item.param7);
    return wire;
}
// E1: 기체가 받고 버리는 홈 항목이라 보내는 꼴을 거치지 않아요.
MissionWire homeWire(const PlanPlace& home)
{
    MissionWire wire;
    wire.command = MAV_CMD_NAV_WAYPOINT;
    wire.frame = MAV_FRAME_GLOBAL;
    if (home.known()) {
        wire.x = wireCoordinate(home.latDeg, MAV_FRAME_GLOBAL);
        wire.y = wireCoordinate(home.lonDeg, MAV_FRAME_GLOBAL);
    }
    wire.z = std::isfinite(home.altAmslM) ? float(home.altAmslM) : 0.0F;
    return wire;
}
// 줄 하나를 보내는 꼴로 바꿔요. 한 줄 안에서는 E3 → E4 → E8 → E9 차례로 막아요.
std::expected<MissionItem, MissionError> sendItem(const MissionRules& rules, const MissionPlan& plan, qsizetype index)
{
    const MissionEntry& entry = plan.entries.at(index);
    if (entry.locked) return std::unexpected(MissionError::LockedItem);
    MissionItem item = entry.item;
    if (item.command == MAV_CMD_DO_JUMP) {
        const int target = indexOfId(plan.entries, entry.jumpTarget);
        if (target < 0) return std::unexpected(MissionError::JumpTarget);
        item.param1 = seqOfRow(rules.homeIsItem(), target + 1);
    }
    placeAutomatic(item, plan, index);
    const MissionItem wire = rules.wireForm(item);
    if (!placeItem(rules, wire)) return wire;
    // 홈이 항목인 펌웨어는 (0, 0)을 "지금 자리"로 받아 그대로 보내요.
    if (!rules.homeIsItem() && !isKnownPosition(wire.param5, wire.param6)) {
        switch (wire.command) {
        case MAV_CMD_NAV_TAKEOFF: case MAV_CMD_NAV_VTOL_TAKEOFF:
            return std::unexpected(MissionError::NoTakeoffPoint);
        case MAV_CMD_NAV_WAYPOINT: case MAV_CMD_NAV_LOITER_UNLIM: case MAV_CMD_NAV_LOITER_TIME: case MAV_CMD_NAV_LAND:
        case MAV_CMD_NAV_LOITER_TO_ALT: case MAV_CMD_NAV_VTOL_LAND:
            return std::unexpected(MissionError::NoPosition);
        default:
            break;
        }
    }
    // 지형을 못 읽은 파일의 고도예요. 0으로 바꾸지 않고 막아요.
    if (!std::isfinite(item.param7)) return std::unexpected(MissionError::NoPosition);
    return wire;
}
// S6: 틀·autocontinue와 param1~4·7(float32로 보고 NaN끼리는 같다고 봐요)을 견줘요. x·y는 samePlace가 봐요.
bool sameValues(const MissionItem& a, const MissionItem& b)
{
    return a.frame == b.frame && a.autocontinue == b.autocontinue
        && sameNumber(float(a.param1), float(b.param1)) && sameNumber(float(a.param2), float(b.param2))
        && sameNumber(float(a.param3), float(b.param3)) && sameNumber(float(a.param4), float(b.param4))
        && sameNumber(float(a.param7), float(b.param7));
}
// S7~S9: 자리를 견줘요. automatic은 E5로 앱이 정한 자리를 넣었는지예요.
bool samePlace(const MissionItem& a, const MissionItem& b, bool automatic, bool draftFromVehicle)
{
    if (automatic) {
        if (!isKnownPosition(b.param5, b.param6)) return draftFromVehicle;
        return kgc::app::geo::distanceMeters(a.param5, a.param6, b.param5, b.param6) <= kHomeHysteresisM;
    }
    return wireCoordinate(a.param5, a.frame) == wireCoordinate(b.param5, b.frame)
        && wireCoordinate(a.param6, a.frame) == wireCoordinate(b.param6, b.frame);
}
bool sameRow(const MissionRules& rules, VehicleClass vehicleClass, const MissionPlan& draft, qsizetype index,
             const QList<MissionEntry>& vehicle, bool afterUpload)
{
    const MissionEntry& mine = draft.entries.at(index);
    const MissionEntry& theirs = vehicle.at(index);
    if (mine.locked || mine.item.command != theirs.item.command) return false;
    MissionItem a = mine.item;
    MissionItem b = theirs.item;
    if (a.command == MAV_CMD_DO_JUMP) {
        a.param1 = jumpRow(draft.entries, mine);
        b.param1 = jumpRow(vehicle, theirs);
    }
    const bool automatic = placeAutomatic(a, draft, index);
    const MissionItem wireA = rules.wireForm(a);
    const MissionItem wireB = rules.wireForm(b);
    const bool place = placeItem(rules, wireA);
    const bool ignored = (a.command == MAV_CMD_NAV_TAKEOFF || a.command == MAV_CMD_NAV_VTOL_TAKEOFF)
        && rules.takeoffPlace(vehicleClass, a.command) == TakeoffPlace::Ignored;
    if (afterUpload && readBackRow(rules, vehicleClass, mine))
        return !place || ignored || samePlace(wireA, wireB, automatic, mine.fromVehicle);
    const auto normalA = rules.normalised(vehicleClass, wireA);
    const auto normalB = rules.normalised(vehicleClass, wireB);
    const bool normal = normalA && normalB;
    const MissionItem& left = normal ? *normalA : wireA;
    const MissionItem& right = normal ? *normalB : wireB;
    if (!sameValues(left, right)) return false;
    return ignored || samePlace(left, right, automatic, mine.fromVehicle);
}
}
std::expected<QList<MissionWire>, CodecFailure> encodeMission(const MissionRules& rules, const MissionPlan& plan)
{
    QList<MissionWire> wires;
    if (rules.homeIsItem()) wires << homeWire(plan.home);
    for (qsizetype index = 0; index < plan.entries.size(); ++index) {
        const auto item = sendItem(rules, plan, index);
        if (!item) return std::unexpected(CodecFailure{make(item.error()), int(index) + 1});
        wires << wireOf(*item);
    }
    for (qsizetype seq = 0; seq < wires.size(); ++seq) {
        wires[seq].seq = std::uint16_t(seq);
        wires[seq].current = seq == 0 ? 1 : 0;
    }
    return wires;
}
DecodedMission decodeMission(const MissionRules& rules, const QList<MissionWire>& wires)
{
    DecodedMission decoded;
    const bool homeIsItem = rules.homeIsItem();
    qsizetype first = 0;
    if (homeIsItem && !wires.isEmpty()) {
        const MissionWire& home = wires.first();
        decoded.home = {home.x / kCoordinateScale, home.y / kCoordinateScale, double(home.z)};
        first = 1;
    }
    for (qsizetype index = first; index < wires.size(); ++index) {
        const MissionWire& wire = wires.at(index);
        MissionEntry entry;
        entry.id = nextMissionId();
        entry.fromVehicle = true;
        MissionItem item;
        item.command = wire.command;
        item.frame = wire.frame;
        item.param1 = wire.param1;
        item.param2 = wire.param2;
        item.param3 = wire.param3;
        item.param4 = wire.param4;
        item.param7 = wire.z;
        item.autocontinue = wire.autocontinue != 0;
        item.frame = rules.receivedForm(item).frame;
        item.param5 = receivedCoordinate(wire.x, item.frame);
        item.param6 = receivedCoordinate(wire.y, item.frame);
        entry.item = rules.receivedForm(item);
        decoded.entries << entry;
    }
    // D5: 점프의 param1은 기체 번호예요. 홈 항목을 빼고 줄 자리로 바꿔 대상 id를 찾아요(param1은 온 수 그대로 둬요).
    const qsizetype count = decoded.entries.size();
    for (MissionEntry& entry : decoded.entries) {
        if (entry.item.command != MAV_CMD_DO_JUMP || !std::isfinite(entry.item.param1)) continue;
        const double index = std::trunc(entry.item.param1) - (homeIsItem ? 1 : 0);
        if (index >= 0 && index < double(count)) entry.jumpTarget = decoded.entries.at(qsizetype(index)).id;
    }
    return decoded;
}
bool sameMission(const MissionRules& rules, VehicleClass vehicleClass, const MissionPlan& draft, const QList<MissionEntry>& vehicle,
                 bool afterUpload)
{
    if (draft.entries.size() != vehicle.size()) return false;
    for (qsizetype index = 0; index < vehicle.size(); ++index)
        if (!sameRow(rules, vehicleClass, draft, index, vehicle, afterUpload)) return false;
    return true;
}
bool needsReadBack(const MissionRules& rules, VehicleClass vehicleClass, const QList<MissionEntry>& entries)
{
    for (const MissionEntry& entry : entries)
        if (readBackRow(rules, vehicleClass, entry)) return true;
    return false;
}
}
