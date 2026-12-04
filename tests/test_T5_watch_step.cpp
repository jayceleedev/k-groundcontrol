// [0.8.0 T5] specs/features/0.8.0-addon-code.md
#include "Constants.h"
#include "WatchStep.h"
#include <QtTest>
using namespace kgc::addon;
using Phase = WatchState::Phase;
using Action = WatchAction;
namespace {
// 손으로 쓴 사건 열의 한 걸음이에요. 같은 묶음(점 앞 이름)의 앞 걸음을 이어 받아요.
struct StepRow {
    const char* id;
    qint64 now; qint64 pulse; int candidates;
    Action action; Phase phase; int candidate; int clear; qint64 probeAt; qint64 pulseAtProbe;
};
const std::vector<StepRow> kSteps{
    {"w1.1", 50, 0, 2, Action::None, Phase::Watching, -1, -1, 0, 0},
    {"w1.2", 4000, 0, 2, Action::None, Phase::Watching, -1, -1, 0, 0},
    {"w1.3", 9000, 0, 2, Action::None, Phase::Watching, -1, -1, 0, 0},
    {"w2.1", 3200, 100, 0, Action::None, Phase::Watching, -1, -1, 0, 0},
    {"w2.2", 3225, 100, 0, Action::None, Phase::Watching, -1, -1, 0, 0},
    {"w3.1", 3100, 100, 2, Action::None, Phase::Watching, -1, -1, 0, 0},
    {"w3.2", 3101, 100, 2, Action::Interrupt, Phase::Probing, 0, -1, 3101, 100},
    {"w4.1", 3101, 100, 2, Action::Interrupt, Phase::Probing, 0, -1, 3101, 100},
    {"w4.2", 3125, 100, 2, Action::None, Phase::Probing, -1, -1, 3101, 100},
    {"w4.3", 3150, 3110, 2, Action::Blame, Phase::Waiting, 0, -1, 3101, 100},
    {"w4.4", 3175, 3200, 2, Action::None, Phase::Watching, -1, -1, 0, 0},
    {"w5.1", 3101, 100, 2, Action::Interrupt, Phase::Probing, 0, -1, 3101, 100},
    {"w5.2", 3276, 100, 2, Action::Interrupt, Phase::Probing, 1, 0, 3276, 100},
    {"w5.3", 3300, 3280, 2, Action::Blame, Phase::Waiting, 1, -1, 3276, 100},
    {"w5.4", 3325, 3300, 2, Action::None, Phase::Watching, -1, -1, 0, 0},
    {"w6.1", 3101, 100, 2, Action::Interrupt, Phase::Probing, 0, -1, 3101, 100},
    {"w6.2", 3276, 100, 2, Action::Interrupt, Phase::Probing, 1, 0, 3276, 100},
    {"w6.3", 3451, 100, 2, Action::GiveUp, Phase::Waiting, 1, 1, 3276, 100},
    {"w6.4", 5000, 100, 2, Action::None, Phase::Waiting, -1, -1, 3276, 100},
    {"w6.5", 5025, 5010, 2, Action::None, Phase::Watching, -1, -1, 0, 0},
    {"w7.1", 3101, 100, 2, Action::Interrupt, Phase::Probing, 0, -1, 3101, 100},
    {"w7.2", 3200, 3180, 2, Action::Clear, Phase::Waiting, 0, 0, 3101, 100},
    {"w7.3", 3225, 3200, 2, Action::None, Phase::Watching, -1, -1, 0, 0},
    {"w8.1", 3101, 100, 2, Action::Interrupt, Phase::Probing, 0, -1, 3101, 100},
    {"w8.2", 3125, 3100, 2, Action::Clear, Phase::Waiting, 0, 0, 3101, 100},
    {"w9.1", 3101, 100, 1, Action::Interrupt, Phase::Probing, 0, -1, 3101, 100},
    {"w9.2", 3150, 3151, 1, Action::Blame, Phase::Waiting, 0, -1, 3101, 100},
    {"w9.3", 3175, 3200, 1, Action::None, Phase::Watching, -1, -1, 0, 0},
    {"w9.4", 3300, 3300, 1, Action::None, Phase::Watching, -1, -1, 0, 0},
    {"w9.5", 6301, 3300, 1, Action::Interrupt, Phase::Probing, 0, -1, 6301, 3300},
    {"w10.1", 3101, 100, 2, Action::Interrupt, Phase::Probing, 0, -1, 3101, 100},
    {"w10.2", 3251, 100, 2, Action::None, Phase::Probing, -1, -1, 3101, 100},
    {"w10.3", 3252, 100, 2, Action::Interrupt, Phase::Probing, 1, 0, 3252, 100},
};
QByteArray groupOf(const char* id) { return QByteArray(id).split('.').first(); }

const char* actionName(Action action)
{
    switch (action) {
    case Action::None: return "None";
    case Action::Interrupt: return "Interrupt";
    case Action::Clear: return "Clear";
    case Action::Blame: return "Blame";
    case Action::GiveUp: return "GiveUp";
    }
    return "?";
}

// 흉내 한 번의 결과예요: 행동이 있거나 단계가 바뀐 걸음의 글과, 판정(탓함·탓하지 못함)의 ms예요.
struct SimResult { QStringList events; qint64 blamedMs = -1; qint64 unattributedMs = -1; };

// §10.5.2의 고리를 그대로 짜요. culprit −1은 범인 없음(앱이 selfEndAt에 스스로 끝남)이에요.
SimResult simulate(qint64 stallFrom, int culprit, qint64 selfEndAt, int candidates)
{
    SimResult out;
    WatchState state;
    qint64 pulse = 0;
    int cut = -1;
    qint64 cutAt = -1;
    for (qint64 t = 0; t <= 12000; t += kWatchTick.count()) {
        const bool culpritCut = culprit >= 0 && cut == culprit && t > cutAt;
        const bool stalled = t >= stallFrom && (culprit >= 0 ? !culpritCut : t < selfEndAt);
        if (!stalled) {
            if (t > 0 && t % kWatchPulse.count() == 0) pulse = t;
            if (culpritCut && pulse < cutAt) pulse = cutAt + 1;
            if (culprit < 0 && t >= selfEndAt && pulse < selfEndAt) pulse = selfEndAt;
        }
        const auto result = watchStep(state, t, pulse, candidates);
        if (result.action == Action::Interrupt) {
            cut = result.candidate;
            cutAt = t;
        } else if (result.action == Action::Clear || result.action == Action::GiveUp) {
            cut = -1;
        }
        if (result.action != Action::None || result.next.phase != state.phase) {
            QString text = QStringLiteral("%1, %2 -> ").arg(t).arg(pulse);
            if (result.action == Action::None) text += QStringLiteral("Watching");
            else text += QStringLiteral("%1 %2").arg(actionName(result.action)).arg(result.candidate);
            if (result.clear >= 0) text += QStringLiteral(" [%1]").arg(result.clear);
            out.events << text;
        }
        if (result.action == Action::GiveUp) out.unattributedMs = t - state.pulseAtProbeMs;
        if (result.action == Action::Blame) {
            out.blamedMs = t - state.pulseAtProbeMs;
            break;
        }
        state = result.next;
    }
    return out;
}

// 바쁨 흉내: 처음 3 s는 한가하고, 그 뒤 period마다 앞 busy ms 동안 맥박이 없어요(바쁨이 끝나면 곧바로 맥박).
// 감시 틱은 시작 25 ms 뒤부터라 400번째 틱이 꼭 10 s예요. readings에는 10 s마다의 값을, guiBusy에는 "시각:비율"을 모아요.
// guiBusy 칸은 §4.7의 감시 규칙(50 %보다 크고 앞 보고에서 60 s)을 이 측정기의 틱마다 값에 대어 본 것이에요: 그 규칙을 가진
// Watchdog은 스레드와 Scheduler를 쓰는 클래스라 순수 함수만 두는 tests/에 들 수 없어요.
void busyReadings(qint64 period, qint64 busy, qint64 end, QList<int>* readings, QStringList* guiBusy)
{
    BusyMeter meter;
    qint64 pulse = 0;
    qint64 lastLog = -1;
    bool wasBusy = false;
    for (qint64 t = kWatchTick.count(); t <= end; t += kWatchTick.count()) {
        const bool isBusy = t >= period && (t - period) % period < busy;
        if (!isBusy && (wasBusy || t % kWatchPulse.count() == 0)) pulse = t;
        wasBusy = isBusy;
        const int share = meter.tick(t - pulse > kGuiLateAge.count());
        if (share > kGuiBusyShare && (lastLog < 0 || t - lastLog >= kGuiBusyLogPeriod.count())) {
            lastLog = t;
            *guiBusy << QStringLiteral("%1:%2").arg(t).arg(share);
        }
        if (t % 10000 == 0) *readings << share;
    }
}
}
class WatchStepTest : public QObject {
    Q_OBJECT
private slots:
    void test_T5_steps_data();
    void test_T5_steps();
    void test_T5_simulation_data();
    void test_T5_simulation();
    void test_T5_busy_meter_data();
    void test_T5_busy_meter();
    void test_T5_busy_meter_before_full();
    void test_T5_probe_order_data();
    void test_T5_probe_order();
};

