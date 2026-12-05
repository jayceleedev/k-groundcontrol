// [0.8.0 5.4] specs/features/0.8.0-addon-code.md
#include "CommandGate.h"
#include "Constants.h"
#include <kgc/comm/mavlink/Mavlink.h>
#include <QMetaType>
#include <algorithm>
#include <cmath>
#include <limits>
namespace kgc::addon {
namespace {
using kgc::vehicle::command::CommandFailure;
using kgc::vehicle::outbound::OutboundKind;
// 고정 방언(c_library_v2 a2d0ecf, ardupilotmega)의 MAV_CMD 201개, 번호 차례예요. 라이브러리를 올리면 시험이 이 목록을 다시 보게 해요.
constexpr auto kDialectCommands = std::to_array<std::uint16_t>({
    MAV_CMD_NAV_WAYPOINT, MAV_CMD_NAV_LOITER_UNLIM, MAV_CMD_NAV_LOITER_TURNS, MAV_CMD_NAV_LOITER_TIME, MAV_CMD_NAV_RETURN_TO_LAUNCH,
    MAV_CMD_NAV_LAND, MAV_CMD_NAV_TAKEOFF, MAV_CMD_NAV_LAND_LOCAL, MAV_CMD_NAV_TAKEOFF_LOCAL, MAV_CMD_NAV_CONTINUE_AND_CHANGE_ALT,
    MAV_CMD_NAV_LOITER_TO_ALT, MAV_CMD_DO_FOLLOW, MAV_CMD_DO_FOLLOW_REPOSITION, MAV_CMD_DO_ORBIT, MAV_CMD_DO_FIGURE_EIGHT,
    MAV_CMD_NAV_ARC_WAYPOINT, MAV_CMD_NAV_ROI, MAV_CMD_NAV_PATHPLANNING, MAV_CMD_NAV_SPLINE_WAYPOINT, MAV_CMD_NAV_ALTITUDE_WAIT,
    MAV_CMD_NAV_VTOL_TAKEOFF, MAV_CMD_NAV_VTOL_LAND, MAV_CMD_NAV_GUIDED_ENABLE, MAV_CMD_NAV_DELAY, MAV_CMD_NAV_PAYLOAD_PLACE,
    MAV_CMD_NAV_LAST, MAV_CMD_CONDITION_DELAY, MAV_CMD_CONDITION_CHANGE_ALT, MAV_CMD_CONDITION_DISTANCE, MAV_CMD_CONDITION_YAW,
    MAV_CMD_CONDITION_LAST, MAV_CMD_DO_SET_MODE, MAV_CMD_DO_JUMP, MAV_CMD_DO_CHANGE_SPEED, MAV_CMD_DO_SET_HOME, MAV_CMD_DO_SET_PARAMETER,
    MAV_CMD_DO_SET_RELAY, MAV_CMD_DO_REPEAT_RELAY, MAV_CMD_DO_SET_SERVO, MAV_CMD_DO_REPEAT_SERVO, MAV_CMD_DO_FLIGHTTERMINATION,
    MAV_CMD_DO_CHANGE_ALTITUDE, MAV_CMD_DO_SET_ACTUATOR, MAV_CMD_DO_RETURN_PATH_START, MAV_CMD_DO_LAND_START, MAV_CMD_DO_RALLY_LAND,
    MAV_CMD_DO_GO_AROUND, MAV_CMD_DO_REPOSITION, MAV_CMD_DO_PAUSE_CONTINUE, MAV_CMD_DO_SET_REVERSE, MAV_CMD_DO_SET_ROI_LOCATION,
    MAV_CMD_DO_SET_ROI_WPNEXT_OFFSET, MAV_CMD_DO_SET_ROI_NONE, MAV_CMD_DO_SET_ROI_SYSID, MAV_CMD_DO_CONTROL_VIDEO, MAV_CMD_DO_SET_ROI,
    MAV_CMD_DO_DIGICAM_CONFIGURE, MAV_CMD_DO_DIGICAM_CONTROL, MAV_CMD_DO_MOUNT_CONFIGURE, MAV_CMD_DO_MOUNT_CONTROL,
    MAV_CMD_DO_SET_CAM_TRIGG_DIST, MAV_CMD_DO_FENCE_ENABLE, MAV_CMD_DO_PARACHUTE, MAV_CMD_DO_MOTOR_TEST, MAV_CMD_DO_INVERTED_FLIGHT,
    MAV_CMD_DO_GRIPPER, MAV_CMD_DO_AUTOTUNE_ENABLE, MAV_CMD_NAV_SET_YAW_SPEED, MAV_CMD_DO_SET_CAM_TRIGG_INTERVAL,
    MAV_CMD_DO_SET_RESUME_REPEAT_DIST, MAV_CMD_DO_SPRAYER, MAV_CMD_DO_SEND_SCRIPT_MESSAGE, MAV_CMD_DO_AUX_FUNCTION,
    MAV_CMD_DO_MOUNT_CONTROL_QUAT, MAV_CMD_DO_GUIDED_MASTER, MAV_CMD_DO_GUIDED_LIMITS, MAV_CMD_DO_ENGINE_CONTROL,
    MAV_CMD_DO_SET_MISSION_CURRENT, MAV_CMD_DO_LAST, MAV_CMD_PREFLIGHT_CALIBRATION, MAV_CMD_PREFLIGHT_SET_SENSOR_OFFSETS,
    MAV_CMD_PREFLIGHT_UAVCAN, MAV_CMD_PREFLIGHT_STORAGE, MAV_CMD_PREFLIGHT_REBOOT_SHUTDOWN, MAV_CMD_OVERRIDE_GOTO, MAV_CMD_OBLIQUE_SURVEY,
    MAV_CMD_DO_SET_STANDARD_MODE, MAV_CMD_MISSION_START, MAV_CMD_ACTUATOR_TEST, MAV_CMD_CONFIGURE_ACTUATOR, MAV_CMD_COMPONENT_ARM_DISARM,
    MAV_CMD_RUN_PREARM_CHECKS, MAV_CMD_ILLUMINATOR_ON_OFF, MAV_CMD_DO_ILLUMINATOR_CONFIGURE, MAV_CMD_GET_HOME_POSITION,
    MAV_CMD_INJECT_FAILURE, MAV_CMD_START_RX_PAIR, MAV_CMD_GET_MESSAGE_INTERVAL, MAV_CMD_SET_MESSAGE_INTERVAL, MAV_CMD_REQUEST_MESSAGE,
    MAV_CMD_REQUEST_PROTOCOL_VERSION, MAV_CMD_REQUEST_AUTOPILOT_CAPABILITIES, MAV_CMD_REQUEST_CAMERA_INFORMATION,
    MAV_CMD_REQUEST_CAMERA_SETTINGS, MAV_CMD_REQUEST_STORAGE_INFORMATION, MAV_CMD_STORAGE_FORMAT, MAV_CMD_REQUEST_CAMERA_CAPTURE_STATUS,
    MAV_CMD_REQUEST_FLIGHT_INFORMATION, MAV_CMD_RESET_CAMERA_SETTINGS, MAV_CMD_SET_CAMERA_MODE, MAV_CMD_SET_CAMERA_ZOOM,
    MAV_CMD_SET_CAMERA_FOCUS, MAV_CMD_SET_STORAGE_USAGE, MAV_CMD_SET_CAMERA_SOURCE, MAV_CMD_JUMP_TAG, MAV_CMD_DO_JUMP_TAG,
    MAV_CMD_DO_SET_GLOBAL_ORIGIN, MAV_CMD_DO_GIMBAL_MANAGER_PITCHYAW, MAV_CMD_DO_GIMBAL_MANAGER_CONFIGURE, MAV_CMD_IMAGE_START_CAPTURE,
    MAV_CMD_IMAGE_STOP_CAPTURE, MAV_CMD_REQUEST_CAMERA_IMAGE_CAPTURE, MAV_CMD_DO_TRIGGER_CONTROL, MAV_CMD_CAMERA_TRACK_POINT,
    MAV_CMD_CAMERA_TRACK_RECTANGLE, MAV_CMD_CAMERA_STOP_TRACKING, MAV_CMD_VIDEO_START_CAPTURE, MAV_CMD_VIDEO_STOP_CAPTURE,
    MAV_CMD_VIDEO_START_STREAMING, MAV_CMD_VIDEO_STOP_STREAMING, MAV_CMD_REQUEST_VIDEO_STREAM_INFORMATION,
    MAV_CMD_REQUEST_VIDEO_STREAM_STATUS, MAV_CMD_LOGGING_START, MAV_CMD_LOGGING_STOP, MAV_CMD_AIRFRAME_CONFIGURATION,
    MAV_CMD_CONTROL_HIGH_LATENCY, MAV_CMD_PANORAMA_CREATE, MAV_CMD_DO_VTOL_TRANSITION, MAV_CMD_ARM_AUTHORIZATION_REQUEST,
    MAV_CMD_SET_GUIDED_SUBMODE_STANDARD, MAV_CMD_SET_GUIDED_SUBMODE_CIRCLE, MAV_CMD_CONDITION_GATE, MAV_CMD_NAV_FENCE_RETURN_POINT,
    MAV_CMD_NAV_FENCE_POLYGON_VERTEX_INCLUSION, MAV_CMD_NAV_FENCE_POLYGON_VERTEX_EXCLUSION, MAV_CMD_NAV_FENCE_CIRCLE_INCLUSION,
    MAV_CMD_NAV_FENCE_CIRCLE_EXCLUSION, MAV_CMD_NAV_RALLY_POINT, MAV_CMD_UAVCAN_GET_NODE_INFO, MAV_CMD_DO_SET_SAFETY_SWITCH_STATE,
    MAV_CMD_DO_ADSB_OUT_IDENT, MAV_CMD_LOWEHEISER_SET_STATE, MAV_CMD_PAYLOAD_PREPARE_DEPLOY, MAV_CMD_PAYLOAD_CONTROL_DEPLOY,
    MAV_CMD_WAYPOINT_USER_1, MAV_CMD_WAYPOINT_USER_2, MAV_CMD_WAYPOINT_USER_3, MAV_CMD_WAYPOINT_USER_4, MAV_CMD_WAYPOINT_USER_5,
    MAV_CMD_SPATIAL_USER_1, MAV_CMD_SPATIAL_USER_2, MAV_CMD_SPATIAL_USER_3, MAV_CMD_SPATIAL_USER_4, MAV_CMD_SPATIAL_USER_5, MAV_CMD_USER_1,
    MAV_CMD_USER_2, MAV_CMD_USER_3, MAV_CMD_USER_4, MAV_CMD_USER_5, MAV_CMD_CAN_FORWARD, MAV_CMD_POWER_OFF_INITIATED,
    MAV_CMD_SOLO_BTN_FLY_CLICK, MAV_CMD_SOLO_BTN_FLY_HOLD, MAV_CMD_SOLO_BTN_PAUSE_CLICK, MAV_CMD_FIXED_MAG_CAL, MAV_CMD_FIXED_MAG_CAL_FIELD,
    MAV_CMD_FIXED_MAG_CAL_YAW, MAV_CMD_SET_EKF_SOURCE_SET, MAV_CMD_DO_START_MAG_CAL, MAV_CMD_DO_ACCEPT_MAG_CAL, MAV_CMD_DO_CANCEL_MAG_CAL,
    MAV_CMD_SET_FACTORY_TEST_MODE, MAV_CMD_DO_SEND_BANNER, MAV_CMD_ACCELCAL_VEHICLE_POS, MAV_CMD_GIMBAL_RESET,
    MAV_CMD_GIMBAL_AXIS_CALIBRATION_STATUS, MAV_CMD_GIMBAL_REQUEST_AXIS_CALIBRATION, MAV_CMD_GIMBAL_FULL_RESET, MAV_CMD_DO_WINCH,
    MAV_CMD_FLASH_BOOTLOADER, MAV_CMD_BATTERY_RESET, MAV_CMD_DEBUG_TRAP, MAV_CMD_SCRIPTING, MAV_CMD_NAV_SCRIPT_TIME,
    MAV_CMD_NAV_ATTITUDE_TIME, MAV_CMD_GUIDED_CHANGE_SPEED, MAV_CMD_GUIDED_CHANGE_ALTITUDE, MAV_CMD_GUIDED_CHANGE_HEADING,
    MAV_CMD_EXTERNAL_POSITION_ESTIMATE, MAV_CMD_EXTERNAL_WIND_ESTIMATE, MAV_CMD_SET_HAGL
});
// 거부 표(5.4.3)의 reason 글이에요. 플러그인의 done과 문제 글에 그대로 가요.
constexpr auto kArmingApp = "arming is the app's";
constexpr auto kEndsFlight = "ends the flight";
constexpr auto kMotorControl = "motor control";
constexpr auto kSetupPage = "setup page";
constexpr auto kStorage = "storage";
constexpr auto kFirmware = "firmware";
constexpr auto kUseSetMode = "use setMode";
constexpr auto kUseWriteParam = "use writeParam";
constexpr auto kFlyAction = "fly action";
constexpr auto kMissionItem = "mission owns the current item";
constexpr auto kHome = "home is the app's";
constexpr auto kNavigationSetup = "navigation setup";
constexpr auto kGeofence = "geofence";
constexpr auto kBatteryState = "battery state";
constexpr auto kOnboardScripts = "onboard scripts";
struct DeniedCommand { std::uint16_t command; const char* reason; };
// 앱이 가진 일, 길게 눌러 확인하는 일, 기체의 동작을 앱 밖에서 바꾸는 일이에요(63개).
constexpr std::array<DeniedCommand, 63> kDeniedCommands{{
    {MAV_CMD_COMPONENT_ARM_DISARM, kArmingApp}, {MAV_CMD_SOLO_BTN_FLY_CLICK, kArmingApp}, {MAV_CMD_SOLO_BTN_FLY_HOLD, kArmingApp},
    {MAV_CMD_SOLO_BTN_PAUSE_CLICK, kArmingApp}, {MAV_CMD_DO_SET_SAFETY_SWITCH_STATE, kArmingApp}, {MAV_CMD_DO_AUX_FUNCTION, kArmingApp},
    {MAV_CMD_DO_FLIGHTTERMINATION, kEndsFlight}, {MAV_CMD_DO_PARACHUTE, kEndsFlight},
    {MAV_CMD_DO_MOTOR_TEST, kMotorControl}, {MAV_CMD_DO_ENGINE_CONTROL, kMotorControl}, {MAV_CMD_ACTUATOR_TEST, kMotorControl},
    {MAV_CMD_INJECT_FAILURE, kMotorControl},
    {MAV_CMD_PREFLIGHT_CALIBRATION, kSetupPage}, {MAV_CMD_PREFLIGHT_SET_SENSOR_OFFSETS, kSetupPage}, {MAV_CMD_PREFLIGHT_UAVCAN, kSetupPage},
    {MAV_CMD_DO_START_MAG_CAL, kSetupPage}, {MAV_CMD_DO_ACCEPT_MAG_CAL, kSetupPage}, {MAV_CMD_DO_CANCEL_MAG_CAL, kSetupPage},
    {MAV_CMD_ACCELCAL_VEHICLE_POS, kSetupPage}, {MAV_CMD_FIXED_MAG_CAL, kSetupPage}, {MAV_CMD_FIXED_MAG_CAL_FIELD, kSetupPage},
    {MAV_CMD_FIXED_MAG_CAL_YAW, kSetupPage}, {MAV_CMD_CONFIGURE_ACTUATOR, kSetupPage}, {MAV_CMD_PREFLIGHT_REBOOT_SHUTDOWN, kSetupPage},
    {MAV_CMD_START_RX_PAIR, kSetupPage}, {MAV_CMD_DO_AUTOTUNE_ENABLE, kSetupPage},
    {MAV_CMD_PREFLIGHT_STORAGE, kStorage}, {MAV_CMD_STORAGE_FORMAT, kStorage}, {MAV_CMD_LOGGING_START, kStorage},
    {MAV_CMD_LOGGING_STOP, kStorage},
    {MAV_CMD_FLASH_BOOTLOADER, kFirmware}, {MAV_CMD_DEBUG_TRAP, kFirmware},
    {MAV_CMD_DO_SET_MODE, kUseSetMode}, {MAV_CMD_NAV_LOITER_UNLIM, kUseSetMode}, {MAV_CMD_NAV_GUIDED_ENABLE, kUseSetMode},
    {MAV_CMD_DO_ORBIT, kUseSetMode}, {MAV_CMD_DO_FIGURE_EIGHT, kUseSetMode}, {MAV_CMD_DO_CHANGE_ALTITUDE, kUseSetMode},
    {MAV_CMD_DO_SET_STANDARD_MODE, kUseSetMode},
    {MAV_CMD_DO_SET_PARAMETER, kUseWriteParam},
    {MAV_CMD_NAV_TAKEOFF, kFlyAction}, {MAV_CMD_NAV_VTOL_TAKEOFF, kFlyAction}, {MAV_CMD_NAV_LAND, kFlyAction},
    {MAV_CMD_NAV_VTOL_LAND, kFlyAction}, {MAV_CMD_NAV_RETURN_TO_LAUNCH, kFlyAction}, {MAV_CMD_NAV_LAND_LOCAL, kFlyAction},
    {MAV_CMD_NAV_TAKEOFF_LOCAL, kFlyAction}, {MAV_CMD_DO_REPOSITION, kFlyAction}, {MAV_CMD_DO_PAUSE_CONTINUE, kFlyAction},
    {MAV_CMD_MISSION_START, kMissionItem}, {MAV_CMD_DO_SET_MISSION_CURRENT, kMissionItem}, {MAV_CMD_DO_LAND_START, kMissionItem},
    {MAV_CMD_DO_RETURN_PATH_START, kMissionItem}, {MAV_CMD_DO_JUMP_TAG, kMissionItem}, {MAV_CMD_DO_GO_AROUND, kMissionItem},
    {MAV_CMD_DO_SET_HOME, kHome},
    {MAV_CMD_EXTERNAL_POSITION_ESTIMATE, kNavigationSetup}, {MAV_CMD_SET_EKF_SOURCE_SET, kNavigationSetup},
    {MAV_CMD_DO_SET_GLOBAL_ORIGIN, kNavigationSetup}, {MAV_CMD_SET_HAGL, kNavigationSetup},
    {MAV_CMD_DO_FENCE_ENABLE, kGeofence},
    {MAV_CMD_BATTERY_RESET, kBatteryState},
    {MAV_CMD_SCRIPTING, kOnboardScripts}
}};
// 기체를 움직이는 명령(5.4-4)이에요: 앱의 비행·미션 실행 중에는 busy, 사용자의 RTL·착륙 모드 동안은 app action이에요.
constexpr std::array<std::uint16_t, 28> kMotionCommands{
    MAV_CMD_NAV_WAYPOINT, MAV_CMD_NAV_LOITER_TURNS, MAV_CMD_NAV_LOITER_TIME, MAV_CMD_NAV_CONTINUE_AND_CHANGE_ALT,
    MAV_CMD_NAV_LOITER_TO_ALT, MAV_CMD_DO_FOLLOW, MAV_CMD_DO_FOLLOW_REPOSITION, MAV_CMD_NAV_ARC_WAYPOINT, MAV_CMD_NAV_ROI,
    MAV_CMD_NAV_PATHPLANNING, MAV_CMD_NAV_SPLINE_WAYPOINT, MAV_CMD_NAV_ALTITUDE_WAIT, MAV_CMD_NAV_DELAY, MAV_CMD_NAV_PAYLOAD_PLACE,
    MAV_CMD_NAV_LAST, MAV_CMD_CONDITION_YAW, MAV_CMD_DO_CHANGE_SPEED, MAV_CMD_DO_SET_REVERSE, MAV_CMD_DO_SET_ROI_LOCATION,
    MAV_CMD_DO_SET_ROI_WPNEXT_OFFSET, MAV_CMD_DO_SET_ROI_NONE, MAV_CMD_DO_SET_ROI, MAV_CMD_DO_MOUNT_CONTROL, MAV_CMD_NAV_SET_YAW_SPEED,
    MAV_CMD_DO_VTOL_TRANSITION, MAV_CMD_GUIDED_CHANGE_SPEED, MAV_CMD_GUIDED_CHANGE_ALTITUDE, MAV_CMD_GUIDED_CHANGE_HEADING};

bool gateListed(const auto& list, int command)
{
    return std::ranges::find(list, command) != list.end();
}

const char* gateDenyReason(int command)
{
    const auto found = std::ranges::find(kDeniedCommands, command, &DeniedCommand::command);
    return found == kDeniedCommands.end() ? nullptr : found->reason;
}

QString gateField(const QString& key, const char* word)
{
    return QStringLiteral("field %1: %2").arg(key, QLatin1String(word));
}

// JS의 수만 수로 봐요(bool·글은 아니에요). float 칸(param·z)에는 NaN·무한도 그대로 가요.
std::expected<double, const char*> gateNumber(const QVariant& value)
{
    switch (value.metaType().id()) {
    case QMetaType::Int: case QMetaType::UInt: case QMetaType::LongLong: case QMetaType::ULongLong:
    case QMetaType::Double: case QMetaType::Float: return value.toDouble();
    default: return std::unexpected("not a number");
    }
}

// 정수 칸이에요: 수가 아니거나 NaN이면 not a number, 무한이면 out of range, 소수면 not an integer, 범위 밖이면 out of range예요.
std::expected<qint64, const char*> gateInteger(const QVariant& value, double low, double high)
{
    const auto number = gateNumber(value);
    if (!number || std::isnan(*number)) return std::unexpected("not a number");
    if (std::isinf(*number)) return std::unexpected("out of range");
    if (std::trunc(*number) != *number) return std::unexpected("not an integer");
    if (*number < low || *number > high) return std::unexpected("out of range");
    return static_cast<qint64>(*number);
}

// float 칸에 담을 값이에요. float 범위를 넘는 유한한 수는 무한으로 가요(NaN·무한은 그대로).
float gateFloat(double value)
{
    if (std::isnan(value)) return std::numeric_limits<float>::quiet_NaN();
    constexpr float infinity = std::numeric_limits<float>::infinity();
    if (std::abs(value) > std::numeric_limits<float>::max()) return value < 0 ? -infinity : infinity;
    return static_cast<float>(value);
}

// 그 형식의 키 목록이에요(모르는 키는 이름 차례로 첫 것을 거절해요).
const QStringList& gateKeys(bool intForm)
{
    static const QStringList longKeys{QStringLiteral("command"), QStringLiteral("form"), QStringLiteral("targetCompid"),
        QStringLiteral("param1"), QStringLiteral("param2"), QStringLiteral("param3"), QStringLiteral("param4"), QStringLiteral("param5"),
        QStringLiteral("param6"), QStringLiteral("param7")};
    static const QStringList intKeys{QStringLiteral("command"), QStringLiteral("form"), QStringLiteral("targetCompid"),
        QStringLiteral("param1"), QStringLiteral("param2"), QStringLiteral("param3"), QStringLiteral("param4"), QStringLiteral("frame"),
        QStringLiteral("x"), QStringLiteral("y"), QStringLiteral("z")};
    return intForm ? intKeys : longKeys;
}

// 511의 칸 검사(5.4-1 ③)예요. PX4는 param1을 반올림하고 ArduPilot은 잘라 쓰므로 정수만, param3 이후는 0만 받아요.
bool gateIntervalBad(const CommandRequest& request)
{
    const float id = request.params[0];
    const double idLimit = static_cast<double>(std::numeric_limits<std::uint32_t>::max()) + 1.0;
    if (!std::isfinite(id) || std::trunc(id) != id || id < 0 || id >= idLimit) return true;
    const float interval = request.params[1];
    if (!std::isfinite(interval)) return true;
    if (interval != -1 && interval != 0 && interval < kStreamIntervalFloorUs) return true;
    // NaN도 0이 아니에요(!= 0이 참이에요).
    const int last = request.intForm ? 4 : 7;
    for (int at = 2; at < last; ++at) {
        if (request.params[at] != 0) return true;
    }
    return request.intForm && (request.x != 0 || request.y != 0 || request.z != 0);
}
}

std::expected<CommandRequest, QString> parseCommand(const QVariantMap& command)
{
    CommandRequest request;
    const QString formKey = QStringLiteral("form");
    if (command.contains(formKey)) {
        const QVariant form = command.value(formKey);
        const QString text = form.metaType().id() == QMetaType::QString ? form.toString() : QString();
        if (text == QStringLiteral("int")) request.intForm = true;
        else if (text != QStringLiteral("long")) return std::unexpected(gateField(formKey, "out of range"));
    }
    const QStringList& keys = gateKeys(request.intForm);
    for (auto it = command.cbegin(); it != command.cend(); ++it) {
        if (!keys.contains(it.key())) return std::unexpected(gateField(it.key(), "unknown field"));
    }
    // 없는 칸은 기본값이에요. 있는 칸은 undefined여도 검사해요(not a number).
    const auto integer = [&command](const QString& key, double low, double high, qint64 fallback) -> std::expected<qint64, QString> {
        if (!command.contains(key)) return fallback;
        return gateInteger(command.value(key), low, high).transform_error([&key](const char* word) { return gateField(key, word); });
    };
    const auto real = [&command](const QString& key) -> std::expected<float, QString> {
        if (!command.contains(key)) return 0.0F;
        return gateNumber(command.value(key)).transform(gateFloat).transform_error([&key](const char* word) { return gateField(key, word); });
    };
    // command는 꼭 있어야 해요: 없는 칸은 빈 QVariant라 not a number예요.
    const QString commandKey = QStringLiteral("command");
    const auto number = gateInteger(command.value(commandKey), 0, std::numeric_limits<std::uint16_t>::max())
                            .transform_error([&commandKey](const char* word) { return gateField(commandKey, word); });
    if (!number) return std::unexpected(number.error());
    request.command = int(*number);
    for (int at = 0; at < (request.intForm ? 4 : 7); ++at) {
        const auto value = real(QStringLiteral("param%1").arg(at + 1));
        if (!value) return std::unexpected(value.error());
        request.params[at] = *value;
    }
    constexpr double byteHigh = std::numeric_limits<std::uint8_t>::max();
    const auto target = integer(QStringLiteral("targetCompid"), 0, byteHigh, MAV_COMP_ID_AUTOPILOT1);
    if (!target) return std::unexpected(target.error());
    request.targetCompid = int(*target);
    if (!request.intForm) return request;
    constexpr double wordLow = std::numeric_limits<std::int32_t>::min();
    constexpr double wordHigh = std::numeric_limits<std::int32_t>::max();
    const auto frame = integer(QStringLiteral("frame"), 0, byteHigh, 0);
    if (!frame) return std::unexpected(frame.error());
    const auto x = integer(QStringLiteral("x"), wordLow, wordHigh, 0);
    if (!x) return std::unexpected(x.error());
    const auto y = integer(QStringLiteral("y"), wordLow, wordHigh, 0);
    if (!y) return std::unexpected(y.error());
    const auto z = real(QStringLiteral("z"));
    if (!z) return std::unexpected(z.error());
    request.frame = std::uint8_t(*frame);
    request.x = std::int32_t(*x);
    request.y = std::int32_t(*y);
    request.z = *z;
    return request;
}

CommandVerdict commandVerdict(const CommandRequest& request, const QList<std::uint32_t>& appReadIds)
{
    if (!gateListed(kDialectCommands, request.command)) return CommandVerdict::Unknown;
    if (gateDenyReason(request.command)) return CommandVerdict::Denied;
    if (request.command != MAV_CMD_SET_MESSAGE_INTERVAL) return CommandVerdict::Allow;
    // 칸이 id보다 먼저예요: 틀린 칸은 앱이 읽는 스트림이어도 bad parameter예요.
    if (gateIntervalBad(request)) return CommandVerdict::BadParam;
    // −1 간격은 그 스트림을 멈추므로 앱이 읽는 스트림은 플러그인이 바꾸지 못해요.
    if (appReadIds.contains(static_cast<std::uint32_t>(request.params[0]))) return CommandVerdict::IntervalOwned;
    return CommandVerdict::Allow;
}

QString commandReason(int command, CommandVerdict verdict)
{
    switch (verdict) {
    case CommandVerdict::Allow: return {};
    case CommandVerdict::Unknown: return QStringLiteral("unknown command");
    case CommandVerdict::IntervalOwned: return QStringLiteral("stream managed by the app");
    case CommandVerdict::BadParam: return QStringLiteral("bad parameter");
    case CommandVerdict::Denied: break;
    }
    const char* reason = gateDenyReason(command);
    return reason ? QString::fromLatin1(reason) : QString();
}

CommandRoute commandRoute(int command, int targetCompid)
{
    // 앱도 이 두 번호를 자동조종기에 보내고 앱의 큐는 ACK를 번호로만 맞추므로 같은 큐에 넣어요(5.4-9).
    const bool appNumber = command == MAV_CMD_SET_MESSAGE_INTERVAL || command == MAV_CMD_REQUEST_MESSAGE;
    const bool autopilot = targetCompid == 0 || targetCompid == MAV_COMP_ID_AUTOPILOT1;
    return appNumber && autopilot ? CommandRoute::AppQueue : CommandRoute::PluginQueue;
}

OutboundKind commandKind(int command)
{
    return gateListed(kMotionCommands, command) ? OutboundKind::Motion : OutboundKind::Command;
}

int commandFrameBytes(const CommandRequest& request)
{
    // 잘라 내지 않은 프레임 길이로 세요(머리 10 + CRC 2 + 페이로드).
    return MAVLINK_NUM_NON_PAYLOAD_BYTES + (request.intForm ? MAVLINK_MSG_ID_COMMAND_INT_LEN : MAVLINK_MSG_ID_COMMAND_LONG_LEN);
}

QVariantMap commandStatus(const kgc::vehicle::command::CommandResult& result)
{
    const auto status = [](const char* word, int value, const QString& reason = {}) {
        return QVariantMap{{QStringLiteral("status"), QString::fromLatin1(word)}, {QStringLiteral("result"), value},
                           {QStringLiteral("reason"), reason}};
    };
    if (result.result) {
        const int value = int(*result.result);
        switch (*result.result) {
        case MAV_RESULT_ACCEPTED: return status("accepted", value);
        case MAV_RESULT_TEMPORARILY_REJECTED: case MAV_RESULT_DENIED: case MAV_RESULT_NOT_IN_CONTROL: return status("denied", value);
        case MAV_RESULT_CANCELLED: return status("cancelled", value);
        default: return status("failed", value);
        }
    }
    switch (result.failure.value_or(CommandFailure::Gone)) {
    case CommandFailure::Timeout: return status("timedOut", -1);
    case CommandFailure::Gone: return status("failed", -1, QStringLiteral("vehicle gone"));
    case CommandFailure::NoLink: return status("failed", -1, QStringLiteral("no link"));
    case CommandFailure::Preempted: return status("cancelled", -1, QStringLiteral("app action"));
    }
    return status("failed", -1);
}

bool ackMatches(HeadCommand head, int ackCommand, int ackSourceCompid)
{
    // 대상 0(모두)이면 어느 컴포넌트의 답이든 받아요.
    return head.command == ackCommand && (head.targetCompid == 0 || head.targetCompid == ackSourceCompid);
}

QString sendRefusal(const SendCheck& check, const QList<std::uint32_t>& appReadIds)
{
    // 차례(5.4-6 ②): 판정 → 컴포넌트 → 시동 → 움직임(앱 실행 중, 사용자의 RTL·착륙 모드) → 기다림 수 → 스트림 수.
    const CommandRequest& request = check.request;
    const CommandVerdict verdict = commandVerdict(request, appReadIds);
    if (verdict != CommandVerdict::Allow) return commandReason(request.command, verdict);
    const int target = request.targetCompid;
    if (target != 0 && target != MAV_COMP_ID_AUTOPILOT1 && !check.components.contains(target)) return QStringLiteral("component unknown");
    if (check.decision != kgc::vehicle::safety::Decision::Allow) return QStringLiteral("armed");
    const bool motion = commandKind(request.command) == OutboundKind::Motion;
    if (motion && check.runnerBusy) return QStringLiteral("busy");
    if (motion && check.appModeHeld) return QStringLiteral("app action");
    const bool appQueue = commandRoute(request.command, target) == CommandRoute::AppQueue;
    if (appQueue && check.waitingApp >= kAppQueueWaiting) return QStringLiteral("busy");
    if (!appQueue && check.waitingOwn >= kCommandsWaiting) return QStringLiteral("busy");
    const bool interval = request.command == MAV_CMD_SET_MESSAGE_INTERVAL;
    if (appQueue && interval && !check.streamKnown && check.streams >= kStreamsMax) return QStringLiteral("rate limit");
    return {};
}
}
