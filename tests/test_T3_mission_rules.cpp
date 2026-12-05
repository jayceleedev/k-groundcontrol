// [0.7.0 6.1-52] specs/features/0.7.0-mission.md
// [0.7.0 7.3.2 7.3.3 T3] specs/features/0.7.0-mission-code.md
#include "test_T3_mission_rules.h"
using kgc::vehicle::firmware::CommandStep;
using kgc::vehicle::firmware::EndWithoutItem;
using kgc::vehicle::firmware::TakeoffPlace;
using kgc::vehicle::firmware::UploadCancel;
using kgc::vehicle::firmware::isNavCommand;
using kgc::vehicle::firmware::usesDegrees;
using kgc::vehicle::firmware::vehicleClassOf;
using kgc::vehicle::firmware::vehicleTypeOf;
Q_DECLARE_METATYPE(kgc::vehicle::firmware::UploadCancel)
namespace {
using Modes = QList<std::uint32_t>;
// 표의 칸과 같은 글로 옮겨요. 목록은 빈칸으로 잇고 빈 목록은 빈 글이에요.
template <typename T>
QString list(const QList<T>& values)
{
    QStringList words;
    for (const auto value : values) words << QString::number(value);
    return words.join(' ');
}
QString yes(bool value) { return value ? QStringLiteral("yes") : QStringLiteral("no"); }
QString name(EndWithoutItem value)
{
    switch (value) {
    case EndWithoutItem::Unknown: return "Unknown";
    case EndWithoutItem::Hover: return "Hover";
    case EndWithoutItem::Circle: return "Circle";
    case EndWithoutItem::Rtl: return "Rtl";
    }
    return "?";
}
QString name(TakeoffPlace value)
{
    switch (value) {
    case TakeoffPlace::Ignored: return "Ignored";
    case TakeoffPlace::AtHome: return "AtHome";
    case TakeoffPlace::Ahead: return "Ahead";
    }
    return "?";
}
// 종류에 따라 다른 값 하나를 글로 내요.
using Cell = QString (*)(const FirmwarePlugin& plugin, VehicleClass vehicleClass);
const Cell kMissionModes = [](const FirmwarePlugin& p, VehicleClass c) { return list(p.missionRules().missionModes(c)); };
const Cell kModesAfterRtl = [](const FirmwarePlugin& p, VehicleClass c) { return list(p.missionRules().modesAfterRtlItem(c)); };
const Cell kLaunchesOnGround = [](const FirmwarePlugin& p, VehicleClass c) { return yes(p.missionRules().launchesOnGround(c)); };
const Cell kNeedsTakeoff = [](const FirmwarePlugin& p, VehicleClass c) { return yes(p.missionRules().needsTakeoff(c)); };
const Cell kTakeoffCommand = [](const FirmwarePlugin& p, VehicleClass c) { return QString::number(p.missionRules().takeoffCommand(c)); };
const Cell kTakeoffNeedsPitch = [](const FirmwarePlugin& p, VehicleClass c) { return yes(p.missionRules().takeoffNeedsPitch(c)); };
const Cell kEndCommands = [](const FirmwarePlugin& p, VehicleClass c) { return list(p.missionRules().endCommands(c)); };
const Cell kEndWithoutItem = [](const FirmwarePlugin& p, VehicleClass c) { return name(p.missionRules().endWithoutItem(c)); };
const Cell kTakeoffPlace22 = [](const FirmwarePlugin& p, VehicleClass c) { return name(p.missionRules().takeoffPlace(c, 22)); };
const Cell kTakeoffPlace84 = [](const FirmwarePlugin& p, VehicleClass c) { return name(p.missionRules().takeoffPlace(c, 84)); };
const Cell kKeepsHold = [](const FirmwarePlugin& p, VehicleClass c) { return yes(p.missionRules().keepsHold(c)); };
const Cell kRestartBlocksAir = [](const FirmwarePlugin& p, VehicleClass c) { return yes(p.missionRules().restartBlocksAir(c)); };
const Cell kLaunchOnArm = [](const FirmwarePlugin& p, VehicleClass c) { return list(p.launchOnArmModes(c)); };
// 칸 차례는 MC·FW·VT·O·U예요.
struct ClassRow { const char* name; std::uint8_t autopilot; Cell cell; std::array<const char*, 5> want; };
const ClassRow kClassRows[] = {
    {"AP missionModes", kAp, kMissionModes, {"3 27", "10", "10", "10", ""}},
    {"AP modesAfterRtlItem", kAp, kModesAfterRtl, {"", "11 20 21", "11 20 21", "", ""}},
    {"AP launchesOnGround", kAp, kLaunchesOnGround, {"no", "yes", "yes", "no", "no"}},
    {"AP needsTakeoff", kAp, kNeedsTakeoff, {"yes", "yes", "yes", "no", "no"}},
    {"AP takeoffCommand", kAp, kTakeoffCommand, {"22", "22", "84", "0", "0"}},
    {"AP takeoffNeedsPitch", kAp, kTakeoffNeedsPitch, {"no", "yes", "no", "no", "no"}},
    {"AP endCommands", kAp, kEndCommands, {"20 21", "20 21", "85 20", "20", ""}},
    {"AP endWithoutItem", kAp, kEndWithoutItem, {"Hover", "Rtl", "Rtl", "Unknown", "Unknown"}},
    {"AP takeoffPlace 22", kAp, kTakeoffPlace22, {"Ignored", "Ignored", "Ignored", "Ignored", "Ignored"}},
    {"AP takeoffPlace 84", kAp, kTakeoffPlace84, {"Ignored", "Ignored", "Ignored", "Ignored", "Ignored"}},
    {"AP keepsHold", kAp, kKeepsHold, {"yes", "no", "no", "no", "no"}},
    {"AP restartBlocksAir", kAp, kRestartBlocksAir, {"no", "no", "yes", "no", "no"}},
    {"AP launchOnArmModes", kAp, kLaunchOnArm, {"", "13 10", "13 10", "10", ""}},
    {"PX4 missionModes", kPx4, kMissionModes, {"67371008", "67371008", "67371008", "67371008", ""}},
    {"PX4 modesAfterRtlItem", kPx4, kModesAfterRtl, {"84148224", "84148224", "84148224", "84148224", ""}},
    {"PX4 launchesOnGround", kPx4, kLaunchesOnGround, {"yes", "yes", "yes", "no", "no"}},
    {"PX4 needsTakeoff", kPx4, kNeedsTakeoff, {"no", "no", "no", "no", "no"}},
    {"PX4 takeoffCommand", kPx4, kTakeoffCommand, {"22", "22", "84", "0", "0"}},
    {"PX4 takeoffNeedsPitch", kPx4, kTakeoffNeedsPitch, {"no", "no", "no", "no", "no"}},
    {"PX4 endCommands", kPx4, kEndCommands, {"20 21", "21", "85", "20", ""}},
    {"PX4 endWithoutItem", kPx4, kEndWithoutItem, {"Hover", "Circle", "Circle", "Unknown", "Unknown"}},
    {"PX4 takeoffPlace 22", kPx4, kTakeoffPlace22, {"AtHome", "Ahead", "AtHome", "AtHome", "AtHome"}},
    {"PX4 takeoffPlace 84", kPx4, kTakeoffPlace84, {"Ahead", "Ahead", "Ahead", "Ahead", "Ahead"}},
    {"PX4 keepsHold", kPx4, kKeepsHold, {"yes", "no", "no", "no", "no"}},
    {"PX4 restartBlocksAir", kPx4, kRestartBlocksAir, {"no", "no", "no", "no", "no"}},
    {"PX4 launchOnArmModes", kPx4, kLaunchOnArm, {"33816576 67371008", "67371008", "33816576 67371008", "67371008", ""}},
    {"generic missionModes", kGeneric, kMissionModes, {"", "", "", "", ""}},
    {"generic modesAfterRtlItem", kGeneric, kModesAfterRtl, {"", "", "", "", ""}},
    {"generic launchesOnGround", kGeneric, kLaunchesOnGround, {"no", "no", "no", "no", "no"}},
    {"generic needsTakeoff", kGeneric, kNeedsTakeoff, {"no", "no", "no", "no", "no"}},
    {"generic takeoffCommand", kGeneric, kTakeoffCommand, {"22", "22", "84", "0", "0"}},
    {"generic takeoffNeedsPitch", kGeneric, kTakeoffNeedsPitch, {"no", "no", "no", "no", "no"}},
    {"generic endCommands", kGeneric, kEndCommands, {"20 21", "21", "85", "20", ""}},
    {"generic endWithoutItem", kGeneric, kEndWithoutItem, {"Unknown", "Unknown", "Unknown", "Unknown", "Unknown"}},
    {"generic takeoffPlace 22", kGeneric, kTakeoffPlace22, {"AtHome", "AtHome", "AtHome", "AtHome", "AtHome"}},
    {"generic takeoffPlace 84", kGeneric, kTakeoffPlace84, {"AtHome", "AtHome", "AtHome", "AtHome", "AtHome"}},
    {"generic keepsHold", kGeneric, kKeepsHold, {"yes", "no", "no", "no", "no"}},
    {"generic restartBlocksAir", kGeneric, kRestartBlocksAir, {"no", "no", "no", "no", "no"}},
    {"generic launchOnArmModes", kGeneric, kLaunchOnArm, {"", "", "", "", ""}},
};
// 기대하는 Long 단계 하나예요. 적지 않은 칸(param4~7, frame, x, y, z)은 0이에요.
CommandStep longStep(std::uint16_t command, float param1, float param2 = 0, float param3 = 0, Modes modes = {}, std::optional<bool> armed = {})
{
    CommandStep step;
    step.command = command;
    step.param1 = param1;
    step.param2 = param2;
    step.param3 = param3;
    step.confirmModes = std::move(modes);
    step.confirmArmed = armed;
    return step;
}
CommandStep current(float seq) { return longStep(224, seq); }
CommandStep start(float seq, Modes modes, std::optional<bool> armed = {}) { return longStep(300, seq, 0, 0, std::move(modes), armed); }
CommandStep mode(float param2, Modes modes, float param3 = 0) { return longStep(176, 1, param2, param3, std::move(modes)); }
const CommandStep kArm = longStep(400, 1, 0, 0, {}, true);
constexpr std::uint32_t kMission = 67371008, kReturn = 84148224, kHold = 50593792;
using Call = QList<CommandStep> (*)(const MissionRules& rules);
struct StepRow { const char* name; std::uint8_t autopilot; Call call; QList<CommandStep> want; };
const StepRow kStepRows[] = {
    {"s1", kAp, [](const MissionRules& r) { return r.startSteps(kMc, false, -1); }, {mode(4, {4}), current(1), kArm, start(0, {3, 27})}},
    {"s2", kAp, [](const MissionRules& r) { return r.startSteps(kMc, true, -1); }, {current(1), start(0, {3, 27})}},
    {"s3", kAp, [](const MissionRules& r) { return r.airSteps(kMc, 3, false); }, {start(0, {3, 27}), current(3)}},
    {"s4", kAp, [](const MissionRules& r) { return r.airSteps(kMc, 3, true); }, {start(0, {3, 27}), current(3)}},
    {"s5", kAp, [](const MissionRules& r) { return r.startSteps(kFw, false, -1); }, {current(1), mode(10, {10}), kArm}},
    {"s6", kAp, [](const MissionRules& r) { return r.startSteps(kFw, true, -1); }, {current(1), mode(10, {10})}},
    {"s7", kAp, [](const MissionRules& r) { return r.airSteps(kFw, 3, false); }, {current(3), mode(10, {10}), current(3), current(3)}},
    {"s8", kAp, [](const MissionRules& r) { return r.airSteps(kFw, 3, true); },
     {current(3), mode(10, {10, 11, 20, 21}), current(3), current(3)}},
    {"s9", kAp, [](const MissionRules& r) { return r.startSteps(kVt, false, -1); }, {current(1), mode(10, {10}), kArm}},
    {"s10", kAp, [](const MissionRules& r) { return r.startSteps(kVt, true, -1); }, {current(1), mode(10, {10})}},
    {"s11", kAp, [](const MissionRules& r) { return r.airSteps(kVt, 3, false); }, {current(3), mode(10, {10})}},
    {"s12", kAp, [](const MissionRules& r) { return r.airSteps(kVt, 3, true); }, {current(3), mode(10, {10, 11, 20, 21})}},
    {"s13", kPx4, [](const MissionRules& r) { return r.startSteps(kMc, false, -1); }, {start(0, {kMission}, true)}},
    {"s14", kPx4, [](const MissionRules& r) { return r.startSteps(kMc, false, kMission); }, {mode(4, {kHold}, 3), start(0, {kMission}, true)}},
    {"s15", kPx4, [](const MissionRules& r) { return r.startSteps(kMc, true, -1); }, {start(0, {kMission}, true)}},
    {"s16", kPx4, [](const MissionRules& r) { return r.airSteps(kMc, 3, false); }, {start(2, {kMission})}},
    {"s17", kPx4, [](const MissionRules& r) { return r.airSteps(kMc, 3, true); }, {start(2, {kMission, kReturn})}},
    {"s18", kPx4, [](const MissionRules& r) { return r.airSteps(kMc, 1, false); }, {start(0, {kMission})}},
    {"s19", kPx4, [](const MissionRules& r) { return r.continueSteps(kMc, 3, false); }, {mode(4, {kMission}, 4)}},
    {"s20", kPx4, [](const MissionRules& r) { return r.continueSteps(kMc, 3, true); }, {mode(4, {kMission, kReturn}, 4)}},
    // 표의 벡터가 보지 않는 줄: Hold 앞 단계는 지금 모드가 미션 모드일 때만이에요(§3.6).
    {"3.6 PX4 in Hold", kPx4, [](const MissionRules& r) { return r.startSteps(kMc, false, kHold); }, {start(0, {kMission}, true)}},
    {"3.6 PX4 in Return", kPx4, [](const MissionRules& r) { return r.startSteps(kMc, false, kReturn); }, {start(0, {kMission}, true)}},
};
bool sameStep(const CommandStep& g, const CommandStep& w)
{
    return g.form == w.form && g.command == w.command && g.param1 == w.param1 && g.param2 == w.param2 && g.param3 == w.param3
        && g.param4 == w.param4 && g.param5 == w.param5 && g.param6 == w.param6 && g.param7 == w.param7 && g.frame == w.frame
        && g.x == w.x && g.y == w.y && g.z == w.z && g.confirmModes == w.confirmModes && g.confirmArmed == w.confirmArmed;
}
QString mismatch(const QList<CommandStep>& got, const QList<CommandStep>& want)
{
    if (got.size() != want.size()) return QStringLiteral("단계 수 %1, 기대 %2").arg(got.size()).arg(want.size());
    for (qsizetype i = 0; i < got.size(); ++i)
        if (!sameStep(got[i], want[i])) return QStringLiteral("%1번째 단계(명령 %2)가 달라요").arg(i + 1).arg(got[i].command);
    return {};
}
}
class MissionRulesTest : public QObject {
    Q_OBJECT
private slots:
    void test_T3_firmware_values_data()
    {
        QTest::addColumn<int>("autopilot");
        QTest::addColumn<int>("planFirmwareType");
        QTest::addColumn<bool>("homeIsItem");
        QTest::addColumn<bool>("keepsOldOnFailure");
        QTest::addColumn<UploadCancel>("uploadCancel");
        QTest::addColumn<bool>("hasMissionId");
        QTest::addColumn<bool>("confirmsCurrent");
        QTest::addColumn<bool>("deniedMeansRejected");
        QTest::addColumn<QString>("restartParam");
        QTest::addColumn<QString>("landingParam");
        QTest::newRow("AP") << int(kAp) << 3 << true << false << UploadCancel::ClearAll << false << false << false << "MIS_RESTART" << "";
        QTest::newRow("PX4") << int(kPx4) << 12 << false << true << UploadCancel::Ack << true << true << true << "" << "MIS_TKO_LAND_REQ";
        QTest::newRow("generic") << int(kGeneric) << 0 << false << true << UploadCancel::Ack << false << false << false << "" << "";
    }
    /** T3 7.3.2: 펌웨어마다 하나인 값이에요. */
    void test_T3_firmware_values()
    {
        QFETCH(int, autopilot);
        const auto& rules = rulesOf(static_cast<std::uint8_t>(autopilot));
        QTEST(rules.planFirmwareType(), "planFirmwareType");
        QTEST(rules.homeIsItem(), "homeIsItem");
        QTEST(rules.keepsOldOnFailure(), "keepsOldOnFailure");
        QTEST(rules.uploadCancel(), "uploadCancel");
        QTEST(rules.hasMissionId(), "hasMissionId");
        QTEST(rules.confirmsCurrent(), "confirmsCurrent");
        QTEST(rules.deniedMeansRejected(), "deniedMeansRejected");
        QTEST(rules.restartParam(), "restartParam");
        QTEST(rules.landingParam(), "landingParam");
    }
    void test_T3_class_values_data() { addRows(kClassRows); }
    /** T3 7.3.2: 기체 종류에 따라 다른 값의 모든 칸이에요. 시동을 걸면 출발하는 모드에 미션 모드가 들어요. */
    void test_T3_class_values()
    {
        QFETCH(int, index);
        const auto& row = kClassRows[index];
        for (std::size_t i = 0; i < kClasses.size(); ++i)
            QCOMPARE(row.cell(pluginOf(row.autopilot), kClasses[i]), QString(row.want[i]));
    }
    /** T3 7.3.2: 0~65535의 명령 가운데 자리 명령·비행 명령과, 0~255의 틀 가운데 도를 쓰는 틀이에요. */
    void test_T3_command_and_frame_sets()
    {
        const auto places = [](std::uint8_t autopilot) {
            return commandsWhere([&](std::uint16_t command) { return rulesOf(autopilot).isPlace(command); });
        };
        QCOMPARE(places(kAp), (Numbers{16, 17, 18, 19, 21, 22, 30, 31, 36, 82, 84, 85, 92, 94, 179, 188, 189, 191, 195, 201}));
        const Numbers common{16, 17, 19, 21, 22, 31, 80, 84, 85, 195, 201, 4501};
        QCOMPARE(places(kPx4), common);
        QCOMPARE(places(kGeneric), common);
        Numbers frames;
        for (int frame = 0; frame <= 255; ++frame)
            if (usesDegrees(static_cast<std::uint8_t>(frame))) frames << frame;
        QCOMPARE(frames, (Numbers{0, 3, 5, 6, 10, 11}));
        Numbers want;
        for (int command = 1; command <= 95; ++command) want << command;
        want << 213 << 42702 << 42703;
        QCOMPARE(commandsWhere(isNavCommand), want);
    }
    /** T3 7.3.2: 종류를 대표하는 MAV_TYPE은 같은 종류로 돌아오고, 고를 수 있는 펌웨어는 ArduPilot·PX4 차례예요. */
    void test_T3_types_and_choices()
    {
        Numbers types;
        for (const auto vehicleClass : kClasses) {
            types << vehicleTypeOf(vehicleClass);
            QCOMPARE(vehicleClassOf(vehicleTypeOf(vehicleClass), -1), vehicleClass);
        }
        QCOMPARE(types, (Numbers{2, 1, 22, 10, 0}));
        const auto choices = FirmwarePluginFactory::choices();
        QCOMPARE(choices.size(), 2);
        QCOMPARE(int(choices[0].autopilot), 3);
        QCOMPARE(choices[0].name, QString("ArduPilot"));
        QCOMPARE(int(choices[1].autopilot), 12);
        QCOMPARE(choices[1].name, QString("PX4"));
    }
    void test_T3_steps_data() { addRows(kStepRows); }
    /** T3 s1~s20: 시작·공중 시작·이어가기의 단계 목록이에요. 표 밖의 줄은 PX4가 다른 모드에서는 Hold를 앞에 넣지 않는 것이에요. */
    void test_T3_steps()
    {
        QFETCH(int, index);
        const auto& row = kStepRows[index];
        const auto difference = mismatch(row.call(rulesOf(row.autopilot)), row.want);
        QVERIFY2(difference.isEmpty(), qPrintable(difference));
    }
    /** T3 7.3.3: 이어가기는 ArduPilot에서 공중 시작과 같고, ArduPilot 시작은 지금 모드를 보지 않으며, PX4는 종류를 가리지 않아요. */
    void test_T3_same_steps()
    {
        const auto& ap = rulesOf(kAp);
        for (const auto vehicleClass : {kMc, kFw, kVt}) {
            for (const bool rtl : {false, true}) QCOMPARE(ap.continueSteps(vehicleClass, 3, rtl), ap.airSteps(vehicleClass, 3, rtl));
            for (const bool armed : {false, true})
                for (const qint64 modeId : {3, 10}) QCOMPARE(ap.startSteps(vehicleClass, armed, modeId), ap.startSteps(vehicleClass, armed, -1));
        }
        const auto& px4 = rulesOf(kPx4);
        for (const auto vehicleClass : {kFw, kVt}) {
            for (const qint64 modeId : {qint64(-1), qint64(kMission)})
                QCOMPARE(px4.startSteps(vehicleClass, false, modeId), px4.startSteps(kMc, false, modeId));
            QCOMPARE(px4.startSteps(vehicleClass, true, -1), px4.startSteps(kMc, true, -1));
            for (const bool rtl : {false, true}) {
                QCOMPARE(px4.airSteps(vehicleClass, 3, rtl), px4.airSteps(kMc, 3, rtl));
                QCOMPARE(px4.continueSteps(vehicleClass, 3, rtl), px4.continueSteps(kMc, 3, rtl));
            }
            QCOMPARE(px4.airSteps(vehicleClass, 1, false), px4.airSteps(kMc, 1, false));
        }
        QCOMPARE(px4.startSteps(kMc, true, kMission), px4.startSteps(kMc, true, -1));
    }
    /** T3 7.3.3: 그 밖·모르는 종류와 범용은 단계가 없어요(63개 모두 빈 목록). */
    void test_T3_no_steps()
    {
        int checked = 0;
        for (const auto autopilot : kAutopilots) {
            for (const auto vehicleClass : kClasses) {
                if (autopilot != kGeneric && vehicleClass != kOther && vehicleClass != kUnknown) continue;
                const auto& rules = rulesOf(autopilot);
                for (const auto& steps : {rules.startSteps(vehicleClass, false, -1), rules.startSteps(vehicleClass, true, -1),
                                          rules.startSteps(vehicleClass, false, kMission), rules.airSteps(vehicleClass, 2, false),
                                          rules.airSteps(vehicleClass, 2, true), rules.continueSteps(vehicleClass, 2, false),
                                          rules.continueSteps(vehicleClass, 2, true)}) {
                    QVERIFY(steps.isEmpty());
                    ++checked;
                }
            }
        }
        QCOMPARE(checked, 63);
    }
};
QTEST_GUILESS_MAIN(MissionRulesTest)
#include "test_T3_mission_rules.moc"
