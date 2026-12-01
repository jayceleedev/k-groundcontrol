// [0.7.0 7.3.7 T3] specs/features/0.7.0-mission-code.md
#include <kgc/vehicle/firmware/FirmwarePluginFactory.h>
#include <kgc/vehicle/firmware/MissionRules.h>
#include <QtTest>
using kgc::vehicle::firmware::FirmwarePlugin;
using kgc::vehicle::firmware::FirmwarePluginFactory;
using kgc::vehicle::firmware::MissionOutcome;
using kgc::vehicle::firmware::VehicleClass;
Q_DECLARE_METATYPE(kgc::vehicle::firmware::MissionOutcome)
class MissionRulesStatesTest : public QObject {
    Q_OBJECT
    // 규칙의 참조를 쓰는 동안 플러그인이 살아 있어야 해요.
    const std::unique_ptr<FirmwarePlugin> ap_ = FirmwarePluginFactory::create(3);
    const std::unique_ptr<FirmwarePlugin> px4_ = FirmwarePluginFactory::create(12);
    const std::unique_ptr<FirmwarePlugin> generic_ = FirmwarePluginFactory::create(250);
private slots:
    void test_T3_reports_state_data()
    {
        QTest::addColumn<QString>("version");
        QTest::addColumn<bool>("px4");
        QTest::newRow("1.18.0") << "1.18.0" << true;
        QTest::newRow("1.17.0") << "1.17.0" << true;
        QTest::newRow("1.16.2") << "1.16.2" << false;
        QTest::newRow("1.15.4") << "1.15.4" << false;
        QTest::newRow("empty") << "" << false;
        // 표의 벡터가 보지 않는 줄: 버전은 자리마다 수로 견줘요(§3.9).
        QTest::newRow("1.17.1") << "1.17.1" << true;
        QTest::newRow("2.0.0") << "2.0.0" << true;
        QTest::newRow("1.16.3") << "1.16.3" << false;
        QTest::newRow("1.9.9") << "1.9.9" << false;
    }
    /** T3 7.3.7: mission_state를 ArduPilot은 늘, PX4는 1.17부터 채우고 범용은 모르는 것으로 봐요. */
    void test_T3_reports_state()
    {
        QFETCH(QString, version);
        QFETCH(bool, px4);
        QVERIFY(ap_->missionRules().reportsState(version));
        QCOMPARE(px4_->missionRules().reportsState(version), px4);
        QVERIFY(!generic_->missionRules().reportsState(version));
    }
    void test_T3_outcome_data()
    {
        QTest::addColumn<int>("state");
        QTest::addColumn<int>("total");
        QTest::addColumn<bool>("homeKnown");
        QTest::addColumn<bool>("lastItemDone");
        QTest::addColumn<QString>("version");
        QTest::addColumn<MissionOutcome>("ap");
        QTest::addColumn<MissionOutcome>("px4");
        const auto unknown = MissionOutcome::Unknown;
        const auto finished = MissionOutcome::Finished;
        const auto rejected = MissionOutcome::Rejected;
        QTest::newRow("5 6 yes no 1.17.0") << 5 << 6 << true << false << "1.17.0" << finished << finished;
        QTest::newRow("5 0 no no 1.18.0") << 5 << 0 << false << false << "1.18.0" << finished << finished;
        QTest::newRow("1 6 yes no 1.17.0") << 1 << 6 << true << false << "1.17.0" << unknown << rejected;
        QTest::newRow("1 0 yes no 1.17.0") << 1 << 0 << true << false << "1.17.0" << unknown << unknown;
        QTest::newRow("1 6 no no 1.18.0") << 1 << 6 << false << false << "1.18.0" << unknown << unknown;
        QTest::newRow("3 6 yes yes 1.18.0") << 3 << 6 << true << true << "1.18.0" << unknown << unknown;
        QTest::newRow("4 6 yes no 1.18.0") << 4 << 6 << true << false << "1.18.0" << unknown << unknown;
        QTest::newRow("0 6 yes yes 1.16.2") << 0 << 6 << true << true << "1.16.2" << unknown << finished;
        QTest::newRow("5 6 yes no 1.16.2") << 5 << 6 << true << false << "1.16.2" << finished << unknown;
        QTest::newRow("1 6 yes no 1.15.4") << 1 << 6 << true << false << "1.15.4" << unknown << unknown;
        QTest::newRow("0 6 yes yes empty") << 0 << 6 << true << true << "" << unknown << finished;
        QTest::newRow("0 6 yes no empty") << 0 << 6 << true << false << "" << unknown << unknown;
        // 표의 벡터가 보지 않는 줄: 항목이 하나라도 있으면 거부이고(수가 음수면 아니에요), 상태 0·2는 1.17부터 끝남도 거부도 아니에요(§3.9).
        QTest::newRow("1 1 yes no 1.17.0") << 1 << 1 << true << false << "1.17.0" << unknown << rejected;
        QTest::newRow("1 -1 yes no 1.17.0") << 1 << -1 << true << false << "1.17.0" << unknown << unknown;
        QTest::newRow("0 6 yes yes 1.17.0") << 0 << 6 << true << true << "1.17.0" << unknown << unknown;
        QTest::newRow("2 6 yes yes 1.18.0") << 2 << 6 << true << true << "1.18.0" << unknown << unknown;
    }
    /** T3 7.3.7: MISSION_CURRENT의 상태로 끝남·거부를 정해요. 범용은 늘 모름이에요. */
    void test_T3_outcome()
    {
        QFETCH(int, state);
        QFETCH(int, total);
        QFETCH(bool, homeKnown);
        QFETCH(bool, lastItemDone);
        QFETCH(QString, version);
        QFETCH(MissionOutcome, ap);
        QFETCH(MissionOutcome, px4);
        QCOMPARE(ap_->missionRules().outcome(state, total, homeKnown, lastItemDone, version), ap);
        QCOMPARE(px4_->missionRules().outcome(state, total, homeKnown, lastItemDone, version), px4);
        QCOMPARE(generic_->missionRules().outcome(state, total, homeKnown, lastItemDone, version), MissionOutcome::Unknown);
    }
    void test_T3_reject_text_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<bool>("rejected");
        QTest::newRow("rejected") << "Mission rejected: Landing waypoint/pattern required." << true;
        QTest::newRow("geofence violation") << "Geofence violation for waypoint 2" << true;
        QTest::newRow("geofence home") << "Geofence requires valid home position" << true;
        QTest::newRow("lower case") << "mission rejected" << false;
        QTest::newRow("leading space") << " Mission rejected" << false;
        QTest::newRow("reached") << "Reached command #3" << false;
        QTest::newRow("finished") << "Mission finished, loitering" << false;
        QTest::newRow("empty") << "" << false;
        // 표의 벡터가 보지 않는 줄: 두 낱말만으로 시작하면 되고, 그 낱말도 대소문자와 맨 앞을 지켜요(§3.9).
        QTest::newRow("bare rejected") << "Mission rejected" << true;
        QTest::newRow("bare geofence") << "Geofence" << true;
        QTest::newRow("shorter") << "Mission reject" << false;
        QTest::newRow("lower case geofence") << "geofence violation" << false;
        QTest::newRow("leading space geofence") << " Geofence violation" << false;
    }
    /** T3 7.3.7: 거부를 알리는 기체 글이에요(PX4·범용). ArduPilot은 그런 글이 없어요. */
    void test_T3_reject_text()
    {
        QFETCH(QString, text);
        QFETCH(bool, rejected);
        QVERIFY(!ap_->missionRules().isRejectText(text));
        QCOMPARE(px4_->missionRules().isRejectText(text), rejected);
        QCOMPARE(generic_->missionRules().isRejectText(text), rejected);
    }
    void test_T3_landing_required_data()
    {
        QTest::addColumn<double>("value");
        QTest::addColumn<bool>("withoutTakeoff");
        QTest::addColumn<bool>("withTakeoff");
        QTest::newRow("unknown") << qQNaN() << true << true;
        QTest::newRow("0") << 0.0 << false << false;
        QTest::newRow("1") << 1.0 << false << false;
        QTest::newRow("2") << 2.0 << true << true;
        QTest::newRow("3") << 3.0 << true << true;
        QTest::newRow("4") << 4.0 << false << true;
        QTest::newRow("5") << 5.0 << false << true;
        QTest::newRow("6") << 6.0 << false << false;
        // 표의 벡터가 보지 않는 줄: 정수가 아니거나 음수인 값도 '다른 수'예요(§3.9).
        QTest::newRow("2.5") << 2.5 << false << false;
        QTest::newRow("4.5") << 4.5 << false << false;
        QTest::newRow("-1") << -1.0 << false << false;
    }
    /** T3 7.3.7: 착륙 항목은 PX4 고정익·VTOL만 파라미터에 따라 요구해요(값 NaN은 모름이에요). */
    void test_T3_landing_required()
    {
        QFETCH(double, value);
        QFETCH(bool, withoutTakeoff);
        QFETCH(bool, withTakeoff);
        const auto param = qIsNaN(value) ? std::optional<double>() : std::optional<double>(value);
        for (const auto vehicleClass : {VehicleClass::Multicopter, VehicleClass::FixedWing, VehicleClass::Vtol,
                                        VehicleClass::Other, VehicleClass::Unknown}) {
            const bool wings = vehicleClass == VehicleClass::FixedWing || vehicleClass == VehicleClass::Vtol;
            QCOMPARE(px4_->missionRules().landingRequired(vehicleClass, param, false), wings && withoutTakeoff);
            QCOMPARE(px4_->missionRules().landingRequired(vehicleClass, param, true), wings && withTakeoff);
            for (const bool takeoff : {false, true}) {
                QVERIFY(!ap_->missionRules().landingRequired(vehicleClass, param, takeoff));
                QVERIFY(!generic_->missionRules().landingRequired(vehicleClass, param, takeoff));
            }
        }
    }
};
QTEST_GUILESS_MAIN(MissionRulesStatesTest)
#include "test_T3_mission_rules_states.moc"