void WatchStepTest::test_T5_steps_data()
{
    QTest::addColumn<int>("index");
    for (int i = 0; i < static_cast<int>(kSteps.size()); ++i) QTest::newRow(kSteps[i].id) << i;
}

/** T5: 감시 단계 W1~W7 — 같은 묶음의 앞 걸음을 차례로 지난 뒤 이 걸음의 행동·다음 단계·대상·먼저 풀 후보·
 *  다음 probeAt·pulseAtProbe가 w1.1~w10.3과 같아요. */
void WatchStepTest::test_T5_steps()
{
    QFETCH(int, index);
    WatchState state;
    for (int i = 0; i < index; ++i)
        if (groupOf(kSteps[i].id) == groupOf(kSteps[index].id))
            state = watchStep(state, kSteps[i].now, kSteps[i].pulse, kSteps[i].candidates).next;
    const StepRow& row = kSteps[index];
    const auto result = watchStep(state, row.now, row.pulse, row.candidates);
    QCOMPARE(result.action, row.action);
    QCOMPARE(result.next.phase, row.phase);
    QCOMPARE(result.candidate, row.candidate);
    QCOMPARE(result.clear, row.clear);
    QCOMPARE(result.next.probeAtMs, row.probeAt);
    QCOMPARE(result.next.pulseAtProbeMs, row.pulseAtProbe);
    if (row.phase == Phase::Watching) QCOMPARE(result.next.candidate, -1);
}

