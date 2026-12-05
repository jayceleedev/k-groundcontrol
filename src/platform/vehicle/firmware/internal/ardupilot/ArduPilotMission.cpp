// [0.7.0 6.1-52] specs/features/0.7.0-mission.md
// [0.7.0 3.5–3.9 T3] specs/features/0.7.0-mission-code.md
#include "ArduPilotMission.h"
#include "Constants.h"
#include "Steps.h"
#include <kgc/app/constants/mavlink.h>
#include <kgc/comm/mavlink/Mavlink.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
namespace kgc::vehicle::firmware {
namespace {
using kgc::app::constants::kCentimetresPerMetre;
using kgc::app::constants::kCoordinateScale;
using Params = std::array<float, 4>;
constexpr double kNoValue = std::numeric_limits<double>::quiet_NaN();
// 모드 번호는 ArduPilot mode.h 그대로예요. Copter 3 AUTO·4 GUIDED·27 AUTO_RTL, Plane 10 AUTO·11 RTL·20 QLAND·21 QRTL, Rover 10 AUTO.
bool launches(VehicleClass vehicleClass)
{
    return vehicleClass == VehicleClass::FixedWing || vehicleClass == VehicleClass::Vtol;
}
bool flies(VehicleClass vehicleClass)
{
    return vehicleClass == VehicleClass::Multicopter || launches(vehicleClass);
}
std::uint8_t alignedFrame(std::uint8_t frame, bool place)
{
    switch (frame) {
    case MAV_FRAME_GLOBAL_INT: frame = MAV_FRAME_GLOBAL; break;
    case MAV_FRAME_GLOBAL_RELATIVE_ALT_INT: frame = MAV_FRAME_GLOBAL_RELATIVE_ALT; break;
    case MAV_FRAME_GLOBAL_TERRAIN_ALT_INT: frame = MAV_FRAME_GLOBAL_TERRAIN_ALT; break;
    default: break;
    }
    // 자리가 아닌 명령의 전역 틀은 기체가 x·y를 도로 읽지 않아서 온 수 그대로인 틀로 보내요.
    return usesDegrees(frame) && !place ? std::uint8_t(MAV_FRAME_MISSION) : frame;
}
double zeroIfMissing(double value) { return std::isnan(value) ? 0.0 : value; }
double nudgedAltitude(double metres)
{
    const double centimetres = std::round(metres * kCentimetresPerMetre);
    // 기체가 z × 100을 0 쪽으로 자르므로 원하는 cm보다 0에서 조금 더 멀게 보내요.
    return centimetres / kCentimetresPerMetre + (centimetres < 0 ? -kMissionAltitudeNudgeM : kMissionAltitudeNudgeM);
}
bool fitsUnsigned16(float value) { return value >= 0 && value <= kUnsigned16Max; }
std::optional<Params> storedWaypoint(VehicleClass vehicleClass, const Params& p)
{
    if (!launches(vehicleClass)) {
        if (!fitsUnsigned16(p[0])) return std::nullopt;
        return Params{std::trunc(p[0]), 0, 0, 0};
    }
    // Plane은 16의 두 칸(도착 반지름·지나는 거리)을 8비트로 담아요. 음수인 지나는 거리는 255로 되돌아와요.
    if (p[1] < 0) return std::nullopt;
    const float passBy = p[2] < 0 ? kUnsigned8Max : std::min(std::trunc(p[2]), kUnsigned8Max);
    return Params{0, std::min(std::trunc(p[1]), kUnsigned8Max), passBy, 0};
}
std::optional<Params> storedTurns(const Params& p)
{
    const float turns = p[0];
    const float radius = std::abs(p[2]);
    if (turns < 0 || turns > kUnsigned8Max || radius > kTurnsRadiusMaxM) return std::nullopt;
    // 한 바퀴보다 적은 수는 1/4 바퀴로, 255 m보다 큰 반지름은 10 m 단위로 담아요.
    const bool part = turns > 0 && turns < 1;
    if (part && std::trunc(turns * 4) != turns * 4) return std::nullopt;
    const float kept = radius <= kUnsigned8Max ? std::trunc(radius) : std::trunc(radius / 10) * 10;
    return Params{part ? turns : std::trunc(turns), 0, std::copysign(kept, p[2]), p[3] > 0 ? 1.0F : 0.0F};
}
// 기체가 저장했다가 되돌려 줄 param1~4예요. 표에 없는 명령이거나 칸에 들어가지 않으면 값이 없어요.
std::optional<Params> storedParams(VehicleClass vehicleClass, std::uint16_t command, const Params& p)
{
    switch (command) {
    case MAV_CMD_NAV_WAYPOINT: return storedWaypoint(vehicleClass, p);
    case MAV_CMD_NAV_LOITER_UNLIM:
        if (std::abs(p[2]) > kUnsigned16Max) return std::nullopt;
        return Params{0, 0, std::trunc(p[2]), 0};
    case MAV_CMD_NAV_LOITER_TURNS: return storedTurns(p);
    case MAV_CMD_NAV_LOITER_TIME:
        if (!fitsUnsigned16(p[0])) return std::nullopt;
        return Params{std::trunc(p[0]), 0, p[2] < 0 ? -1.0F : 1.0F, p[3] > 0 ? 1.0F : 0.0F};
    case MAV_CMD_NAV_RETURN_TO_LAUNCH: case MAV_CMD_NAV_VTOL_TAKEOFF: case MAV_CMD_DO_LAND_START:
    case MAV_CMD_DO_SET_ROI_NONE: case MAV_CMD_IMAGE_STOP_CAPTURE: case MAV_CMD_VIDEO_STOP_CAPTURE:
        return Params{};
    case MAV_CMD_NAV_LAND:
        if (!fitsUnsigned16(p[0])) return std::nullopt;
        return Params{std::trunc(p[0]), 0, 0, 1};
    case MAV_CMD_NAV_TAKEOFF: case MAV_CMD_NAV_VTOL_LAND:
        if (!fitsUnsigned16(p[0])) return std::nullopt;
        return Params{std::trunc(p[0]), 0, 0, 0};
    case MAV_CMD_NAV_LOITER_TO_ALT:
        if (std::abs(p[1]) > kUnsigned16Max) return std::nullopt;
        return Params{0, std::trunc(p[1]), 0, p[3]};
    case MAV_CMD_DO_JUMP:
        if (!fitsUnsigned16(p[0]) || p[1] < -1 || p[1] > kSigned16Max) return std::nullopt;
        return Params{std::trunc(p[0]), std::trunc(p[1]), 0, 0};
    case MAV_CMD_DO_CHANGE_SPEED: return Params{p[0], p[1], p[2], 0};
    case MAV_CMD_NAV_DELAY: case MAV_CMD_CONDITION_DELAY: case MAV_CMD_CONDITION_DISTANCE:
    case MAV_CMD_CONDITION_YAW: case MAV_CMD_IMAGE_START_CAPTURE:
        return p;
    case MAV_CMD_NAV_PAYLOAD_PLACE: case MAV_CMD_DO_SET_HOME: case MAV_CMD_DO_SET_ROI_LOCATION: case MAV_CMD_DO_SET_ROI:
        return Params{p[0], 0, 0, 0};
    case MAV_CMD_DO_SET_CAM_TRIGG_DIST: return Params{p[0], 0, p[2] > 0 ? 1.0F : 0.0F, 0};
    default: return std::nullopt;
    }
}
}
int ArduPilotMission::planFirmwareType() const { return MAV_AUTOPILOT_ARDUPILOTMEGA; }
bool ArduPilotMission::homeIsItem() const { return true; }
bool ArduPilotMission::keepsOldOnFailure() const { return false; }
UploadCancel ArduPilotMission::uploadCancel() const { return UploadCancel::ClearAll; }
bool ArduPilotMission::hasMissionId() const { return false; }
QList<std::uint32_t> ArduPilotMission::missionModes(VehicleClass vehicleClass) const
{
    switch (vehicleClass) {
    // ArduCopter는 27(AUTO_RTL)을 청했을 때만 이 모드를 보여요. 앱이 거는 모드는 첫째예요.
    case VehicleClass::Multicopter: return {3, 27};
    case VehicleClass::FixedWing: case VehicleClass::Vtol: case VehicleClass::Other: return {10};
    case VehicleClass::Unknown: break;
    }
    return {};
}
QList<std::uint32_t> ArduPilotMission::modesAfterRtlItem(VehicleClass vehicleClass) const
{
    // RTL 항목은 곧바로 실행돼 HEARTBEAT가 AUTO를 보이지 않고, 쿼드플레인은 Q_RTL_MODE에 따라 바로 21이 돼요.
    if (launches(vehicleClass)) return {11, 20, 21};
    return {};
}
bool ArduPilotMission::launchesOnGround(VehicleClass vehicleClass) const { return launches(vehicleClass); }
bool ArduPilotMission::needsTakeoff(VehicleClass vehicleClass) const
{
    // 이륙 항목 없이 시작하면 Copter는 시동만 걸린 채 실패하고, Plane은 서 있고, QuadPlane은 시동을 거부해요.
    return flies(vehicleClass);
}
std::uint16_t ArduPilotMission::takeoffCommand(VehicleClass vehicleClass) const
{
    if (vehicleClass == VehicleClass::Vtol) return MAV_CMD_NAV_VTOL_TAKEOFF;
    return flies(vehicleClass) ? std::uint16_t(MAV_CMD_NAV_TAKEOFF) : std::uint16_t(0);
}
// 고정익의 22는 param1이 이륙 최소 피치(°)라 0이나 모름이면 다른 종류에서 온 줄로 봐요.
bool ArduPilotMission::takeoffNeedsPitch(VehicleClass vehicleClass) const { return vehicleClass == VehicleClass::FixedWing; }
QList<std::uint16_t> ArduPilotMission::endCommands(VehicleClass vehicleClass) const
{
    switch (vehicleClass) {
    case VehicleClass::Multicopter:
    case VehicleClass::FixedWing: return {MAV_CMD_NAV_RETURN_TO_LAUNCH, MAV_CMD_NAV_LAND};
    case VehicleClass::Vtol: return {MAV_CMD_NAV_VTOL_LAND, MAV_CMD_NAV_RETURN_TO_LAUNCH};
    case VehicleClass::Other: return {MAV_CMD_NAV_RETURN_TO_LAUNCH};
    case VehicleClass::Unknown: break;
    }
    return {};
}
EndWithoutItem ArduPilotMission::endWithoutItem(VehicleClass vehicleClass) const
{
    if (vehicleClass == VehicleClass::Multicopter) return EndWithoutItem::Hover;
    return launches(vehicleClass) ? EndWithoutItem::Rtl : EndWithoutItem::Unknown;
}
TakeoffPlace ArduPilotMission::takeoffPlace(VehicleClass, std::uint16_t) const { return TakeoffPlace::Ignored; }
bool ArduPilotMission::keepsHold(VehicleClass vehicleClass) const { return vehicleClass == VehicleClass::Multicopter; }
bool ArduPilotMission::isPlace(std::uint16_t command) const
{
    // Plane 4.7.3 AP_Mission.cpp stored_in_location에서 펜스·랠리 여섯을 뺀 것이에요.
    switch (command) {
    case MAV_CMD_NAV_WAYPOINT: case MAV_CMD_NAV_LOITER_UNLIM: case MAV_CMD_NAV_LOITER_TURNS: case MAV_CMD_NAV_LOITER_TIME:
    case MAV_CMD_NAV_LAND: case MAV_CMD_NAV_TAKEOFF: case MAV_CMD_NAV_CONTINUE_AND_CHANGE_ALT: case MAV_CMD_NAV_LOITER_TO_ALT:
    case MAV_CMD_NAV_ARC_WAYPOINT: case MAV_CMD_NAV_SPLINE_WAYPOINT: case MAV_CMD_NAV_VTOL_TAKEOFF: case MAV_CMD_NAV_VTOL_LAND:
    case MAV_CMD_NAV_GUIDED_ENABLE: case MAV_CMD_NAV_PAYLOAD_PLACE: case MAV_CMD_DO_SET_HOME: case MAV_CMD_DO_RETURN_PATH_START:
    case MAV_CMD_DO_LAND_START: case MAV_CMD_DO_GO_AROUND: case MAV_CMD_DO_SET_ROI_LOCATION: case MAV_CMD_DO_SET_ROI:
        return true;
    default:
        return false;
    }
}
MissionItem ArduPilotMission::wireForm(const MissionItem& item) const
{
    const bool place = isPlace(item.command);
    MissionItem wire = item;
    wire.frame = alignedFrame(item.frame, place);
    for (double* value : {&wire.param1, &wire.param2, &wire.param3, &wire.param4, &wire.param5, &wire.param6, &wire.param7})
        *value = zeroIfMissing(*value);
    if (place && usesDegrees(wire.frame)) wire.param7 = nudgedAltitude(wire.param7);
    return wire;
}
MissionItem ArduPilotMission::receivedForm(const MissionItem& item) const
{
    const bool place = isPlace(item.command);
    MissionItem held = item;
    // 자리를 저장하지 않는 명령은 기체가 틀도 저장하지 않아서 되읽은 틀 0에 뜻이 없어요.
    held.frame = place ? alignedFrame(item.frame, true) : std::uint8_t(MAV_FRAME_MISSION);
    switch (item.command) {
    case MAV_CMD_NAV_WAYPOINT: case MAV_CMD_NAV_LOITER_UNLIM: case MAV_CMD_NAV_LAND: case MAV_CMD_NAV_TAKEOFF:
    case MAV_CMD_NAV_VTOL_TAKEOFF: case MAV_CMD_NAV_VTOL_LAND:
        // 되읽은 0(LAND는 1)은 기수가 아니에요.
        held.param4 = kNoValue;
        break;
    default:
        break;
    }
    if (place) held.param7 = std::round(held.param7 * kCentimetresPerMetre) / kCentimetresPerMetre;
    return held;
}
std::optional<MissionItem> ArduPilotMission::normalised(VehicleClass vehicleClass, const MissionItem& item) const
{
    if (vehicleClass == VehicleClass::Unknown) return std::nullopt;
    const auto cell = [](double value) { return static_cast<float>(zeroIfMissing(value)); };
    const auto stored = storedParams(vehicleClass, item.command,
                                     {cell(item.param1), cell(item.param2), cell(item.param3), cell(item.param4)});
    if (!stored) return std::nullopt;
    MissionItem value = item;
    value.param1 = (*stored)[0];
    value.param2 = (*stored)[1];
    value.param3 = (*stored)[2];
    value.param4 = (*stored)[3];
    value.autocontinue = true;
    if (!isPlace(item.command)) {
        value.frame = MAV_FRAME_GLOBAL;
        value.param5 = value.param6 = value.param7 = 0;
        return value;
    }
    if (item.frame == MAV_FRAME_MISSION) {
        // 기체는 틀 2의 자리를 해수면 고도로 저장해요. x·y 정수가 그대로이게 도로 옮겨요.
        value.frame = MAV_FRAME_GLOBAL;
        value.param5 = item.param5 / kCoordinateScale;
        value.param6 = item.param6 / kCoordinateScale;
    }
    value.param7 = std::round(item.param7 * kCentimetresPerMetre);
    return value;
}
QList<CommandStep> ArduPilotMission::startSteps(VehicleClass vehicleClass, bool armed, qint64) const
{
    if (!flies(vehicleClass)) return {};
    const auto modes = missionModes(vehicleClass);
    QList<CommandStep> steps;
    if (vehicleClass == VehicleClass::Multicopter) {
        if (!armed) steps.append(modeStep(4, 0, {4}));
        steps.append(missionCurrentStep(1));
        if (!armed) steps.append(armStep(true, 0));
        steps.append(missionStartStep(0, modes, std::nullopt));
        return steps;
    }
    steps = {missionCurrentStep(1), modeStep(static_cast<float>(modes.first()), 0, modes)};
    if (!armed) steps.append(armStep(true, 0));
    return steps;
}
QList<CommandStep> ArduPilotMission::airSteps(VehicleClass vehicleClass, int row, bool rtlItem) const
{
    if (!flies(vehicleClass)) return {};
    const auto modes = missionModes(vehicleClass);
    const auto confirm = rtlItem ? modes + modesAfterRtlItem(vehicleClass) : modes;
    // 300이 그 자리의 항목을 시작한 뒤 224가 바로 그 줄로 보내요. 차례를 바꾸면 MIS_RESTART 1에서 이륙 고도 쪽으로 올라요.
    if (vehicleClass == VehicleClass::Multicopter) return {missionStartStep(0, confirm, std::nullopt), missionCurrentStep(row)};
    // 224를 먼저 보내야 현재 항목이 RTL이나 이륙이어도 AUTO가 그 줄에서 시작해요(쿼드플레인은 이륙 줄이면 곧바로 수직 모터가 돌아요).
    QList<CommandStep> steps{missionCurrentStep(row), modeStep(static_cast<float>(modes.first()), 0, confirm)};
    // 고정익의 뒤 둘은 MIS_RESTART 1로 1번부터 시작한 것을 바로잡아요. 하나면 구간을 이륙 자리나 2번 줄에서 잡아 고도와 도착이 틀려요.
    if (vehicleClass == VehicleClass::FixedWing) steps << missionCurrentStep(row) << missionCurrentStep(row);
    return steps;
}
QList<CommandStep> ArduPilotMission::continueSteps(VehicleClass vehicleClass, int row, bool rtlItem) const
{
    return airSteps(vehicleClass, row, rtlItem);
}
bool ArduPilotMission::confirmsCurrent() const { return false; }
bool ArduPilotMission::reportsState(const QString&) const { return true; }
MissionOutcome ArduPilotMission::outcome(int missionState, int, bool, bool, const QString&) const
{
    return missionState == MISSION_STATE_COMPLETE ? MissionOutcome::Finished : MissionOutcome::Unknown;
}
bool ArduPilotMission::isRejectText(const QString&) const { return false; }
bool ArduPilotMission::deniedMeansRejected() const { return false; }
QString ArduPilotMission::restartParam() const { return QStringLiteral("MIS_RESTART"); }
bool ArduPilotMission::restartBlocksAir(VehicleClass vehicleClass) const
{
    // 쿼드플레인은 AUTO가 이륙 항목에서 시작하면 0.3초 안에 수직 모터가 돌아요.
    return vehicleClass == VehicleClass::Vtol;
}
QString ArduPilotMission::landingParam() const { return {}; }
bool ArduPilotMission::landingRequired(VehicleClass, std::optional<double>, bool) const { return false; }
}
