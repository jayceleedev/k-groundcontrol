// [0.7.0 2.4 T1] specs/features/0.7.0-mission-code.md
#include "StepRunnerRig.h"
#include <QtTest>
class StepRunnerMoreTest : public QObject {
    Q_OBJECT
private slots:
    /** T1 §2.4-1·6: ACK를 받고 HEARTBEAT를 기다리던 실행이 시동 끄기에 밀리면, 시동 끄기는 제 ACK가 오기 전에 끝나지 않아요. */
    void test_T1_preempt_while_confirming()
    {
        Rig rig;
        rig.heartbeat(true, 0);
        rig.start({mode4(), takeoff()}, false, &rig.a);
        settle();
        rig.ack(176, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.log, QStringList{});
        rig.start({disarm()}, true, &rig.b);
        QCOMPARE(rig.log, QStringList{"done Preempted|"});
        rig.heartbeat(false, 4);
        settle();
        QCOMPARE(rig.log, QStringList{"done Preempted|"});
        QVERIFY(rig.runner.busy());
        rig.ack(400, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.log, (QStringList{"done Preempted|", "done ok|"}));
        QCOMPARE(rig.sender.commands, (Commands{176, 400}));
    }
    /** T1 §2.4-9: 쉬는 동안의 글과, 성공하거나 밀려 끝난 실행의 글은 다음 실행의 이유가 되지 않아요. */
    void test_T1_reason_stays_in_its_run()
    {
        Rig idle;
        idle.text(4, "while idle");
        idle.start({takeoff()});
        settle();
        idle.ack(22, MAV_RESULT_FAILED);
        settle();
        QCOMPARE(idle.log, QStringList{"done Failed|"});
        Rig passed;
        passed.start({takeoff()});
        settle();
        passed.text(4, "word of a run that passed");
        passed.ack(22, MAV_RESULT_ACCEPTED);
        settle();
        passed.start({takeoff()});
        settle();
        passed.ack(22, MAV_RESULT_FAILED);
        settle();
        QCOMPARE(passed.log, (QStringList{"done ok|", "done Failed|"}));
        Rig pushed;
        pushed.start({mode4()}, false, &pushed.a);
        settle();
        pushed.text(4, "word of a run that was pushed out");
        pushed.start({arm()}, true, &pushed.b);
        settle();
        pushed.ack(400, MAV_RESULT_FAILED);
        settle();
        QCOMPARE(pushed.log, (QStringList{"done Preempted|", "done Failed|"}));
    }
    /** T1 §2.4-10: 이유 없이 실패한 뒤 0.9초에 온 글은 늦은 이유로 전해져요. */
    void test_T1_late_reason_within_grace()
    {
        Rig rig;
        rig.start({arm()});
        settle();
        rig.ack(400, MAV_RESULT_FAILED);
        settle();
        QTest::qWait(900);
        rig.text(4, "Arm: Compass not calibrated");
        QCOMPARE(rig.log, (QStringList{"done Failed|", "late Arm: Compass not calibrated"}));
    }
};
QTEST_GUILESS_MAIN(StepRunnerMoreTest)
#include "test_T1_step_runner_more.moc"