void WatchStepTest::test_T5_simulation_data()
{
    QTest::addColumn<qint64>("stallFrom");
    QTest::addColumn<int>("culprit");
    QTest::addColumn<qint64>("selfEndAt");
    QTest::addColumn<int>("candidates");
    QTest::addColumn<QStringList>("events");
    QTest::addColumn<qint64>("blamed");
    QTest::addColumn<qint64>("unattributed");
    const qint64 never = 1000000;
    QTest::newRow("s1") << qint64(1000) << 1 << never << 2
                        << QStringList{"3925, 900 -> Interrupt 0", "4100, 900 -> Interrupt 1 [0]", "4125, 4101 -> Blame 1"}
                        << qint64(3225) << qint64(-1);
    QTest::newRow("s2") << qint64(1000) << -1 << qint64(4600) << 2
                        << QStringList{"3925, 900 -> Interrupt 0", "4100, 900 -> Interrupt 1 [0]", "4275, 900 -> GiveUp 1 [1]",
                                       "4600, 4600 -> Watching"}
                        << qint64(-1) << qint64(3375);
    QTest::newRow("s3") << qint64(1000) << -1 << qint64(3500) << 2 << QStringList{} << qint64(-1) << qint64(-1);
    QTest::newRow("s4") << qint64(1000) << -1 << qint64(4045) << 2
                        << QStringList{"3925, 900 -> Interrupt 0", "4050, 4045 -> Clear 0 [0]", "4075, 4045 -> Watching"}
                        << qint64(-1) << qint64(-1);
    QTest::newRow("s4b") << qint64(1000) << -1 << qint64(3945) << 2
                         << QStringList{"3925, 900 -> Interrupt 0", "3950, 3945 -> Blame 0"} << qint64(3050) << qint64(-1);
    QTest::newRow("s5") << qint64(1000) << 0 << never << 3
                        << QStringList{"3925, 900 -> Interrupt 0", "3950, 3926 -> Blame 0"} << qint64(3050) << qint64(-1);
    QTest::newRow("s6") << qint64(1000) << 2 << never << 3
                        << QStringList{"3925, 900 -> Interrupt 0", "4100, 900 -> Interrupt 1 [0]", "4275, 900 -> Interrupt 2 [1]",
                                       "4300, 4300 -> Blame 2"}
                        << qint64(3400) << qint64(-1);
}

/** T5: 25 ms 틱·100 ms 맥박의 흉내에서 범인을 끊으면 맥박이 돌아와 탓하고, 아무도 아니면 GiveUp 뒤 탓하지 못한 멈춤으로 남으며,
 *  판정 ms(now − pulseAtProbe)가 s1~s6과 같아요(s4b는 기능 스펙 한계 2의 잘못 탓함). */
