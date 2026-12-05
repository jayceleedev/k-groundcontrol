// [0.8.0 10.25] specs/features/0.8.0-addon-code.md
// [0.8.0 T25] specs/features/0.8.0-addon-code.md
#include "ModeGate.h"
#include "ParamGate.h"
#include <kgc/params/Errors.h>
#include <kgc/vehicle/command/Errors.h>
#include <QtTest>
using namespace kgc::addon;
using kgc::vehicle::safety::Decision;
namespace {
QVariantMap answer(const char* status, const char* reason)
{
    return {{"status", QString::fromLatin1(status)}, {"reason", QString::fromLatin1(reason)}};
}
}
class ModeParamGatesTest : public QObject {
    Q_OBJECT
private slots:
    void test_T25_mode_refusal_data();
    void test_T25_mode_refusal();
    void test_T25_mode_timeline();
    void test_T25_mode_status_data();
    void test_T25_mode_status();
    void test_T25_param_refusal_data();
    void test_T25_param_refusal();
    void test_T25_param_status_data();
    void test_T25_param_status();
};

void ModeParamGatesTest::test_T25_mode_refusal_data()
{
    QTest::addColumn<bool>("known");
    QTest::addColumn<bool>("choosable");
    QTest::addColumn<bool>("deny");
    QTest::addColumn<bool>("running");
    QTest::addColumn<qint64>("now");
    QTest::addColumn<qint64>("lastStart");
    QTest::addColumn<qint64>("appEnd");
    QTest::addColumn<bool>("held");
    QTest::addColumn<QString>("reason");
    const QList<std::tuple<bool, bool, bool, bool, qint64, qint64, qint64, bool, const char*>> rows{
        {false, true, false, false, 0, -1, -1, false, "mode unknown"}, {true, false, false, false, 0, -1, -1, false, "mode needs landed vehicle"},
        {true, true, true, false, 0, -1, -1, false, "armed"}, {true, true, false, true, 0, -1, -1, false, "busy"},
        {true, true, false, false, 1999, 0, -1, false, "rate limit"}, {true, true, false, false, 2000, 0, -1, false, ""},
        {true, true, false, false, 0, -1, -1, false, ""}, {true, false, false, true, 0, 0, -1, false, "mode needs landed vehicle"},
        {true, true, false, false, 30999, -1, 1000, false, "app action"}, {true, true, false, false, 31000, -1, 1000, false, ""},
        {true, true, false, false, 90000, -1, 1000, true, "app action"}, {true, true, false, true, 2000, -1, 1000, false, "busy"},
        {true, true, false, false, 5000, 4000, 1000, false, "app action"}, {true, true, false, false, 35000, 34000, 1000, false, "rate limit"},
        // M1.15: 시동 Deny와 도는 실행이 함께면 5.5-2의 차례("check(FlyAction, …)가 Allow가 아님 → armed; steps()->running() → busy")로 armed예요.
        {true, true, true, true, 0, -1, -1, false, "armed"}};
    int number = 0;
    for (const auto& [known, choosable, deny, running, now, lastStart, appEnd, held, reason] : rows) {
        QTest::addRow("M1.%d", ++number) << known << choosable << deny << running << now << lastStart << appEnd << held
                                         << QString::fromLatin1(reason);
    }
}

/** T25 M1: modeRefusal이 이름 → 스틱 모드는 땅에서만 → 시동 → 다른 실행 → 앱 실행 뒤 30초·RTL·착륙 모드 → 2초 한도 차례로 거절해요. */
void ModeParamGatesTest::test_T25_mode_refusal()
{
    QFETCH(bool, known);
    QFETCH(bool, choosable);
    QFETCH(bool, deny);
    QFETCH(bool, running);
    QFETCH(qint64, now);
    QFETCH(qint64, lastStart);
    QFETCH(qint64, appEnd);
    QFETCH(bool, held);
    QFETCH(QString, reason);
    ModeCheck check;
    check.known = known;
    check.choosable = choosable;
    check.decision = deny ? Decision::Deny : Decision::Allow;
    check.running = running;
    check.nowMs = now;
    check.lastStartMs = lastStart;
    check.appEndMs = appEnd;
    check.appModeHeld = held;
    QCOMPARE(modeRefusal(check), reason);
}

/** T25 M2: ArduPlane 쿼드플레인(C = {11, 20, 21}) 한 플러그인의 시간 순을 한 게이트의 판정으로 따라가요 — 기체가 스스로 QRTL로 넘어가도
 * 막고, 조종사가 C 밖(LOITER 12)으로 바꾸면 풀리고, 앱의 상단바 모드 실행 뒤에는 30초만 막아요. */
