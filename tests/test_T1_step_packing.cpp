// [0.7.0 7.1.2 T1] specs/features/0.7.0-mission-code.md
#include "StepPacking.h"
#include "StepRunnerRig.h"
#include <QtTest>
#include <cmath>
using kgc::vehicle::command::CommandFailure;
using kgc::vehicle::command::StepError;
using kgc::vehicle::command::errorOf;
using kgc::vehicle::command::errorText;
using kgc::vehicle::command::make;
using kgc::vehicle::command::outboundKindOf;
using kgc::vehicle::command::toCommandInt;
using kgc::vehicle::command::toCommandLong;
using kgc::vehicle::firmware::CommandForm;
using kgc::vehicle::firmware::VehicleClass;
using kgc::vehicle::outbound::OutboundKind;
class StepPackingTest : public QObject {
    Q_OBJECT
private slots:
    void test_T1_outbound_kind_data()
    {
        QTest::addColumn<int>("command");
        QTest::addColumn<int>("kind");
        QTest::newRow("16 400") << int(MAV_CMD_COMPONENT_ARM_DISARM) << int(OutboundKind::Arm);
        QTest::newRow("16 176") << int(MAV_CMD_DO_SET_MODE) << int(OutboundKind::Motion);
        QTest::newRow("16 192") << int(MAV_CMD_DO_REPOSITION) << int(OutboundKind::Motion);
        QTest::newRow("16 22") << int(MAV_CMD_NAV_TAKEOFF) << int(OutboundKind::Motion);
        QTest::newRow("16 300") << int(MAV_CMD_MISSION_START) << int(OutboundKind::Motion);
        QTest::newRow("16 224") << int(MAV_CMD_DO_SET_MISSION_CURRENT) << int(OutboundKind::Motion);
    }
    /** T1 16: 시동 단계는 Arm, 그 밖은 Motion으로 보내요. */
    void test_T1_outbound_kind()
    {
        QFETCH(int, command);
        QFETCH(int, kind);
        kgc::vehicle::firmware::CommandStep step;
        step.command = static_cast<std::uint16_t>(command);
        QCOMPARE(int(outboundKindOf(step)), kind);
    }
    /** T1 16: Long 단계의 칸이 COMMAND_LONG으로 그대로 옮겨져요. */
    void test_T1_command_long()
    {
        kgc::vehicle::firmware::CommandStep step;
        step.form = CommandForm::Long;
        step.command = 224;
        step.param1 = 1;
        step.param2 = 2;
        step.param3 = 3;
        step.param4 = 4;
        step.param5 = 5;
        step.param6 = 6;
        step.param7 = 7;
        const auto packed = toCommandLong(step);
        QCOMPARE(packed.command, std::uint16_t(224));
        QCOMPARE(packed.param1, 1.0F);
        QCOMPARE(packed.param2, 2.0F);
        QCOMPARE(packed.param3, 3.0F);
        QCOMPARE(packed.param4, 4.0F);
        QCOMPARE(packed.param5, 5.0F);
        QCOMPARE(packed.param6, 6.0F);
        QCOMPARE(packed.param7, 7.0F);
        QCOMPARE(packed.targetCompid, std::uint8_t(1));
    }
    /** T1 16: ArduPilot 여기로 가기 단계가 COMMAND_INT로 옮겨지고, 실행하면 COMMAND_INT(75)로 나가요. */
    void test_T1_command_int()
    {
        Rig rig;
        const auto step = rig.plugin->goToSteps(VehicleClass::Multicopter, 35.1605, 129.1622, 50).at(0);
        const auto packed = toCommandInt(step);
        QCOMPARE(packed.command, std::uint16_t(192));
        QCOMPARE(packed.frame, std::uint8_t(MAV_FRAME_GLOBAL_RELATIVE_ALT_INT));
        QCOMPARE(packed.param1, -1.0F);
        QCOMPARE(packed.param2, 1.0F);
        QCOMPARE(packed.param3, 0.0F);
        QVERIFY(std::isnan(packed.param4));
        QCOMPARE(packed.x, 351605000);
        QCOMPARE(packed.y, 1291622000);
        QCOMPARE(packed.z, 50.0F);
        QCOMPARE(packed.targetCompid, std::uint8_t(1));
        rig.start({step});
        settle();
        QCOMPARE(rig.sender.commands, Commands{192});
        QCOMPARE(int(rig.sender.frames.first().msgid), 75);
    }
    /** T1 17: ACK 결과가 같은 뜻의 단계 오류로 옮겨져요. */
    void test_T1_error_of_result()
    {
        QCOMPARE(errorOf(MAV_RESULT_DENIED), StepError::Denied);
        QCOMPARE(errorOf(MAV_RESULT_UNSUPPORTED), StepError::Unsupported);
        QCOMPARE(errorOf(MAV_RESULT_TEMPORARILY_REJECTED), StepError::TemporarilyRejected);
        QCOMPARE(errorOf(MAV_RESULT_FAILED), StepError::Failed);
        QCOMPARE(errorOf(MAV_RESULT_CANCELLED), StepError::Failed);
    }
    /** T1 17: 큐의 실패가 같은 뜻의 단계 오류로 옮겨져요. */
    void test_T1_error_of_failure()
    {
        QCOMPARE(errorOf(CommandFailure::Timeout), StepError::NoAck);
        QCOMPARE(errorOf(CommandFailure::Gone), StepError::Gone);
        QCOMPARE(errorOf(CommandFailure::NoLink), StepError::NoLink);
        QCOMPARE(errorOf(CommandFailure::Preempted), StepError::Preempted);
    }
    void test_T1_error_korean_data()
    {
        QTest::addColumn<int>("error");
        QTest::addColumn<QString>("text");
        QTest::newRow("NoLink") << int(StepError::NoLink) << "기체 연결 없음";
        QTest::newRow("NoAck") << int(StepError::NoAck) << "기체 응답 없음";
        QTest::newRow("Denied") << int(StepError::Denied) << "기체가 거부";
        QTest::newRow("Unsupported") << int(StepError::Unsupported) << "기체가 지원하지 않는 명령";
        QTest::newRow("TemporarilyRejected") << int(StepError::TemporarilyRejected) << "기체가 현재 수락 불가";
        QTest::newRow("Failed") << int(StepError::Failed) << "기체에서 실행 안 됨";
        QTest::newRow("ModeNotChanged") << int(StepError::ModeNotChanged) << "기체 모드 변경 안 됨";
        QTest::newRow("ArmNotChanged") << int(StepError::ArmNotChanged) << "기체 시동 상태 변경 안 됨";
        QTest::newRow("Preempted") << int(StepError::Preempted) << "시동 끄기 또는 비상 정지로 중단";
        QTest::newRow("Gone") << int(StepError::Gone) << "기체 사라짐";
    }
    /** T1 §2.3: 열 오류의 한국어 글이 표와 같아요. */
    void test_T1_error_korean()
    {
        QFETCH(int, error);
        QFETCH(QString, text);
        QCOMPARE(errorText(make(StepError(error))), text);
    }
    /** T1 17: 열 오류 모두 화면 글이 있고, 모르는 번호와 다른 모듈의 코드는 빈 글이에요. */
    void test_T1_error_text()
    {
        for (std::uint16_t code = 1; code <= 10; ++code)
            QVERIFY(!errorText({kgc::vehicle::command::kModuleId, code}).isEmpty());
        QCOMPARE(errorText(make(StepError::ModeNotChanged)), QStringLiteral("기체 모드 변경 안 됨"));
        QVERIFY(errorText({kgc::vehicle::command::kModuleId, 11}).isEmpty());
        QVERIFY(errorText({kgc::app::errors::ModuleId{114}, 1}).isEmpty());
    }
};
QTEST_GUILESS_MAIN(StepPackingTest)
#include "test_T1_step_packing.moc"