void WatchStepTest::test_T5_simulation()
{
    QFETCH(qint64, stallFrom);
    QFETCH(int, culprit);
    QFETCH(qint64, selfEndAt);
    QFETCH(int, candidates);
    QFETCH(QStringList, events);
    QFETCH(qint64, blamed);
    QFETCH(qint64, unattributed);
    const auto result = simulate(stallFrom, culprit, selfEndAt, candidates);
    QCOMPARE(result.events, events);
    QCOMPARE(result.blamedMs, blamed);
    QCOMPARE(result.unattributedMs, unattributed);
}

void WatchStepTest::test_T5_busy_meter_data()
{
    QTest::addColumn<qint64>("period");
    QTest::addColumn<qint64>("busy");
    QTest::addColumn<qint64>("end");
    QTest::addColumn<QList<int>>("readings");
    QTest::addColumn<QStringList>("guiBusy");
    QTest::newRow("b1") << qint64(3000) << qint64(2800) << qint64(60000) << QList<int>{62, 90, 88, 89, 90, 88}
                        << QStringList{"10000:62"};
    QTest::newRow("b2") << qint64(3000) << qint64(500) << qint64(30000) << QList<int>{11, 11, 11} << QStringList{};
}

/** T5: BusyMeter는 지난 10 s(400틱)의 늦은 틱 비율이에요: 3 s마다 2.8 s 바쁘면 10 s마다 62·90·88·89·90·88 %이고 guiBusy는
 *  10 s에 한 번(62) 뒤 60 s 동안 다시 없고(b1), 3 s마다 0.5 s면 11 %씩이고 guiBusy가 없어요(b2). */
void WatchStepTest::test_T5_busy_meter()
{
    QFETCH(qint64, period);
    QFETCH(qint64, busy);
    QFETCH(qint64, end);
    QFETCH(QList<int>, readings);
    QFETCH(QStringList, guiBusy);
    QList<int> gotReadings;
    QStringList gotGuiBusy;
    busyReadings(period, busy, end, &gotReadings, &gotGuiBusy);
    QCOMPARE(gotReadings, readings);
    QCOMPARE(gotGuiBusy, guiBusy);
}

/** T5: 창이 400틱에 못 미친 동안(첫 10 s 전)은 −1이에요. */
void WatchStepTest::test_T5_busy_meter_before_full()
{
    BusyMeter meter;
    for (int i = 1; i < 400; ++i) QCOMPARE(meter.tick(true), -1);
    QCOMPARE(meter.tick(true), 100);
}

void WatchStepTest::test_T5_probe_order_data()
{
    QTest::addColumn<std::vector<qint64>>("touch");
    QTest::addColumn<int>("marked");
    QTest::addColumn<std::vector<int>>("order");
    QTest::newRow("o1") << std::vector<qint64>{100, 300, 200} << -1 << std::vector<int>{1, 2, 0};
    QTest::newRow("o2") << std::vector<qint64>{100, 300, 200} << 0 << std::vector<int>{0, 1, 2};
    QTest::newRow("o3") << std::vector<qint64>{100, 300, 200} << 2 << std::vector<int>{2, 1, 0};
    QTest::newRow("o4") << std::vector<qint64>{-1, -1, 50} << -1 << std::vector<int>{2, 0, 1};
    QTest::newRow("o5") << std::vector<qint64>{-1, -1, 50} << 1 << std::vector<int>{1, 2, 0};
    QTest::newRow("o6") << std::vector<qint64>{500, 500, 500} << -1 << std::vector<int>{0, 1, 2};
    QTest::newRow("o7") << std::vector<qint64>{500, 500, 500} << 2 << std::vector<int>{2, 0, 1};
    QTest::newRow("o8") << std::vector<qint64>{700} << -1 << std::vector<int>{0};
    QTest::newRow("o9") << std::vector<qint64>{700} << 0 << std::vector<int>{0};
    QTest::newRow("o10") << std::vector<qint64>{100, 300} << 5 << std::vector<int>{1, 0};
    QTest::newRow("o11") << std::vector<qint64>{} << -1 << std::vector<int>{};
}

/** T5: 끊는 차례는 표시한 엔진이 먼저, 그다음 늦게 부른 차례, 같은 시각은 add 차례이고 목록에 없는 표시는 버려요(o1~o11). */
void WatchStepTest::test_T5_probe_order()
{
    QFETCH(std::vector<qint64>, touch);
    QFETCH(int, marked);
    QFETCH(std::vector<int>, order);
    QVERIFY(probeOrder(touch, marked) == order);
}

QTEST_APPLESS_MAIN(WatchStepTest)
#include "test_T5_watch_step.moc"