void ModeParamGatesTest::test_T25_mode_timeline()
{
    const QList<std::uint32_t> confirm{11, 20, 21};
    bool running = false;
    qint64 lastStart = -1;
    qint64 appEnd = -1;
    int appMode = -1;
    int mode = 0;
    const auto ask = [&](qint64 now, const QString& expected) {
        ModeCheck check;
        check.known = true;
        check.choosable = true;
        check.running = running;
        check.nowMs = now;
        check.lastStartMs = lastStart;
        check.appEndMs = appEnd;
        check.appModeHeld = appMode >= 0 && confirm.contains(std::uint32_t(appMode)) && confirm.contains(std::uint32_t(mode));
        const QString reason = modeRefusal(check);
        QVERIFY2(reason == expected, qPrintable(QStringLiteral("%1 ms: %2 / %3").arg(now).arg(reason, expected)));
        if (reason.isEmpty()) {
            lastStart = now;
            running = true;
        }
    };
    ask(0, "");                 // LOITER 시작
    ask(300, "busy");           // GUIDED
    running = false;            // 900 accepted, 모드 LOITER
    mode = 12;
    ask(1500, "rate limit");    // GUIDED
    ask(2100, "");              // GUIDED 시작
    running = true;             // 2200 앱 RTL 시작: 플러그인 cancelled/app action
    ask(2400, "busy");          // LOITER(앱 실행 중)
    running = false;            // 2600 앱 실행 끝, 모드 RTL(11)
    appEnd = 2600;
    appMode = 11;
    mode = 11;
    mode = 21;                  // 2700 기체가 스스로 QRTL
    ask(4200, "app action");
    ask(40000, "app action");   // 아직 QRTL
    mode = 12;                  // 41000 조종사가 LOITER
    ask(41500, "");             // GUIDED 시작
    running = true;             // 43000 앱의 상단바 모드 실행 시작: 플러그인 cancelled/app action
    running = false;            // 43400 앱 실행 끝, 모드 GUIDED(15)
    appEnd = 43400;
    appMode = 15;
    mode = 15;
    ask(73399, "app action");
    ask(73400, "");
}

void ModeParamGatesTest::test_T25_mode_status_data()
{
    using kgc::vehicle::command::StepError;
    QTest::addColumn<int>("error");   // 0 = 성공
    QTest::addColumn<QString>("vehicleReason");
    QTest::addColumn<QVariantMap>("expected");
    const char* throttle = "Throttle too high";
    QTest::newRow("success") << 0 << throttle << answer("accepted", "");
    for (StepError error : {StepError::Denied, StepError::TemporarilyRejected}) {
        QTest::addRow("denied_%d", int(error)) << int(error) << throttle << answer("denied", throttle);
        QTest::addRow("denied_empty_%d", int(error)) << int(error) << "" << answer("denied", "");
    }
    for (StepError error : {StepError::Unsupported, StepError::Failed, StepError::ModeNotChanged, StepError::ArmNotChanged}) {
        QTest::addRow("failed_%d", int(error)) << int(error) << throttle << answer("failed", throttle);
        QTest::addRow("failed_empty_%d", int(error)) << int(error) << "" << answer("failed", "");
    }
    QTest::newRow("NoAck") << int(StepError::NoAck) << throttle << answer("timedOut", throttle);
    QTest::newRow("NoAck_empty") << int(StepError::NoAck) << "" << answer("timedOut", "");
    QTest::newRow("NoLink") << int(StepError::NoLink) << throttle << answer("failed", "no link");
    QTest::newRow("Gone") << int(StepError::Gone) << throttle << answer("failed", "vehicle gone");
    QTest::newRow("Preempted") << int(StepError::Preempted) << throttle << answer("cancelled", "app action");
}

/** T25 M3: modeStatus가 StepRunner의 끝을 {status, reason}으로 옮기고, 앞의 일곱은 기체가 준 글을 reason으로 넘겨요. */
void ModeParamGatesTest::test_T25_mode_status()
{
    QFETCH(int, error);
    QFETCH(QString, vehicleReason);
    QFETCH(QVariantMap, expected);
    kgc::app::errors::Result<void> result;
    if (error != 0) result = std::unexpected(kgc::vehicle::command::make(static_cast<kgc::vehicle::command::StepError>(error)));
    QCOMPARE(modeStatus(result, vehicleReason), expected);
}

