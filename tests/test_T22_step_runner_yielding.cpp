// [0.8.0 T22] specs/features/0.8.0-addon-code.md
#include "StepRunnerRig.h"
#include <QtTest>
using kgc::vehicle::command::CommandLong;
using kgc::vehicle::command::CommandOptions;
using kgc::vehicle::command::CommandResult;
using kgc::vehicle::firmware::CommandStep;
using kgc::vehicle::outbound::OutboundKind;
namespace {
QString kindName(OutboundKind kind)
{
    switch (kind) {
    case OutboundKind::Arm: return QStringLiteral("Arm");
    case OutboundKind::Motion: return QStringLiteral("Motion");
    case OutboundKind::Command: return QStringLiteral("Command");
    case OutboundKind::Param: return QStringLiteral("Param");
    case OutboundKind::Mission: return QStringLiteral("Mission");
    case OutboundKind::Other: return QStringLiteral("Other");
    }
    return QStringLiteral("?");
}
/** 0.7.0 한 벌에 busyChanged 기록과 양보 실행·앱 실행 시작을 더한 것이에요(§10.22). */
struct YieldRig : Rig {
    YieldRig()
    {
        QObject::connect(&runner, &kgc::vehicle::command::StepRunner::busyChanged, &a,
                         [this] { log << (runner.busy() ? QStringLiteral("busy 1") : QStringLiteral("busy 0")); });
    }
    /** 플러그인의 모드 바꾸기처럼 양보 실행을 시작해요. */
    void yieldStart(QList<CommandStep> steps) { runner.start(std::move(steps), false, &a, doneLog(), lateLog(), true); }
    /** fly·mission처럼 앱의 실행을 시작해요. */
    void appStart(QList<CommandStep> steps, bool preempt = false) { runner.start(std::move(steps), preempt, &b, doneLog(), lateLog()); }
    /** 기체 큐의 플러그인 511 자리처럼 다른 문맥의 511을 {1200 ms, 재시도 1, Command}로 줄 세워요. */
    void sendStream()
    {
        CommandLong request;
        request.command = MAV_CMD_SET_MESSAGE_INTERVAL;
        request.param1 = 74;
        request.param2 = 200000;
        CommandOptions options;
        options.retries = 1;
        queue.send(request, options, [](CommandResult) {}, &other);
    }
    /** 표의 칸 여섯(log, cmds, kinds, busy(), running(), 다른 문맥 512의 결과)을 한 줄로 적어요. */
    QString state() const
    {
        QStringList numbers;
        for (const auto command : sender.commands) numbers << QString::number(command);
        QStringList names;
        for (const auto kind : sender.kinds) names << kindName(kind);
        return QStringLiteral("log=[%1] cmds=[%2] kinds=[%3] busy=%4 running=%5 other=[%6]")
            .arg(log.join(u','), numbers.join(u','), names.join(u','), QString::number(runner.busy()),
                 QString::number(runner.running()), otherResults.join(u','));
    }
    /** 이벤트 고리를 실제 시간으로 돌리며, 첫 명령에서 잰 ms로 나간 명령을 "번호@ms"로 적어요. */
    QList<std::pair<std::uint16_t, qint64>> timeline(const QElapsedTimer& clock, qint64 untilMs)
    {
        QList<std::pair<std::uint16_t, qint64>> sent{{sender.commands.first(), 0}};
        while (clock.elapsed() < untilMs) {
            QTest::qWait(5);
            while (sent.size() < sender.commands.size()) sent.append({sender.commands[sent.size()], clock.elapsed()});
        }
        return sent;
    }
};
QString line(const char* log, const char* cmds, const char* kinds, bool busy, bool running, const char* other = "")
{
    return QStringLiteral("log=[%1] cmds=[%2] kinds=[%3] busy=%4 running=%5 other=[%6]")
        .arg(QString::fromUtf8(log), QString::fromUtf8(cmds), QString::fromUtf8(kinds), QString::number(busy),
             QString::number(running), QString::fromUtf8(other));
}
// 시각 벡터는 ±150 ms로 봐요.
bool near(qint64 actual, qint64 expected) { return actual >= expected - 150 && actual <= expected + 150; }
}
class StepRunnerYieldingTest : public QObject {
    Q_OBJECT
private slots:
    /** T22 Y1(§2.12-1): 양보 실행은 busy()를 켜지 않고 busyChanged를 내지 않으며, 끝날 때까지 running()만 참이에요. */
    void test_T22_yield_alone()
    {
        YieldRig rig;
        rig.heartbeat(false, 0);
        rig.yieldStart({mode4()});
        QCOMPARE(rig.state(), line("", "", "", false, true));
        settle();
        QCOMPARE(rig.state(), line("", "176", "Motion", false, true));
        rig.ack(176, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.state(), line("", "176", "Motion", false, true));
        rig.heartbeat(false, 4);
        settle();
        QCOMPARE(rig.state(), line("done ok|", "176", "Motion", false, false));
    }
    /** T22 Y2(§2.12-2·3): 앱의 실행이 양보 실행을 Preempted로 끝내고, busyChanged는 새 실행의 참 하나이며, 나간 양보 단계 뒤에 앱의 첫 단계가 나가요. */
    void test_T22_app_run_pushes_yield()
    {
        YieldRig rig;
        rig.heartbeat(false, 0);
        rig.yieldStart({mode4()});
        settle();
        QCOMPARE(rig.state(), line("", "176", "Motion", false, true));
        rig.appStart({takeoff()});
        QCOMPARE(rig.state(), line("done Preempted|,busy 1", "176", "Motion", true, true));
        settle();
        QCOMPARE(rig.state(), line("done Preempted|,busy 1", "176", "Motion", true, true));
        rig.ack(176, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.state(), line("done Preempted|,busy 1", "176,22", "Motion,Motion", true, true));
        rig.heartbeat(false, 4);
        rig.ack(22, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.state(), line("done Preempted|,busy 1,done ok|,busy 0", "176,22", "Motion,Motion", false, false));
    }
    /** T22 Y3(§2.12-4): 시동 끄기의 끼어들기는 양보 단계도 큐에서 끝내고 곧바로 나가며, 양보 단계의 늦은 ACK는 버려요. */
    void test_T22_disarm_preempts_yield()
    {
        YieldRig rig;
        rig.heartbeat(true, 0);
        rig.yieldStart({mode4()});
        settle();
        QCOMPARE(rig.state(), line("", "176", "Motion", false, true));
        rig.appStart({disarm()}, true);
        QCOMPARE(rig.state(), line("done Preempted|,busy 1", "176,400", "Motion,Arm", true, true));
        settle();
        QCOMPARE(rig.state(), line("done Preempted|,busy 1", "176,400", "Motion,Arm", true, true));
        rig.heartbeat(false, 0);
        rig.ack(400, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.state(), line("done Preempted|,busy 1,done ok|,busy 0", "176,400", "Motion,Arm", false, false));
        rig.ack(176, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.state(), line("done Preempted|,busy 1,done ok|,busy 0", "176,400", "Motion,Arm", false, false));
    }
    /** T22 Y4(§2.12-7): 양보 단계의 거부는 다른 실행과 같이 그 오류로 끝나요. */
    void test_T22_yield_denied()
    {
        YieldRig rig;
        rig.heartbeat(false, 0);
        rig.yieldStart({mode4()});
        settle();
        rig.ack(176, MAV_RESULT_DENIED);
        settle();
        QCOMPARE(rig.state(), line("done Denied|", "176", "Motion", false, false));
    }
    /** T22 Y5(§2.12-5): 빈 목록으로 밀어도 양보 실행은 Preempted, 새 실행은 곧바로 성공이고 busyChanged는 없어요. */
    void test_T22_empty_app_run()
    {
        YieldRig rig;
        rig.heartbeat(false, 0);
        rig.yieldStart({mode4()});
        settle();
        rig.appStart({});
        QCOMPARE(rig.state(), line("done Preempted|,done ok|", "176", "Motion", false, false));
        settle();
        QCOMPARE(rig.state(), line("done Preempted|,done ok|", "176", "Motion", false, false));
    }
    /** T22 Y6(§2.12-1): 앱의 실행이 끝난 뒤 시작한 양보 실행은 busyChanged 없이 끝까지 가요. */
    void test_T22_yield_after_app_run()
    {
        YieldRig rig;
        rig.heartbeat(false, 0);
        rig.appStart({takeoff()});
        settle();
        QCOMPARE(rig.state(), line("busy 1", "22", "Motion", true, true));
        rig.ack(22, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.state(), line("busy 1,done ok|,busy 0", "22", "Motion", false, false));
        rig.yieldStart({mode4()});
        settle();
        QCOMPARE(rig.state(), line("busy 1,done ok|,busy 0", "22,176", "Motion,Motion", false, true));
        rig.heartbeat(false, 4);
        rig.ack(176, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.state(), line("busy 1,done ok|,busy 0,done ok|", "22,176", "Motion,Motion", false, false));
    }
    /** T22 Y7(§2.12-2·3): 다른 문맥의 512는 그대로 차례를 지키고, 앱의 첫 단계는 나간 양보 단계와 512 뒤에 나가요. */
    void test_T22_other_context_keeps_order()
    {
        YieldRig rig;
        rig.heartbeat(false, 0);
        rig.yieldStart({mode4()});
        settle();
        rig.sendOther();
        settle();
        QCOMPARE(rig.state(), line("", "176", "Motion", false, true));
        rig.appStart({takeoff()});
        settle();
        QCOMPARE(rig.state(), line("done Preempted|,busy 1", "176", "Motion", true, true));
        rig.ack(176, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.state(), line("done Preempted|,busy 1", "176,512", "Motion,Command", true, true));
        rig.ack(512, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.state(), line("done Preempted|,busy 1", "176,512,22", "Motion,Command,Motion", true, true, "ACCEPTED"));
        rig.heartbeat(false, 4);
        rig.ack(22, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.state(),
                 line("done Preempted|,busy 1,done ok|,busy 0", "176,512,22", "Motion,Command,Motion", false, false, "ACCEPTED"));
    }
    /** T22 Y8(§2.12-2): HEARTBEAT 확인을 기다리던 양보 실행도 앱의 실행에 밀리고, 그 뒤의 HEARTBEAT는 앱의 실행만 봐요. */
    void test_T22_push_while_confirming()
    {
        YieldRig rig;
        rig.heartbeat(false, 0);
        rig.yieldStart({mode4()});
        settle();
        rig.ack(176, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.state(), line("", "176", "Motion", false, true));
        rig.appStart({takeoff()});
        QCOMPARE(rig.state(), line("done Preempted|,busy 1", "176", "Motion", true, true));
        settle();
        QCOMPARE(rig.state(), line("done Preempted|,busy 1", "176,22", "Motion,Motion", true, true));
        rig.heartbeat(false, 4);
        settle();
        QCOMPARE(rig.state(), line("done Preempted|,busy 1", "176,22", "Motion,Motion", true, true));
    }
    /** T22 Y9(§2.12-8): 나간 양보 단계는 재시도 없이 한 번(1.2초)이라 앱의 첫 단계는 약 1.2초 뒤에 나가요. */
    void test_T22_yield_step_sent_once()
    {
        YieldRig rig;
        rig.heartbeat(false, 0);
        rig.yieldStart({mode4()});
        settle();
        QElapsedTimer clock;
        clock.start();
        rig.appStart({takeoff()});
        const auto sent = rig.timeline(clock, 3000);
        QCOMPARE(sent.size(), 3);
        const std::pair<std::uint16_t, qint64> expected[] = {{176, 0}, {22, 1202}, {22, 2402}};
        for (int index = 0; index < 3; ++index) {
            QCOMPARE(sent[index].first, expected[index].first);
            QVERIFY2(near(sent[index].second, expected[index].second), qPrintable(QString::number(sent[index].second)));
        }
        QCOMPARE(rig.log, (QStringList{"done Preempted|", "busy 1"}));
    }
    /** T22 Y10(§2.12-8·10): 플러그인 511 뒤에 줄 선 양보 단계는 앱의 실행이 밀 때 빠져 나가지 않고, 앱의 첫 단계가 약 2.4초 뒤에 나가요. */
    void test_T22_queued_yield_step_withdrawn()
    {
        YieldRig rig;
        rig.heartbeat(false, 0);
        rig.sendStream();
        settle();
        QElapsedTimer clock;
        clock.start();
        rig.yieldStart({mode4()});
        rig.appStart({takeoff()});
        const auto sent = rig.timeline(clock, 4200);
        QCOMPARE(sent.size(), 4);
        const std::pair<std::uint16_t, qint64> expected[] = {{511, 0}, {511, 1200}, {22, 2403}, {22, 3605}};
        for (int index = 0; index < 4; ++index) {
            QCOMPARE(sent[index].first, expected[index].first);
            QVERIFY2(near(sent[index].second, expected[index].second), qPrintable(QString::number(sent[index].second)));
        }
        QCOMPARE(rig.log, (QStringList{"done Preempted|", "busy 1"}));
    }
    /** T22 Y11(§2.12-8): 나간 양보 단계 뒤에 플러그인 511이 줄 서 있으면 앱의 첫 단계는 약 3.6초 뒤에 나가요(addon §5.4-11의 한계). */
    void test_T22_yield_then_stream_delay()
    {
        YieldRig rig;
        rig.heartbeat(false, 0);
        rig.yieldStart({mode4()});
        settle();
        QElapsedTimer clock;
        clock.start();
        rig.sendStream();
        rig.appStart({takeoff()});
        const auto sent = rig.timeline(clock, 5400);
        QCOMPARE(sent.size(), 5);
        const std::pair<std::uint16_t, qint64> expected[] = {{176, 0}, {511, 1202}, {511, 2404}, {22, 3607}, {22, 4809}};
        for (int index = 0; index < 5; ++index) {
            QCOMPARE(sent[index].first, expected[index].first);
            QVERIFY2(near(sent[index].second, expected[index].second), qPrintable(QString::number(sent[index].second)));
        }
        QCOMPARE(rig.log, (QStringList{"done Preempted|", "busy 1"}));
    }
    /** T22 Y12(§2.12-9): sendNow는 줄 밖에서 곧바로 한 번(confirmation 0) 나가 송신 결과를 돌려주고 기다리던 명령은 그대로이며,
     *  링크가 없거나 큐가 멈췄으면 NoLink예요. */
    void test_T22_send_now()
    {
        using kgc::vehicle::outbound::OutboundError;
        YieldRig rig;
        rig.heartbeat(false, 0);
        rig.sendOther();
        settle();
        QCOMPARE(rig.state(), line("", "512", "Command", false, false));
        CommandLong restore;
        restore.command = MAV_CMD_SET_MESSAGE_INTERVAL;
        restore.param1 = 147;
        restore.param2 = 0;
        QVERIFY(rig.queue.sendNow(restore, OutboundKind::Command).has_value());
        QCOMPARE(rig.state(), line("", "512,511", "Command,Command", false, false));
        mavlink_command_long_t frame{};
        mavlink_msg_command_long_decode(&rig.sender.frames.last(), &frame);
        QCOMPARE(frame.param1, 147.0F);
        QCOMPARE(frame.param2, 0.0F);
        QCOMPARE(int(frame.confirmation), 0);
        QCOMPARE(int(frame.target_system), 7);
        QCOMPARE(int(frame.target_component), 1);
        settle();
        QCOMPARE(rig.state(), line("", "512,511", "Command,Command", false, false));
        rig.ack(512, MAV_RESULT_ACCEPTED);
        settle();
        QCOMPARE(rig.state(), line("", "512,511", "Command,Command", false, false, "ACCEPTED"));
        rig.sender.linkUp = false;
        const auto down = rig.queue.sendNow(restore, OutboundKind::Command);
        QVERIFY(!down);
        QVERIFY(down.error() == kgc::vehicle::outbound::make(OutboundError::NoLink));
        QCOMPARE(rig.state(), line("", "512,511", "Command,Command", false, false, "ACCEPTED"));
        rig.sender.linkUp = true;
        rig.queue.stop();
        const auto stopped = rig.queue.sendNow(restore, OutboundKind::Command);
        QVERIFY(!stopped);
        QVERIFY(stopped.error() == kgc::vehicle::outbound::make(OutboundError::NoLink));
        QCOMPARE(rig.state(), line("", "512,511", "Command,Command", false, false, "ACCEPTED"));
    }
};
QTEST_GUILESS_MAIN(StepRunnerYieldingTest)
#include "test_T22_step_runner_yielding.moc"
