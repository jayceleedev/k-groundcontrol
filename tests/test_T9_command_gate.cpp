// [0.8.0 10.9] specs/features/0.8.0-addon-code.md
// [0.8.0 T9] specs/features/0.8.0-addon-code.md
#include "CommandGate.h"
#include <kgc/comm/mavlink/Mavlink.h>
#include <QtTest>
#include <bit>
#include <cmath>
#include <limits>
using namespace kgc::addon;
using kgc::vehicle::command::CommandFailure;
using kgc::vehicle::command::CommandResult;
using kgc::vehicle::outbound::OutboundKind;
using kgc::vehicle::safety::Decision;
// 라이브러리를 올리면 새 번호를 검토할 때까지 이 시험이 깨지게 고정 방언을 못 박아요.
static_assert(MAV_CMD_ENUM_END == 43006);
namespace {
const QList<std::uint32_t> kAppIds{0, 1, 22, 24, 30, 33, 42, 46, 87, 148, 242, 245, 253, 360};
const QList<int> kAllowed{16, 18, 19, 30, 31, 32, 33, 36, 80, 81, 82, 83, 93, 94, 95, 112, 113, 114, 115, 159, 177, 178, 181, 182, 183,
    184, 187, 190, 194, 195, 196, 197, 198, 200, 201, 202, 203, 204, 205, 206, 210, 211, 213, 214, 215, 216, 217, 220, 221, 222, 240,
    252, 260, 401, 405, 406, 410, 510, 511, 512, 519, 520, 521, 522, 525, 527, 528, 529, 530, 531, 532, 533, 534, 600, 1000, 1001,
    2000, 2001, 2002, 2003, 2004, 2005, 2010, 2500, 2501, 2502, 2503, 2504, 2505, 2520, 2600, 2800, 3000, 3001, 4000, 4001, 4501, 5000,
    5001, 5002, 5003, 5004, 5100, 5200, 10001, 10151, 30001, 30002, 31000, 31001, 31002, 31003, 31004, 31005, 31006, 31007, 31008,
    31009, 31010, 31011, 31012, 31013, 31014, 32000, 42000, 42427, 42428, 42501, 42502, 42503, 42505, 42600, 42702, 42703, 43000,
    43001, 43002, 43004};
const QList<int> kMotion{16, 18, 19, 30, 31, 32, 33, 36, 80, 81, 82, 83, 93, 94, 95, 115, 178, 194, 195, 196, 197, 201, 205, 213, 3000,
    43000, 43001, 43002};
const QList<std::pair<QString, QList<int>>> kDenied{
    {"arming is the app's", {400, 42001, 42002, 42003, 5300, 218}}, {"ends the flight", {185, 208}},
    {"motor control", {209, 223, 310, 420}},
    {"setup page", {241, 242, 243, 42424, 42425, 42426, 42429, 42004, 42005, 42006, 311, 246, 500, 212}},
    {"storage", {245, 526, 2510, 2511}}, {"firmware", {42650, 42700}}, {"use setMode", {176, 17, 92, 34, 35, 186, 262}},
    {"use writeParam", {180}}, {"fly action", {22, 84, 21, 85, 20, 23, 24, 192, 193}},
    {"mission owns the current item", {300, 224, 189, 188, 601, 191}}, {"home is the app's", {179}},
    {"navigation setup", {43003, 42007, 611, 43005}}, {"geofence", {207}}, {"battery state", {42651}}, {"onboard scripts", {42701}}};
// C8의 줄이에요: 명령, param1, param2, 대상, AddonCommand Deny, busy(), 기다림(자기, 기체의 큐), 스트림 수, 이미 있음, appModeHeld, reason.
struct Refusal {
    int command; float param1; float param2; int target; bool deny; bool busy; int own; int app; int streams; bool known; bool held;
    const char* reason;
};
const QList<Refusal> kRefusals{
    {512, 147, 0, 1, false, false, 0, 0, 0, false, false, ""}, {512, 147, 0, 1, false, false, 0, 1, 0, false, false, "busy"},
    {512, 147, 0, 154, false, false, 8, 1, 0, false, false, "busy"}, {512, 147, 0, 154, false, false, 7, 1, 0, false, false, ""},
    {2000, 0, 0, 100, false, false, 0, 0, 0, false, false, ""}, {2000, 0, 0, 101, false, false, 0, 0, 0, false, false, "component unknown"},
    {2000, 0, 0, 0, false, false, 0, 0, 0, false, false, ""}, {115, 90, 0, 1, false, true, 0, 0, 0, false, false, "busy"},
    {115, 90, 0, 1, false, false, 0, 0, 0, false, false, ""}, {183, 9, 0, 1, false, true, 0, 0, 0, false, false, ""},
    {183, 9, 0, 1, true, false, 0, 0, 0, false, false, "armed"}, {400, 1, 0, 1, false, false, 0, 0, 0, false, false, "arming is the app's"},
    {511, 30, 0, 1, false, false, 0, 0, 0, false, false, "stream managed by the app"}, {511, 74, 0, 1, false, false, 0, 0, 0, false, false, ""},
    {511, 74, 0, 1, false, false, 0, 1, 0, false, false, "busy"}, {511, -1, 0, 1, false, false, 0, 0, 0, false, false, "bad parameter"},
    {12345, 0, 0, 1, false, false, 0, 0, 0, false, false, "unknown command"}, {34, 0, 0, 1, false, false, 0, 0, 0, false, false, "use setMode"},
    {3000, 4, 0, 1, false, true, 0, 0, 0, false, false, "busy"}, {207, 1, 0, 1, false, true, 0, 0, 0, false, false, "geofence"},
    {511, 74, 1000, 1, false, false, 0, 0, 0, false, false, "bad parameter"}, {511, 74, 200000, 1, false, false, 0, 0, 16, false, false, "rate limit"},
    {511, 74, 200000, 1, false, false, 0, 0, 16, true, false, ""}, {511, 74, 200000, 1, false, false, 0, 0, 15, false, false, ""},
    {511, 74, 200000, 154, false, false, 0, 0, 16, false, false, ""}, {196, 0, 0, 1, false, true, 0, 0, 0, false, false, "busy"},
    {212, 1, 0, 1, false, false, 0, 0, 0, false, false, "setup page"}, {43005, 10, 0, 1, false, false, 0, 0, 0, false, false, "navigation setup"},
    {2510, 0, 0, 1, false, false, 0, 0, 0, false, false, "storage"}, {115, 90, 0, 1, false, false, 0, 0, 0, false, true, "app action"},
    {178, 1, 5, 1, false, false, 0, 0, 0, false, true, "app action"}, {183, 9, 0, 1, false, false, 0, 0, 0, false, true, ""},
    {115, 90, 0, 1, false, true, 0, 0, 0, false, true, "busy"}, {512, 147, 0, 1, false, false, 0, 0, 0, false, true, ""},
    // C8.35: 모르는 컴포넌트와 시동 Deny가 함께면 5.4-6 ②의 차례("판정이 Allow가 아님 → … 컴포넌트 → … 결정이 Allow가 아님")로 컴포넌트예요.
    {2000, 0, 0, 101, true, false, 0, 0, 0, false, false, "component unknown"}};
constexpr float kNaN = std::numeric_limits<float>::quiet_NaN();
constexpr float kInf = std::numeric_limits<float>::infinity();
QString deniedReason(int command)
{
    const auto found = std::ranges::find_if(kDenied, [command](const auto& group) { return group.second.contains(command); });
    return found == kDenied.end() ? QString() : found->first;
}
CommandRequest longRequest(int command, float param1 = 0, int target = 1)
{
    return {.command = command, .params = {param1}, .targetCompid = target};
}
const QStringList kVerdictNames{"Allow", "Denied", "Unknown", "IntervalOwned", "BadParam"};   // CommandVerdict 차례
// float 칸을 비트로 적어 NaN도 견줘요.
QString paramBits(const CommandRequest& request)
{
    QStringList bits;
    for (float value : request.params) bits << QString::number(std::bit_cast<std::uint32_t>(value), 16).rightJustified(8, u'0');
    return bits.join(u' ');
}
QVariantMap statusOf(const char* status, int result, const char* reason = "")
{
    return {{"status", QString::fromLatin1(status)}, {"result", result}, {"reason", QString::fromLatin1(reason)}};
}
}
class CommandGateTest : public QObject {
    Q_OBJECT
private slots:
    void test_T9_dialect_rows_data();
    void test_T9_dialect_rows();
    void test_T9_outside_dialect();
    void test_T9_interval_ids_data();
    void test_T9_interval_ids();
    void test_T9_interval_fields_data();
    void test_T9_interval_fields();
    void test_T9_routes_data();
    void test_T9_routes();
    void test_T9_status_data();
    void test_T9_status();
    void test_T9_ack_matches_data();
    void test_T9_ack_matches();
    void test_T9_parse_data();
    void test_T9_parse();
    void test_T9_send_refusal_data();
    void test_T9_send_refusal();
    void test_T9_frame_bytes();
};
void CommandGateTest::test_T9_dialect_rows_data()
{
    QTest::addColumn<int>("command");
    QTest::addColumn<QString>("verdict");
    QTest::addColumn<QString>("reason");
    QTest::addColumn<bool>("appQueue");
    QTest::addColumn<bool>("motion");
    QCOMPARE(kAllowed.size(), 138);
    int denied = 0;
    for (const auto& group : kDenied) denied += int(group.second.size());
    QCOMPARE(denied, 63);
    for (int command : kAllowed) {
        // 511은 param1 0(HEARTBEAT)이 앱이 읽는 스트림이에요.
        const bool interval = command == 511;
        QTest::addRow("allowed_%d", command) << command << (interval ? "IntervalOwned" : "Allow")
                                             << (interval ? "stream managed by the app" : "") << (command == 511 || command == 512)
                                             << kMotion.contains(command);
    }
    for (const auto& [reason, commands] : kDenied) {
        for (int command : commands) QTest::addRow("denied_%d", command) << command << "Denied" << reason << false << false;
    }
}
/** T9 C1: 고정 방언의 MAV_CMD 201개마다(허용 138, 거부 63) 판정·reason·길·송신 종류가 §5.4.3·5.4-4·5.4-5의 표와 같은지 봐요. */
void CommandGateTest::test_T9_dialect_rows()
{
    QFETCH(int, command);
    QFETCH(QString, verdict);
    QFETCH(QString, reason);
    QFETCH(bool, appQueue);
    QFETCH(bool, motion);
    const CommandRequest request = longRequest(command);
    const CommandVerdict actual = commandVerdict(request, kAppIds);
    QCOMPARE(kVerdictNames.value(int(actual)), verdict);
    QCOMPARE(commandReason(command, actual), reason);
    QCOMPARE(commandRoute(command, 1) == CommandRoute::AppQueue, appQueue);
    QCOMPARE(commandKind(command), motion ? OutboundKind::Motion : OutboundKind::Command);
}
/** T9 C2: 방언 밖의 번호는 unknown command예요. 0~43005에서 시험의 201개 밖은 모두 Unknown이라 목록이 방언의 MAV_CMD 전부예요. */
void CommandGateTest::test_T9_outside_dialect()
{
    for (int command : {0, 1, 2, 15, 25, 29, 96, 100, 175, 225, 244, 999, 1002, 30000, 43006, 43007, 50000, 65535}) {
        QCOMPARE(commandVerdict(longRequest(command), kAppIds), CommandVerdict::Unknown);
        QCOMPARE(commandReason(command, CommandVerdict::Unknown), QStringLiteral("unknown command"));
        QCOMPARE(commandKind(command), OutboundKind::Command);
    }
    int known = 0;
    for (int command = 0; command < MAV_CMD_ENUM_END; ++command) {
        const bool listed = kAllowed.contains(command) || !deniedReason(command).isEmpty();
        known += listed ? 1 : 0;
        if (!listed) QVERIFY2(commandVerdict(longRequest(command), kAppIds) == CommandVerdict::Unknown, qPrintable(QString::number(command)));
    }
    QCOMPARE(known, 201);
}
void CommandGateTest::test_T9_interval_ids_data()
{
    QTest::addColumn<float>("param1");
    QTest::addColumn<QString>("verdict");
    const QList<float> owned{0.0F, -0.0F, 1, 24, 30, 33, 42, 46, 87, 148, 242, 245, 253, 360};
    const QList<float> allowed{74, 147, 2, 32, 65, 4294967040.0F};
    const QList<float> bad{0.9F, 245.7F, 253.99F, 1000.5F, -1, -0.5F, kNaN, kInf, -kInf, 4294967296.0F, 1e10F, 29.5F, 32.5F};
    for (float id : owned) QTest::addRow("owned_%g", double(id)) << id << "IntervalOwned";
    for (float id : allowed) QTest::addRow("allow_%g", double(id)) << id << "Allow";
    for (float id : bad) QTest::addRow("bad_%g", double(id)) << id << "BadParam";
}
/** T9 C3: 511의 param1 — 앱이 읽는 id 열넷(−0 포함)은 stream managed by the app, 소수·음수·NaN·무한·2^32 이상은 bad parameter예요. */
void CommandGateTest::test_T9_interval_ids()
{
    QFETCH(float, param1);
    QFETCH(QString, verdict);
    const CommandVerdict actual = commandVerdict(longRequest(511, param1), kAppIds);
    QCOMPARE(kVerdictNames.value(int(actual)), verdict);
    const QString reason = verdict == "IntervalOwned" ? "stream managed by the app" : verdict == "BadParam" ? "bad parameter" : "";
    QCOMPARE(commandReason(511, actual), reason);
}
void CommandGateTest::test_T9_interval_fields_data()
{
    QTest::addColumn<int>("field");   // 0~6 param, 7 x, 8 y, 9 z
    QTest::addColumn<float>("value");
    QTest::addColumn<bool>("intForm");
    QTest::addColumn<float>("param1");
    QTest::addColumn<QString>("verdict");
    const auto row = [](const char* name, int field, float value, bool intForm, float param1, const char* verdict) {
        QTest::newRow(name) << field << value << intForm << param1 << QString::fromLatin1(verdict);
    };
    row("p2_500000", 1, 500000, false, 74, "Allow");
    row("p2_100000", 1, 100000, false, 74, "Allow");
    row("p2_99999", 1, 99999, false, 74, "BadParam");
    row("p2_1000", 1, 1000, false, 74, "BadParam");
    row("p2_minus1", 1, -1, false, 74, "Allow");
    row("p2_minus2", 1, -2, false, 74, "BadParam");
    row("p2_half", 1, 0.5F, false, 74, "BadParam");
    row("p2_nan", 1, kNaN, false, 74, "BadParam");
    row("p2_inf", 1, kInf, false, 74, "BadParam");
    row("p3_50", 2, 50, false, 74, "BadParam");
    row("p4_1", 3, 1, false, 74, "BadParam");
    row("p7_1", 6, 1, false, 74, "BadParam");
    row("p5_nan", 4, kNaN, false, 74, "BadParam");
    row("int_z1", 9, 1, true, 74, "BadParam");
    row("int_x1", 7, 1, true, 74, "BadParam");
    row("int_y1", 8, 1, true, 74, "BadParam");   // INT는 param3·param4·x·y·z 모두 0만이에요(5.4-1 ③)
    row("int_p4_1", 3, 1, true, 74, "BadParam");
    row("int_p2_200000", 1, 200000, true, 74, "Allow");
    row("id33_p2_1000", 1, 1000, false, 33, "BadParam");
    row("id33_p2_minus1", 1, -1, false, 33, "IntervalOwned");
    row("id22_p2_1000000", 1, 1000000, false, 22, "IntervalOwned");
}
/** T9 C3B: 511의 다른 칸 — param2는 −1·0·100 000 이상만, param3~7(INT는 param3·param4·x·y·z)은 0만이고 칸이 id보다 먼저예요(INT y 줄 포함). */
void CommandGateTest::test_T9_interval_fields()
{
    QFETCH(int, field);
    QFETCH(float, value);
    QFETCH(bool, intForm);
    QFETCH(float, param1);
    QFETCH(QString, verdict);
    CommandRequest request = longRequest(511, param1);
    request.intForm = intForm;
    if (field < 7) request.params[field] = value;
    else if (field == 7) request.x = std::int32_t(value);
    else if (field == 8) request.y = std::int32_t(value);
    else request.z = value;
    QCOMPARE(kVerdictNames.value(int(commandVerdict(request, kAppIds))), verdict);
}
void CommandGateTest::test_T9_routes_data()
{
    QTest::addColumn<int>("command");
    QTest::addColumn<int>("target");
    QTest::addColumn<bool>("appQueue");
    for (auto [command, target] : QList<std::pair<int, int>>{{511, 0}, {511, 1}, {512, 0}, {512, 1}})
        QTest::addRow("%d_%d", command, target) << command << target << true;
    for (auto [command, target] : QList<std::pair<int, int>>{{511, 154}, {512, 100}, {520, 1}, {2000, 100}, {183, 1}, {510, 1}})
        QTest::addRow("%d_%d", command, target) << command << target << false;
}
/** T9 C4: 511·512를 자동조종기(대상 0·1)로 보낼 때만 기체의 큐, 그 밖은 플러그인·기체마다의 큐예요. */
void CommandGateTest::test_T9_routes()
{
    QFETCH(int, command);
    QFETCH(int, target);
    QFETCH(bool, appQueue);
    QCOMPARE(commandRoute(command, target) == CommandRoute::AppQueue, appQueue);
}
void CommandGateTest::test_T9_status_data()
{
    QTest::addColumn<int>("ack");      // −1 = 실패
    QTest::addColumn<int>("failure");
    QTest::addColumn<QVariantMap>("expected");
    QTest::newRow("ack0") << 0 << 0 << statusOf("accepted", 0);
    for (int ack : {1, 2, 10}) QTest::addRow("ack%d", ack) << ack << 0 << statusOf("denied", ack);
    for (int ack : {3, 4, 7, 8, 9, 11}) QTest::addRow("ack%d", ack) << ack << 0 << statusOf("failed", ack);
    QTest::newRow("ack6") << 6 << 0 << statusOf("cancelled", 6);
    QTest::newRow("Timeout") << -1 << int(CommandFailure::Timeout) << statusOf("timedOut", -1);
    QTest::newRow("Gone") << -1 << int(CommandFailure::Gone) << statusOf("failed", -1, "vehicle gone");
    QTest::newRow("NoLink") << -1 << int(CommandFailure::NoLink) << statusOf("failed", -1, "no link");
    QTest::newRow("Preempted") << -1 << int(CommandFailure::Preempted) << statusOf("cancelled", -1, "app action");
}
/** T9 C5: commandStatus가 ACK 0~11과 실패 넷을 {status, result, reason}으로 옮기는지 봐요. */
void CommandGateTest::test_T9_status()
{
    QFETCH(int, ack);
    QFETCH(int, failure);
    QFETCH(QVariantMap, expected);
    CommandResult result;
    if (ack >= 0) result.result = static_cast<MAV_RESULT>(ack);
    else result.failure = static_cast<CommandFailure>(failure);
    QCOMPARE(commandStatus(result), expected);
}
void CommandGateTest::test_T9_ack_matches_data()
{
    QTest::addColumn<int>("command");
    QTest::addColumn<int>("target");
    QTest::addColumn<int>("ack");
    QTest::addColumn<int>("source");
    QTest::addColumn<bool>("matches");
    const QList<std::tuple<int, int, int, int, bool>> rows{{2000, 100, 2000, 100, true}, {2000, 100, 2000, 1, false},
        {2000, 100, 2001, 100, false}, {183, 1, 183, 1, true}, {183, 1, 183, 154, false}, {1000, 0, 1000, 154, true},
        {1000, 0, 1000, 1, true}, {1000, 0, 1001, 1, false}, {512, 154, 512, 1, false}, {512, 154, 512, 154, true}};
    for (const auto& [command, target, ack, source, matches] : rows)
        QTest::addRow("%d_%d_%d_%d", command, target, ack, source) << command << target << ack << source << matches;
}
/** T9 C6: ACK는 같은 번호이고 대상이 0이거나 보낸 컴포넌트가 대상일 때만 그 큐의 머리와 맞아요. */
void CommandGateTest::test_T9_ack_matches()
{
    QFETCH(int, command);
    QFETCH(int, target);
    QFETCH(int, ack);
    QFETCH(int, source);
    QFETCH(bool, matches);
    QCOMPARE(ackMatches({command, target}, ack, source), matches);
}
void CommandGateTest::test_T9_parse_data()
{
    QTest::addColumn<QVariantMap>("command");
    QTest::addColumn<QString>("error");
    QTest::addColumn<QString>("summary");   // "LONG|INT 번호 대상 frame x y z비트 | param 비트"
    const QVariant nan = std::numeric_limits<double>::quiet_NaN();
    const auto ok = [](const char* name, const QVariantMap& command, const char* summary) {
        QTest::newRow(name) << command << QString() << QString::fromLatin1(summary);
    };
    const auto bad = [](const char* name, const QVariantMap& command, const char* error) {
        QTest::newRow(name) << command << QString::fromLatin1(error) << QString();
    };
    ok("C7.1", {{"command", 512}, {"param1", 147}}, "LONG 512 1 0 0 0 0 | 43130000 00000000 00000000 00000000 00000000 00000000 00000000");
    ok("C7.2", {{"command", 512}, {"param1", 147}, {"targetCompid", 154}},
       "LONG 512 154 0 0 0 0 | 43130000 00000000 00000000 00000000 00000000 00000000 00000000");
    ok("C7.3", {{"command", 2000}, {"param1", 0}, {"param2", 2.5}, {"param3", 3}, {"targetCompid", 100}},
       "LONG 2000 100 0 0 0 0 | 00000000 40200000 40400000 00000000 00000000 00000000 00000000");
    ok("C7.4", {{"command", 1000}, {"form", "int"}, {"param1", -10}, {"param2", 30}, {"param3", nan}, {"param4", nan}, {"frame", 0},
                {"x", 0}, {"y", 0}, {"z", 0}},
       "INT 1000 1 0 0 0 0 | c1200000 41f00000 7fc00000 7fc00000 00000000 00000000 00000000");
    ok("C7.5", {{"command", 195}, {"form", "int"}, {"frame", 6}, {"x", 351591658}, {"y", 1291611946}, {"z", 30.5}},
       "INT 195 1 6 351591658 1291611946 41f40000 | 00000000 00000000 00000000 00000000 00000000 00000000 00000000");
    ok("C7.6", {{"command", 115}, {"param1", 90}, {"param2", 20}, {"param3", 1}, {"param4", 0}},
       "LONG 115 1 0 0 0 0 | 42b40000 41a00000 3f800000 00000000 00000000 00000000 00000000");
    bad("C7.7", {}, "field command: not a number");
    bad("C7.8", {{"command", "512"}}, "field command: not a number");
    bad("C7.9", {{"command", 400.5}}, "field command: not an integer");
    bad("C7.10", {{"command", -1}}, "field command: out of range");
    bad("C7.11", {{"command", 65536}}, "field command: out of range");
    bad("C7.12", {{"command", nan}}, "field command: not a number");
    bad("C7.13", {{"command", true}}, "field command: not a number");
    bad("C7.14", {{"command", 512}, {"param1", "x"}}, "field param1: not a number");
    bad("C7.15", {{"command", 512}, {"param8", 1}}, "field param8: unknown field");
    bad("C7.16", {{"command", 512}, {"x", 5}}, "field x: unknown field");
    bad("C7.17", {{"command", 512}, {"form", "int"}, {"param5", 1}}, "field param5: unknown field");
    bad("C7.18", {{"command", 512}, {"form", "mixed"}}, "field form: out of range");
    bad("C7.19", {{"command", 512}, {"targetCompid", 256}}, "field targetCompid: out of range");
    bad("C7.20", {{"command", 512}, {"targetCompid", 1.5}}, "field targetCompid: not an integer");
    bad("C7.21", {{"command", 195}, {"form", "int"}, {"frame", 300}}, "field frame: out of range");
    bad("C7.22", {{"command", 195}, {"form", "int"}, {"x", 2147483648.0}}, "field x: out of range");
    bad("C7.23", {{"command", 195}, {"form", "int"}, {"y", 12.25}}, "field y: not an integer");
    bad("C7.24", {{"command", 195}, {"form", "int"}, {"z", QVariant()}}, "field z: not a number");
    bad("C7.25", {{"command", 512}, {"targetCompid", QVariant()}}, "field targetCompid: not a number");
    // 차례는 form → 모르는 키 → command → param1부터 → targetCompid → frame → x → y → z예요(5.4.1): 틀린 칸 둘이면 앞의 것이에요.
    bad("C7.26", {{"command", 512}, {"param2", "x"}, {"targetCompid", 256}}, "field param2: not a number");
    // 65535는 범위의 끝이라 읽히고, 방언에 없는 번호라 판정이 unknown command로 거절해요(C2).
    ok("C7.27", {{"command", 65535}}, "LONG 65535 1 0 0 0 0 | 00000000 00000000 00000000 00000000 00000000 00000000 00000000");
    // form은 글 "long"·"int"만이에요: 수, 빈 글, 글이 아닌 값(ArrayBuffer가 오는 QByteArray "int")은 out of range예요.
    bad("C7.28", {{"command", 512}, {"form", 1}}, "field form: out of range");
    bad("C7.29", {{"command", 512}, {"form", ""}}, "field form: out of range");
    bad("C7.30", {{"command", 512}, {"form", QByteArray("int")}}, "field form: out of range");
}
/** T9 C7: parseCommand가 명령 객체 30개(26~30은 차례·범위의 끝·form의 형)를 §5.4.1의 차례와 말로 읽는지(float 칸은 비트로) 봐요. */
void CommandGateTest::test_T9_parse()
{
    QFETCH(QVariantMap, command);
    QFETCH(QString, error);
    QFETCH(QString, summary);
    const auto request = parseCommand(command);
    if (!error.isEmpty()) {
        QVERIFY(!request);
        QCOMPARE(request.error(), error);
        return;
    }
    QVERIFY2(request, qPrintable(request ? QString() : request.error()));
    const QString actual = QStringLiteral("%1 %2 %3 %4 %5 %6 %7 | %8")
        .arg(request->intForm ? "INT" : "LONG").arg(request->command).arg(request->targetCompid).arg(request->frame).arg(request->x)
        .arg(request->y).arg(request->z == 0 ? QStringLiteral("0") : QString::number(std::bit_cast<std::uint32_t>(request->z), 16))
        .arg(paramBits(*request));
    QCOMPARE(actual, summary);
}
void CommandGateTest::test_T9_send_refusal_data()
{
    QTest::addColumn<int>("row");
    for (int row = 0; row < kRefusals.size(); ++row) QTest::addRow("C8.%d", row + 1) << row;
}
/** T9 C8: sendRefusal이 35줄마다 §5.4-6 ②의 차례(판정·컴포넌트·시동·움직임·기다림·스트림 수)로 거절하는지 봐요(components = [100, 154]). */
void CommandGateTest::test_T9_send_refusal()
{
    QFETCH(int, row);
    const Refusal& refusal = kRefusals.at(row);
    SendCheck check;
    check.request = longRequest(refusal.command, refusal.param1, refusal.target);
    check.request.params[1] = refusal.param2;
    // C8.7은 컴포넌트가 없는 기체예요.
    check.components = row == 6 ? QList<int>() : QList<int>{100, 154};
    check.decision = refusal.deny ? Decision::Deny : Decision::Allow;
    check.runnerBusy = refusal.busy;
    check.waitingOwn = refusal.own;
    check.waitingApp = refusal.app;
    check.streams = refusal.streams;
    check.streamKnown = refusal.known;
    check.appModeHeld = refusal.held;
    QCOMPARE(sendRefusal(check, kAppIds), QString::fromLatin1(refusal.reason));
}
/** T9 CB: 바이트 몫에 세는 명령 프레임은 COMMAND_LONG 45 B, COMMAND_INT 47 B예요. */
void CommandGateTest::test_T9_frame_bytes()
{
    CommandRequest request = longRequest(512, 147);
    QCOMPARE(commandFrameBytes(request), 45);
    request.intForm = true;
    QCOMPARE(commandFrameBytes(request), 47);
}
QTEST_APPLESS_MAIN(CommandGateTest)
#include "test_T9_command_gate.moc"
