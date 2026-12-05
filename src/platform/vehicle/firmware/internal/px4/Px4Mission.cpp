// [0.7.0 6.1-52] specs/features/0.7.0-mission.md
// [0.7.0 3.5–3.9 T3] specs/features/0.7.0-mission-code.md
#include "Px4Mission.h"
#include "Constants.h"
#include "Steps.h"
#include <kgc/comm/mavlink/Mavlink.h>
#include <QVersionNumber>
#include <array>
#include <cmath>
namespace kgc::vehicle::firmware {
namespace {
using Params = std::array<double, 4>;
// 모드 값은 PX4 px4_custom_mode.h의 주 모드·보조 모드예요. 4 Auto의 보조 모드는 3 Hold(Loiter)·4 Mission·5 Return(RTL)이에요.
bool flies(VehicleClass vehicleClass)
{
    return vehicleClass == VehicleClass::Multicopter || vehicleClass == VehicleClass::FixedWing
        || vehicleClass == VehicleClass::Vtol;
}
bool hasWings(VehicleClass vehicleClass)
{
    return vehicleClass == VehicleClass::FixedWing || vehicleClass == VehicleClass::Vtol;
}
std::uint8_t alignedFrame(std::uint8_t frame, bool place)
{
    switch (frame) {
    case MAV_FRAME_GLOBAL_INT: frame = MAV_FRAME_GLOBAL; break;
    case MAV_FRAME_GLOBAL_RELATIVE_ALT_INT: frame = MAV_FRAME_GLOBAL_RELATIVE_ALT; break;
    case MAV_FRAME_GLOBAL_TERRAIN_ALT_INT: frame = MAV_FRAME_GLOBAL_TERRAIN_ALT; break;
    default: break;
    }
    // 자리가 아닌 명령은 전역 틀로 받지 않는 펌웨어가 있어 온 수 그대로인 틀로 보내요.
    return usesDegrees(frame) && !place ? std::uint8_t(MAV_FRAME_MISSION) : frame;
}
// 선 위의 칸은 float32라서 먼저 그 값으로 맞춰요.
double cell(double value) { return static_cast<float>(value); }
double oneIfPositive(double value) { return value > 0 ? 1.0 : 0.0; }
double heading(double degrees)
{
    if (std::isnan(degrees)) return degrees;
    double turned = std::fmod(degrees, 360);
    if (turned < 0) turned += 360;
    // PX4는 float32 라디안으로 두었다 되돌리므로 0.001°에 맞춰야 되읽은 것과 같아요.
    turned = std::round(turned * 1000) / 1000;
    return turned == 360 ? 0.0 : turned;
}
// 자리 명령(전역 틀)을 저장했다가 되돌려 줄 param1~4예요.
std::optional<Params> storedPlace(std::uint16_t command, const Params& p)
{
    switch (command) {
    case MAV_CMD_NAV_WAYPOINT: return Params{p[0], p[1], 0, heading(p[3])};
    case MAV_CMD_NAV_LOITER_UNLIM: return Params{0, 0, p[2], heading(p[3])};
    case MAV_CMD_NAV_LOITER_TIME: return Params{p[0], oneIfPositive(p[1]), p[2], oneIfPositive(p[3])};
    case MAV_CMD_NAV_LAND:
        // param1(중단 고도)은 1.18만 저장해요.
        if (p[0] != 0) return std::nullopt;
        return Params{0, std::trunc(p[1]), 0, heading(p[3])};
    case MAV_CMD_NAV_TAKEOFF: case MAV_CMD_NAV_VTOL_TAKEOFF: case MAV_CMD_NAV_VTOL_LAND: return Params{0, 0, 0, heading(p[3])};
    case MAV_CMD_NAV_LOITER_TO_ALT: return Params{oneIfPositive(p[0]), p[1], 0, oneIfPositive(p[3])};
    default: return Params{};
    }
}
// 자리가 아닌 명령(틀 2)을 저장했다가 되돌려 줄 param1~4예요.
std::optional<Params> storedPlain(std::uint16_t command, const Params& p)
{
    if (command != MAV_CMD_DO_JUMP) return p;
    const bool fits = p[0] >= 0 && p[0] <= kSigned16Max && p[1] >= 0 && p[1] <= kUnsigned16Max;
    if (!fits) return std::nullopt;
    return Params{std::trunc(p[0]), std::trunc(p[1]), p[2], p[3]};
}
}
int Px4Mission::planFirmwareType() const { return MAV_AUTOPILOT_PX4; }
bool Px4Mission::homeIsItem() const { return false; }
bool Px4Mission::keepsOldOnFailure() const { return true; }
UploadCancel Px4Mission::uploadCancel() const { return UploadCancel::Ack; }
bool Px4Mission::hasMissionId() const { return true; }
QList<std::uint32_t> Px4Mission::missionModes(VehicleClass vehicleClass) const
{
    if (vehicleClass == VehicleClass::Unknown) return {};
    return {px4Mode(4, 4)};
}
QList<std::uint32_t> Px4Mission::modesAfterRtlItem(VehicleClass vehicleClass) const
{
    if (vehicleClass == VehicleClass::Unknown) return {};
    return {px4Mode(4, 5)};
}
bool Px4Mission::launchesOnGround(VehicleClass vehicleClass) const { return flies(vehicleClass); }
bool Px4Mission::needsTakeoff(VehicleClass) const { return false; }
std::uint16_t Px4Mission::takeoffCommand(VehicleClass vehicleClass) const
{
    if (vehicleClass == VehicleClass::Vtol) return MAV_CMD_NAV_VTOL_TAKEOFF;
    return flies(vehicleClass) ? std::uint16_t(MAV_CMD_NAV_TAKEOFF) : std::uint16_t(0);
}
// PX4는 22의 param1을 0으로 저장해서 피치로 종류를 가리지 않아요. 범용도 이것을 이어받아요.
bool Px4Mission::takeoffNeedsPitch(VehicleClass) const { return false; }
QList<std::uint16_t> Px4Mission::endCommands(VehicleClass vehicleClass) const
{
    switch (vehicleClass) {
    case VehicleClass::Multicopter: return {MAV_CMD_NAV_RETURN_TO_LAUNCH, MAV_CMD_NAV_LAND};
    case VehicleClass::FixedWing: return {MAV_CMD_NAV_LAND};
    case VehicleClass::Vtol: return {MAV_CMD_NAV_VTOL_LAND};
    case VehicleClass::Other: return {MAV_CMD_NAV_RETURN_TO_LAUNCH};
    case VehicleClass::Unknown: break;
    }
    return {};
}
EndWithoutItem Px4Mission::endWithoutItem(VehicleClass vehicleClass) const
{
    if (vehicleClass == VehicleClass::Multicopter) return EndWithoutItem::Hover;
    return hasWings(vehicleClass) ? EndWithoutItem::Circle : EndWithoutItem::Unknown;
}
TakeoffPlace Px4Mission::takeoffPlace(VehicleClass vehicleClass, std::uint16_t command) const
{
    // 멀티콥터는 오른 뒤 그 점으로 가고, 고정익은 방향으로만 쓰고, VTOL 이륙(84)은 오른 뒤 그쪽으로 전환해 가요.
    const bool ahead = command == MAV_CMD_NAV_VTOL_TAKEOFF || vehicleClass == VehicleClass::FixedWing;
    return ahead ? TakeoffPlace::Ahead : TakeoffPlace::AtHome;
}
bool Px4Mission::keepsHold(VehicleClass vehicleClass) const { return vehicleClass == VehicleClass::Multicopter; }
bool Px4Mission::isPlace(std::uint16_t command) const
{
    // parse_mavlink_mission_item의 전역 틀 가지에서 펜스·랠리를 뺀 것이에요.
    switch (command) {
    case MAV_CMD_NAV_WAYPOINT: case MAV_CMD_NAV_LOITER_UNLIM: case MAV_CMD_NAV_LOITER_TIME: case MAV_CMD_NAV_LAND:
    case MAV_CMD_NAV_TAKEOFF: case MAV_CMD_NAV_LOITER_TO_ALT: case MAV_CMD_NAV_ROI: case MAV_CMD_NAV_VTOL_TAKEOFF:
    case MAV_CMD_NAV_VTOL_LAND: case MAV_CMD_DO_SET_ROI_LOCATION: case MAV_CMD_DO_SET_ROI: case MAV_CMD_CONDITION_GATE:
        return true;
    default:
        return false;
    }
}
MissionItem Px4Mission::wireForm(const MissionItem& item) const
{
    // 수는 바꾸지 않아요. NaN은 "그대로"라는 뜻이라 온 그대로 돌아가야 해요.
    MissionItem wire = item;
    wire.frame = alignedFrame(item.frame, isPlace(item.command));
    return wire;
}
MissionItem Px4Mission::receivedForm(const MissionItem& item) const { return wireForm(item); }
std::optional<MissionItem> Px4Mission::normalised(VehicleClass vehicleClass, const MissionItem& item) const
{
    if (vehicleClass == VehicleClass::Unknown) return std::nullopt;
    const Params p{cell(item.param1), cell(item.param2), cell(item.param3), cell(item.param4)};
    std::optional<Params> stored;
    if (usesDegrees(item.frame) && isPlace(item.command)) stored = storedPlace(item.command, p);
    else if (item.frame == MAV_FRAME_MISSION) stored = storedPlain(item.command, p);
    if (!stored) return std::nullopt;
    MissionItem value = item;
    value.param1 = (*stored)[0];
    value.param2 = (*stored)[1];
    value.param3 = (*stored)[2];
    value.param4 = (*stored)[3];
    value.param7 = cell(item.param7);
    return value;
}
QList<CommandStep> Px4Mission::startSteps(VehicleClass vehicleClass, bool armed, qint64 modeId) const
{
    if (!flies(vehicleClass)) return {};
    const auto modes = missionModes(vehicleClass);
    QList<CommandStep> steps;
    // 이미 미션 모드인 채 시동을 걸면 홈이 옮겨지지 않을 수 있어(1.17은 늘) 옛 홈 고도와 옛 RTL 자리를 써요. Hold로 먼저 바꿔요.
    if (!armed && modeId == modes.first()) steps.append(modeStep(4, 3, {px4Mode(4, 3)}));
    steps.append(missionStartStep(0, modes, true));
    return steps;
}
QList<CommandStep> Px4Mission::airSteps(VehicleClass vehicleClass, int row, bool rtlItem) const
{
    if (!flies(vehicleClass)) return {};
    const auto modes = missionModes(vehicleClass);
    // PX4의 항목 번호는 0부터라 줄 번호보다 하나 작아요.
    return {missionStartStep(row - 1, rtlItem ? modes + modesAfterRtlItem(vehicleClass) : modes, std::nullopt)};
}
QList<CommandStep> Px4Mission::continueSteps(VehicleClass vehicleClass, int, bool rtlItem) const
{
    if (!flies(vehicleClass)) return {};
    const auto modes = missionModes(vehicleClass);
    return {modeStep(4, 4, rtlItem ? modes + modesAfterRtlItem(vehicleClass) : modes)};
}
bool Px4Mission::confirmsCurrent() const { return true; }
bool Px4Mission::reportsState(const QString& firmwareVersion) const
{
    return QVersionNumber::fromString(firmwareVersion) >= QVersionNumber(kPx4MissionStateMajor, kPx4MissionStateMinor, 0);
}
MissionOutcome Px4Mission::outcome(int missionState, int total, bool homeKnown, bool lastItemDone, const QString& firmwareVersion) const
{
    if (!reportsState(firmwareVersion)) return lastItemDone ? MissionOutcome::Finished : MissionOutcome::Unknown;
    if (missionState == MISSION_STATE_COMPLETE) return MissionOutcome::Finished;
    if (missionState == MISSION_STATE_NO_MISSION && total > 0 && homeKnown) return MissionOutcome::Rejected;
    return MissionOutcome::Unknown;
}
bool Px4Mission::isRejectText(const QString& text) const
{
    return text.startsWith(QStringLiteral("Mission rejected")) || text.startsWith(QStringLiteral("Geofence"));
}
bool Px4Mission::deniedMeansRejected() const { return true; }
QString Px4Mission::restartParam() const { return {}; }
bool Px4Mission::restartBlocksAir(VehicleClass) const { return false; }
QString Px4Mission::landingParam() const { return QStringLiteral("MIS_TKO_LAND_REQ"); }
bool Px4Mission::landingRequired(VehicleClass vehicleClass, std::optional<double> landingParamValue, bool hasTakeoff) const
{
    if (!hasWings(vehicleClass)) return false;
    if (!landingParamValue) return true;
    // FeasibilityChecker.cpp(1.18): 2·3은 늘, 4·5는 이륙이 있을 때 착륙이 있어야 해요.
    if (*landingParamValue == 2 || *landingParamValue == 3) return true;
    return (*landingParamValue == 4 || *landingParamValue == 5) && hasTakeoff;
}
}