void ModeParamGatesTest::test_T25_param_refusal_data()
{
    QTest::addColumn<bool>("known");
    QTest::addColumn<bool>("readOnly");
    QTest::addColumn<bool>("armed");
    QTest::addColumn<bool>("panelBusy");
    QTest::addColumn<bool>("pending");
    QTest::addColumn<qint64>("now");
    QTest::addColumn<QList<qint64>>("starts");
    QTest::addColumn<QString>("reason");
    const QList<std::tuple<bool, bool, bool, bool, bool, qint64, QList<qint64>, const char*>> rows{
        {false, false, false, false, false, 0, {}, "parameter unknown"}, {true, true, false, false, false, 0, {}, "read-only parameter"},
        {true, false, true, false, false, 0, {}, "armed"}, {true, false, false, true, false, 0, {}, "busy"},
        {true, false, false, false, true, 0, {}, "busy"}, {true, false, false, false, false, 1000, {0, 500}, ""},
        {true, false, false, false, false, 1499, {500, 1000}, "rate limit"}, {true, false, false, false, false, 1500, {500, 1000}, ""},
        {true, false, false, false, false, 900, {0}, ""}, {true, false, false, false, false, 0, {}, ""},
        // P1.11·P1.12: 까닭 둘이 함께면 5.7-4의 차례("이름을 모름 → 읽기 전용 → … Allow가 아님 → armed; 패널의 작업 … → busy")로 앞의 것이에요.
        {false, true, false, false, false, 0, {}, "parameter unknown"}, {true, false, true, true, true, 0, {}, "armed"}};
    int number = 0;
    for (const auto& [known, readOnly, armed, panelBusy, pending, now, starts, reason] : rows) {
        QTest::addRow("P1.%d", ++number) << known << readOnly << armed << panelBusy << pending << now << starts
                                         << QString::fromLatin1(reason);
    }
}

/** T25 P1: paramRefusal이 이름 → 읽기 전용 → 시동(ParamSingle이 Allow가 아니면, 시동 중 AllowWithWarning) → 패널 작업·바꿀 값 → 1초에 둘
 * 차례로 거절해요. */
void ModeParamGatesTest::test_T25_param_refusal()
{
    QFETCH(bool, known);
    QFETCH(bool, readOnly);
    QFETCH(bool, armed);
    QFETCH(bool, panelBusy);
    QFETCH(bool, pending);
    QFETCH(qint64, now);
    QFETCH(QList<qint64>, starts);
    QFETCH(QString, reason);
    ParamCheck check;
    check.known = known;
    check.readOnly = readOnly;
    check.decision = armed ? Decision::AllowWithWarning : Decision::Allow;
    check.panelBusy = panelBusy;
    check.pending = pending;
    check.nowMs = now;
    check.recentStartsMs = starts;
    QCOMPARE(paramRefusal(check), reason);
}

void ModeParamGatesTest::test_T25_param_status_data()
{
    using kgc::params::ParamError;
    QTest::addColumn<int>("error");   // 0 = 성공
    QTest::addColumn<QVariantMap>("expected");
    QTest::newRow("success") << 0 << answer("accepted", "");
    QTest::newRow("Busy") << int(ParamError::Busy) << answer("refused", "busy");
    QTest::newRow("NotFound") << int(ParamError::NotFound) << answer("refused", "parameter unknown");
    QTest::newRow("ReadOnly") << int(ParamError::ReadOnly) << answer("refused", "read-only parameter");
    for (ParamError error : {ParamError::NotANumber, ParamError::NotInteger, ParamError::TypeLimit})
        QTest::addRow("bad_%d", int(error)) << int(error) << answer("refused", "bad parameter");
    QTest::newRow("Armed") << int(ParamError::Armed) << answer("refused", "armed");
    QTest::newRow("Timeout") << int(ParamError::Timeout) << answer("timedOut", "");
    QTest::newRow("Incomplete") << int(ParamError::Incomplete) << answer("failed", "");
}

/** T25 P2: paramStatus가 writeSingle의 끝을 {status, reason}으로 옮겨요(거절은 refused, 시간 넘김은 timedOut, 그 밖은 failed). */
void ModeParamGatesTest::test_T25_param_status()
{
    QFETCH(int, error);
    QFETCH(QVariantMap, expected);
    kgc::app::errors::Result<void> result;
    if (error != 0) result = std::unexpected(kgc::params::make(static_cast<kgc::params::ParamError>(error)));
    QCOMPARE(paramStatus(result), expected);
}

QTEST_APPLESS_MAIN(ModeParamGatesTest)
#include "test_T25_mode_param_gates.moc"
