// [0.7.0 7.1.2 T1] specs/features/0.7.0-mission-code.md
#include "StepRunnerRig.h"
#include <QtTest>
#include <array>
using kgc::vehicle::outbound::OutboundKind;
class StepRunnerTest : public QObject {
    Q_OBJECT
private slots:
    /** T1 1: 단계를 하나씩 보내고 ACK와 모드·시동 확인 뒤에만 다음 단계를 보내요. 앞의 HEARTBEAT로 이미 맞으면 기다리지 않아요. */
    void test_T1_order()
    {
        Rig rig;
        rig.heartbeat(false, 0);
        rig.start({mode4(), arm(), takeoff()});
        QVERIFY(rig.runner.busy());
        QCOMPARE(rig.sender.commands, Commands{});
        settle();
        QCOMPARE(rig.sender.commands, Commands{176});
        rig.ack(176, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.sender.commands, Commands{176});
        QCOMPARE(rig.log, QStringList{});
        rig.heartbeat(false, 4);
        settle();
        QCOMPARE(rig.sender.commands, (Commands{176, 400}));
        rig.heartbeat(true, 4);
        settle();
        QCOMPARE(rig.sender.commands, (Commands{176, 400}));
        rig.ack(400, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.sender.commands, (Commands{176, 400, 22}));
        QCOMPARE(rig.log, QStringList{});
        rig.ack(22, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.log, QStringList{"done ok|"});
        QVERIFY(!rig.runner.busy());
        QCOMPARE(rig.sender.kinds, (QList{OutboundKind::Motion, OutboundKind::Arm, OutboundKind::Motion}));
    }
    void test_T1_rejection_data()
    {
        QTest::addColumn<int>("result");
        QTest::addColumn<QString>("expected");
        QTest::newRow("2 DENIED") << int(MAV_RESULT_DENIED) << "done Denied|";
        QTest::newRow("2 UNSUPPORTED") << int(MAV_RESULT_UNSUPPORTED) << "done Unsupported|";
        QTest::newRow("2 TEMPORARILY_REJECTED") << int(MAV_RESULT_TEMPORARILY_REJECTED) << "done TemporarilyRejected|";
        QTest::newRow("2 FAILED") << int(MAV_RESULT_FAILED) << "done Failed|";
        QTest::newRow("2 CANCELLED") << int(MAV_RESULT_CANCELLED) << "done Failed|";
    }
    /** T1 2: 거부된 ACK는 곧바로 그 오류로 끝나고, 뒤에 조종기로 시동이 걸려도 다음 단계를 보내지 않아요. */
    void test_T1_rejection()
    {
        QFETCH(int, result);
        QFETCH(QString, expected);
        Rig rig;
        rig.heartbeat(false, 4);
        rig.start({arm(), takeoff()});
        settle();
        rig.ack(400, MAV_RESULT(result));
        settle();
        rig.heartbeat(true, 4);
        settle();
        QCOMPARE(rig.log, QStringList{expected});
        QCOMPARE(rig.sender.commands, Commands{400});
    }
    /** T1 3: 확인 모드가 목록이면 하나만 맞아도 되고, 시동 조건도 함께 맞아야 해요. */
    void test_T1_mode_list()
    {
        Rig rig;
        rig.heartbeat(false, 0);
        rig.start({start300()});
        settle();
        rig.ack(300, MAV_RESULT_ACCEPTED);
        settle();
        rig.heartbeat(false, 27);
        settle();
        QCOMPARE(rig.log, QStringList{});
        rig.heartbeat(true, 27);
        settle();
        QCOMPARE(rig.log, QStringList{"done ok|"});
    }
    /** T1 4가: 시동 끄기는 거부 ACK에도 끝나지 않고 HEARTBEAT 시동 상태로 성공해요. */
    void test_T1_disarm_waits_for_heartbeat()
    {
        Rig rig;
        rig.heartbeat(true, 4);
        rig.start({disarm()});
        settle();
        rig.ack(400, MAV_RESULT_DENIED);
        settle();
        QCOMPARE(rig.log, QStringList{});
        rig.heartbeat(false, 4);
        QCOMPARE(rig.log, QStringList{"done ok|"});
    }
    /** T1 4나: 이미 꺼져 있으면 시동 끄기의 거부 ACK도 성공이에요. */
    void test_T1_disarm_already_off()
    {
        Rig rig;
        rig.heartbeat(false, 4);
        rig.start({disarm()});
        settle();
        rig.ack(400, MAV_RESULT_FAILED);
        settle();
        QCOMPARE(rig.log, QStringList{"done ok|"});
    }
    /** T1 5가~5아: 확인은 ACK 뒤 3초, 응답 없음은 큐가 포기한 4.8초에 끝나요. 큐가 멈춰도 확인을 기다리던 실행은 남아요. */
    void test_T1_timing()
    {
        enum { A, B, C, D, E, F, G, H };
        std::array<Rig, 8> rigs;
        rigs[A].heartbeat(false, 0);
        rigs[A].start({start300()});
        rigs[B].heartbeat(false, 0);
        rigs[B].start({start300()});
        rigs[C].heartbeat(false, 0);
        rigs[C].start({mode4()});
        rigs[D].heartbeat(true, 4);
        rigs[D].start({disarm()});
        rigs[E].heartbeat(false, 0);
        rigs[E].start({mode4()});
        rigs[F].heartbeat(true, 4);
        rigs[F].start({disarm()});
        rigs[G].heartbeat(true, 4);
        rigs[G].start({disarm()});
        rigs[H].heartbeat(false, 4);
        rigs[H].start({mode4()});
        settle();
        for (auto& rig : rigs) rig.clock.start();
        rigs[A].heartbeat(true, 0);
        rigs[A].ack(300, MAV_RESULT_ACCEPTED);
        rigs[B].heartbeat(false, 3);
        rigs[B].ack(300, MAV_RESULT_ACCEPTED);
        rigs[C].ack(176, MAV_RESULT_ACCEPTED);
        rigs[D].ack(400, MAV_RESULT_TEMPORARILY_REJECTED);
        rigs[E].ack(176, MAV_RESULT_ACCEPTED);
        rigs[G].heartbeat(false, 4);
        settle();
        rigs[E].queue.stop();
        settle();
        const auto waitUntil = [&rigs](qint64 ms) { QTest::qWait(int(std::max<qint64>(0, ms - rigs[A].clock.elapsed()))); };
        waitUntil(2800);
        for (const auto& rig : rigs) QCOMPARE(rig.log, QStringList{});
        waitUntil(3200);
        QCOMPARE(rigs[A].log, QStringList{"done ModeNotChanged|"});
        QCOMPARE(rigs[B].log, QStringList{"done ArmNotChanged|"});
        QCOMPARE(rigs[C].log, QStringList{"done ModeNotChanged|"});
        QCOMPARE(rigs[D].log, QStringList{"done TemporarilyRejected|"});
        QCOMPARE(rigs[E].log, QStringList{"done ModeNotChanged|"});
        for (int index : {F, G, H}) QCOMPARE(rigs[index].log, QStringList{});
        for (int index : {A, B, C, D, E}) QVERIFY(rigs[index].doneAt.first() >= 2990 && rigs[index].doneAt.first() <= 3200);
        waitUntil(5500);
        QCOMPARE(rigs[F].log, QStringList{"done NoAck|"});
        QCOMPARE(rigs[G].log, QStringList{"done ok|"});
        QCOMPARE(rigs[H].log, QStringList{"done NoAck|"});
        QCOMPARE(rigs[H].sender.commands, (Commands{176, 176, 176, 176}));
        for (int index : {F, G, H}) QVERIFY(rigs[index].doneAt.first() >= 4790 && rigs[index].doneAt.first() <= 5500);
    }
    /** T1 6: 링크가 없으면 NoLink(이미 꺼져 있어도), 큐가 멈추면 Gone으로 끝나요. */
    void test_T1_no_link_and_stopped_queue()
    {
        Rig down;
        down.sender.linkUp = false;
        down.start({takeoff()});
        settle();
        QCOMPARE(down.log, QStringList{"done NoLink|"});
        Rig off;
        off.heartbeat(false, 4);
        off.sender.linkUp = false;
        off.start({disarm()});
        settle();
        QCOMPARE(off.log, QStringList{"done NoLink|"});
        Rig gone;
        gone.start({takeoff()});
        settle();
        gone.queue.stop();
        settle();
        gone.start({takeoff()});
        settle();
        QCOMPARE(gone.log, (QStringList{"done Gone|", "done Gone|"}));
        QCOMPARE(gone.sender.commands, Commands{22});
    }
    /** T1 7: 시동 끄기가 끼어들면 남은 실행이 start 안에서 빈 글의 Preempted로 먼저 끝나고, 다른 문맥의 줄은 뒤에 나가요. */
    void test_T1_preempt()
    {
        Rig rig;
        rig.heartbeat(true, 0);
        rig.start({mode4(), takeoff()}, false, &rig.a);
        settle();
        rig.sendOther();
        rig.text(4, "Mode change failed");
        rig.start({disarm()}, true, &rig.b);
        QCOMPARE(rig.log, QStringList{"done Preempted|"});
        QVERIFY(rig.runner.busy());
        QCOMPARE(rig.sender.commands, (Commands{176, 400}));
        rig.ack(176, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.sender.commands, (Commands{176, 400}));
        rig.heartbeat(false, 0);
        rig.ack(400, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.log, (QStringList{"done Preempted|", "done ok|"}));
        QCOMPARE(rig.sender.commands, (Commands{176, 400, 512}));
        QCOMPARE(rig.otherResults, QStringList{});
        rig.ack(512, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.otherResults, QStringList{"ACCEPTED"});
    }
    /** T1 8: 줄 서 있던 이 실행기의 단계는 부른 쪽이 달라도 끼어들기에 지워져요. */
    void test_T1_queued_step_is_dropped()
    {
        Rig rig;
        rig.heartbeat(true, 0);
        rig.sendOther();
        settle();
        rig.start({mode4()}, false, &rig.a);
        settle();
        QCOMPARE(rig.sender.commands, Commands{512});
        rig.start({disarm()}, true, &rig.b);
        settle();
        QCOMPARE(rig.otherResults, QStringList{"Preempted"});
        rig.heartbeat(false, 0);
        rig.ack(400, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.sender.commands, (Commands{512, 400}));
        QCOMPARE(rig.log, (QStringList{"done Preempted|", "done ok|"}));
    }
    /** T1 9: 끼어들기는 첫 단계만이에요. 둘째 단계는 다른 문맥의 줄 뒤에 나가요. */
    void test_T1_only_first_step_preempts()
    {
        Rig rig;
        rig.heartbeat(true, 0);
        rig.start({disarm(), mode4()}, true);
        QCOMPARE(rig.sender.commands, Commands{400});
        rig.sendOther();
        rig.heartbeat(false, 0);
        rig.ack(400, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.sender.commands, (Commands{400, 512}));
        QCOMPARE(rig.otherResults, QStringList{});
        rig.ack(512, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.sender.commands, (Commands{400, 512, 176}));
        QCOMPARE(rig.otherResults, QStringList{"ACCEPTED"});
    }
    /** T1 10가·10나: 실행 중에 온 까닭 글의 마지막 것을 실패 때 주고, 성공이면 빈 글이에요. */
    void test_T1_reason()
    {
        Rig failed;
        failed.text(2, "before the run");
        failed.start({takeoff()});
        settle();
        failed.text(4, "first");
        failed.text(5, "second");
        failed.text(6, "third");
        failed.ack(22, MAV_RESULT_FAILED);
        settle();
        failed.text(4, "after");
        QCOMPARE(failed.log, QStringList{"done Failed|second"});
        Rig passed;
        passed.start({takeoff()});
        settle();
        passed.text(4, "word");
        passed.ack(22, MAV_RESULT_ACCEPTED);
        settle();
        passed.text(4, "after");
        QCOMPARE(passed.log, QStringList{"done ok|"});
    }
    /** T1 11가~11다: 이유 없이 실패한 뒤 1초 안의 첫 까닭 글을 한 번 주고, 새 실행이 시작되거나 늦으면 주지 않아요. */
    void test_T1_late_reason()
    {
        Rig once;
        once.start({arm()});
        settle();
        once.ack(400, MAV_RESULT_FAILED);
        settle();
        once.text(6, "info");
        once.text(4, "Arm: Compass not calibrated");
        once.text(4, "Arm: Throttle too high");
        QCOMPARE(once.log, (QStringList{"done Failed|", "late Arm: Compass not calibrated"}));
        Rig next;
        next.start({arm()});
        settle();
        next.ack(400, MAV_RESULT_FAILED);
        settle();
        next.start({takeoff()});
        settle();
        next.text(4, "Arm: Compass not calibrated");
        QCOMPARE(next.log, QStringList{"done Failed|"});
        Rig tooLate;
        tooLate.start({arm()});
        settle();
        tooLate.ack(400, MAV_RESULT_FAILED);
        settle();
        QTest::qWait(1100);
        tooLate.text(4, "Arm: Compass not calibrated");
        QCOMPARE(tooLate.log, QStringList{"done Failed|"});
    }
    /** T1 12: 끼어들지 않는 start도 남은 실행을 먼저 끝내고, 앞 실행의 늦은 응답은 버려요. */
    void test_T1_leftover_run()
    {
        Rig rig;
        rig.start({mode4()}, false, &rig.a);
        settle();
        rig.start({takeoff()}, false, &rig.b);
        QCOMPARE(rig.log, QStringList{"done Preempted|"});
        settle();
        rig.ack(176, MAV_RESULT_DENIED);
        settle();
        QCOMPARE(rig.sender.commands, (Commands{176, 22}));
        QVERIFY(rig.runner.busy());
        QCOMPARE(rig.log, QStringList{"done Preempted|"});
        rig.ack(22, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.log, (QStringList{"done Preempted|", "done ok|"}));
    }
    /** T1 13: 빈 목록은 start 안에서 성공으로 끝나고, 보내는 것도 busyChanged도 없어요. */
    void test_T1_empty_list()
    {
        Rig rig;
        int changes = 0;
        connect(&rig.runner, &kgc::vehicle::command::StepRunner::busyChanged, &rig.a, [&changes] { ++changes; });
        rig.start({});
        QCOMPARE(rig.log, QStringList{"done ok|"});
        settle();
        QCOMPARE(rig.sender.commands, Commands{});
        QCOMPARE(changes, 0);
    }
    /** T1 14: busyChanged는 값이 바뀔 때만, start의 끝과 done 다음에 나와요. done이 새 실행을 시작하면 나오지 않아요. */
    void test_T1_busy_changed()
    {
        Rig rig;
        connect(&rig.runner, &kgc::vehicle::command::StepRunner::busyChanged, &rig.a,
                [&rig] { rig.log << QStringLiteral("busy %1").arg(int(rig.runner.busy())); });
        rig.start({takeoff()});
        QCOMPARE(rig.log, QStringList{"busy 1"});
        settle();
        rig.ack(22, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.log, (QStringList{"busy 1", "done ok|", "busy 0"}));
        rig.log.clear();
        rig.start({mode4()});
        rig.start({disarm()}, true);
        QCOMPARE(rig.log, (QStringList{"busy 1", "done Preempted|", "busy 0", "busy 1"}));
        rig.heartbeat(false, 0);
        rig.ack(400, MAV_RESULT_ACCEPTED);
        settle();
        rig.log.clear();
        rig.runner.start({takeoff()}, false, &rig.a, [&rig](kgc::app::errors::Result<void>, const QString&) {
            rig.log << QStringLiteral("first %1").arg(int(rig.runner.busy()));
            rig.start({mode4()});
        });
        settle();
        rig.ack(22, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.log, (QStringList{"busy 1", "first 0"}));
        QVERIFY(rig.runner.busy());
    }
    /** T1 15: 문맥이 지워지면 done도 late도 부르지 않지만 실행은 끝까지 가요. */
    void test_T1_deleted_context()
    {
        Rig rig;
        auto context = std::make_unique<QObject>();
        rig.start({takeoff()}, false, context.get());
        settle();
        context.reset();
        rig.ack(22, MAV_RESULT_FAILED);
        settle();
        rig.text(4, "late");
        QCOMPARE(rig.log, QStringList{});
        QVERIFY(!rig.runner.busy());
    }
};
QTEST_GUILESS_MAIN(StepRunnerTest)
#include "test_T1_step_runner.moc"
