// [0.8.0 10.6.1] specs/features/0.8.0-addon-code.md
// [0.8.0 T6] specs/features/0.8.0-addon-code.md
#include "Coalescer.h"
#include "ConsoleTap.h"
#include "ProblemLimiter.h"
#include "ProblemLog.h"
#include <QTemporaryDir>
#include <QtTest>
#include <map>
using namespace kgc::addon;
namespace {
const DeliveryKey kKey{74, 1, 1};
const QDateTime kBase = QDateTime::fromString(QStringLiteral("2026-12-03T14:05:11+09:00"), Qt::ISODate);
// 새 Coalescer에 들어옴과 틱을 때 차례로 돌려(같은 때면 들어옴 먼저) 전한 때를 "0a"·"175t" 꼴로 모아요.
QStringList deliveries(const QList<qint64>& arrivals, const QList<qint64>& ticks, QList<QList<DeliveryKey>>* pendingAfter = nullptr)
{
    Coalescer coalescer;
    std::multimap<std::pair<qint64, int>, char> events;
    for (qint64 t : arrivals) events.insert({{t, 0}, 'a'});
    for (qint64 t : ticks) events.insert({{t, 1}, 't'});
    QStringList sent;
    for (const auto& [when, kind] : events) {
        const qint64 t = when.first;
        if (kind == 'a') coalescer.offer(kKey, t);
        if (coalescer.due(kKey, t)) {
            coalescer.take(kKey, t);
            sent << QStringLiteral("%1%2").arg(t).arg(QChar(kind));
        }
        if (pendingAfter) pendingAfter->append(coalescer.pending());
    }
    return sent;
}
QList<qint64> range(qint64 from, qint64 to, qint64 step)
{
    QList<qint64> values;
    for (qint64 t = from; t <= to; t += step) values << t;
    return values;
}
ProblemKey keyN(int n) { return {QStringLiteral("runtime"), QStringLiteral("main.qml"), n, QStringLiteral("TypeError: x")}; }
qint64 at(qint64 t) { return kBase.toMSecsSinceEpoch() + t; }
// 열쇠 n을 t에 넣고 결과 숫자(0 New, 1 Merged, 2 Suppressed)를 붙여요.
void admitInto(ProblemLimiter& limiter, int n, qint64 t, QStringList* results)
{
    const Admit admit = limiter.admit(keyN(n), at(t));
    if (results) *results << QString::number(static_cast<int>(admit));
}
// 표의 "목록" 꼴이에요: kind:line×count, *는 sinceLoad, P는 줄어들어도 맨 앞에 남은 load 줄, 여섯보다 많으면 가운데를 줄여요.
QString listText(const QList<Problem>& list)
{
    QStringList items;
    for (int i = 0; i < list.size(); ++i) {
        const Problem& p = list.at(i);
        QString item = QStringLiteral("%1:%2×%3").arg(p.kind).arg(p.line).arg(p.count);
        if (p.sinceLoad) item += '*';
        if (p.kind == QLatin1String("load") && i == 0 && list.size() == 200) item += 'P';
        items << item;
    }
    if (items.size() > 6) items = items.mid(0, 3) + QStringList{QStringLiteral("…(%1)…").arg(items.size() - 6)} + items.mid(items.size() - 3);
    return items.join(' ');
}
Problem problem(const QString& kind, int line, qint64 t)
{
    Problem p;
    p.time = p.lastTime = QDateTime::fromMSecsSinceEpoch(at(t), kBase.timeZone());
    p.version = QStringLiteral("1.2.0");
    p.app = QStringLiteral("0.8.0");
    p.file = QStringLiteral("main.qml");
    p.line = line;
    p.kind = kind;
    p.text = QStringLiteral("TypeError: x");
    return p;
}
}
class CoalescerTest : public QObject {
    Q_OBJECT
private slots:
    void test_T6_coalescer_data();
    void test_T6_coalescer();
    void test_T6_coalescer_pending();
    void test_T6_admit_every_data();
    void test_T6_admit_every();
    void test_T6_problem_limiter_data();
    void test_T6_problem_limiter();
    void test_T6_problem_log_data();
    void test_T6_problem_log();
    void test_T6_plugin_of_file_data();
    void test_T6_plugin_of_file();
    void test_T6_line_limiter_data();
    void test_T6_line_limiter();
    void test_T6_console_runs_data();
    void test_T6_console_runs();
};

void CoalescerTest::test_T6_coalescer_data()
{
    QTest::addColumn<QList<qint64>>("arrivals");
    QTest::addColumn<QList<qint64>>("ticks");
    QTest::addColumn<QStringList>("sent");
    const auto ticks = range(25, 525, 50);
    QTest::newRow("Q1a") << range(0, 500, 100) << ticks << QStringList{"0a", "100a", "200a", "300a", "400a", "500a"};
    QTest::newRow("Q1b") << range(0, 500, 20) << ticks
                         << QStringList{"0a", "60a", "120a", "175t", "225t", "275t", "325t", "375t", "425t", "475t", "525t"};
    QTest::newRow("Q1c") << range(0, 500, 20) << QList<qint64>{25, 72, 120, 167, 215, 262, 310, 357, 405, 452, 500}
                         << QStringList{"0a", "60a", "120a", "180a", "240a", "300a", "357t", "420a", "480a"};
    QTest::newRow("Q1d") << range(0, 4, 1) << range(25, 225, 50) << QStringList{"0a", "75t"};
}

/** T6: 같은 열쇠는 50 ms에 한 번만 전하고, 그 사이에 온 값은 다음 틱이나 다음 들어옴에서 마지막 값으로 전해요(Q1a~Q1d). */
void CoalescerTest::test_T6_coalescer()
{
    QFETCH(QList<qint64>, arrivals);
    QFETCH(QList<qint64>, ticks);
    QFETCH(QStringList, sent);
    QCOMPARE(deliveries(arrivals, ticks), sent);
}

/** T6: pending()은 기다리는 열쇠를 처음 offer한 차례로 줘요: Q1d를 따라 0a 뒤 [], 1a~4a·25t 뒤 [K], 75t 뒤 []이고
 *  {74,1,1}을 0에, {30,1,1}을 1에 넣으면 그 차례예요. */
void CoalescerTest::test_T6_coalescer_pending()
{
    QList<QList<DeliveryKey>> after;
    deliveries(range(0, 4, 1), range(25, 225, 50), &after);
    QCOMPARE(after.mid(0, 7), (QList<QList<DeliveryKey>>{{}, {kKey}, {kKey}, {kKey}, {kKey}, {kKey}, {}}));
    Coalescer two;
    two.offer({74, 1, 1}, 0);
    two.offer({30, 1, 1}, 1);
    QCOMPARE(two.pending(), (QList<DeliveryKey>{{74, 1, 1}, {30, 1, 1}}));
}

void CoalescerTest::test_T6_admit_every_data()
{
    QTest::addColumn<QList<QList<qint64>>>("runs");
    QTest::addColumn<QStringList>("bits");
    QTest::addColumn<QList<int>>("admitted");
    QTest::addColumn<QList<int>>("dropped");
    QTest::addColumn<int>("coalesced");
    QTest::newRow("Q2") << QList<QList<qint64>>{range(0, 69, 1), range(100, 400, 10)}
                        << QStringList{"1111111111111111111111111111111111111111111111111111000000001000000000", "1110101010101010101010101010101"}
                        << QList<int>{53, -1} << QList<int>{17, 31} << -1;
    QTest::newRow("Q3") << QList<QList<qint64>>{range(0, 9995, 5)} << QStringList{""} << QList<int>{549} << QList<int>{1451} << 200;
    QTest::newRow("cap") << QList<QList<qint64>>{{0}, QList<qint64>(100, 5000)} << QStringList{"1", QString(50, '1') + QString(50, '0')} << QList<int>{1, 50} << QList<int>{0, 50} << -1;
    QTest::newRow("back") << QList<QList<qint64>>{QList<qint64>(50, 1000), {0, 0}} << QStringList{QString(50, '1'), "00"} << QList<int>{50, 0} << QList<int>{0, 2} << -1;
}

/** T6: every 몫은 초당 50개예요: 새 Coalescer에 runs를 이어 부르면 참·거짓의 열, 참 수와 dropped()가 Q2·Q3·cap(오래 쉬어도 몫은 50개까지)·back(시각이
 *  거꾸로 가면 차지 않음)과 같고(−1·빈 글은 벡터에 없는 칸) clearDropped 뒤 0이며, Q3을 every 없이 묶어 보내면(틱 25, 75, …, 9975) 200번 전해요. */
void CoalescerTest::test_T6_admit_every()
{
    QFETCH(QList<QList<qint64>>, runs);
    QFETCH(QStringList, bits);
    QFETCH(QList<int>, admitted);
    QFETCH(QList<int>, dropped);
    QFETCH(int, coalesced);
    Coalescer coalescer;
    for (int i = 0; i < runs.size(); ++i) {
        QString got;
        for (qint64 t : runs.at(i)) got += coalescer.admitEvery(t) ? '1' : '0';
        if (!bits.at(i).isEmpty()) QCOMPARE(got, bits.at(i));
        if (admitted.at(i) >= 0) QCOMPARE(got.count('1'), admitted.at(i));
        QCOMPARE(coalescer.dropped(), dropped.at(i));
    }
    coalescer.clearDropped();
    QCOMPARE(coalescer.dropped(), 0);
    if (coalesced >= 0) QCOMPARE(deliveries(runs.first(), range(25, 9975, 50)).size(), coalesced);
}

void CoalescerTest::test_T6_problem_limiter_data()
{
    QTest::addColumn<QString>("results");
    QTest::addColumn<int>("suppressed");
    QTest::newRow("E1") << "0 1 1" << 0;
    QTest::newRow("E2") << "0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 2 2" << 2;
    QTest::newRow("E3") << "1 2 2" << 4;
    QTest::newRow("E4") << "0" << 0;
    QTest::newRow("E5") << "0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 0 2 2" << 2;
    QTest::newRow("E6") << "0" << 0;
    QTest::newRow("E7") << "0 0" << 0;
}

/** T6: 같은 열쇠는 창을 세지 않고 합치고(Merged), 10 s 창에 New 20개 뒤로는 막고, 막은 것이 있으면 창이 resetWindow까지
 *  이어지며, 기억하는 열쇠는 200개예요(E1~E7; E3·E4는 E2에 이어서). */
void CoalescerTest::test_T6_problem_limiter()
{
    QFETCH(QString, results);
    QFETCH(int, suppressed);
    const QByteArray row = QTest::currentDataTag();
    ProblemLimiter limiter;
    QStringList out;
    if (row == "E1") {
        for (qint64 t : {0, 100, 200}) admitInto(limiter, 1, t, &out);
    } else if (row == "E2" || row == "E3" || row == "E4") {
        for (int n = 1; n <= 22; ++n) admitInto(limiter, n, n * 10, row == "E2" ? &out : nullptr);
        if (row != "E2") {
            admitInto(limiter, 5, 300, row == "E3" ? &out : nullptr);
            admitInto(limiter, 23, 10009, row == "E3" ? &out : nullptr);
            admitInto(limiter, 24, 10010, row == "E3" ? &out : nullptr);
        }
        if (row == "E4") {
            limiter.resetWindow(at(10010));
            admitInto(limiter, 25, 10011, &out);
        }
    } else if (row == "E5") {
        for (int n = 1; n <= 20; ++n) admitInto(limiter, n, 0, &out);
        admitInto(limiter, 21, 9999, &out);
        admitInto(limiter, 22, 10000, &out);
    } else if (row == "E6") {
        for (int n = 1; n <= 20; ++n) admitInto(limiter, n, 0, nullptr);
        admitInto(limiter, 21, 10000, &out);
    } else {
        for (int n = 1; n <= 201; ++n) admitInto(limiter, n, (n - 1) * 10000, nullptr);
        admitInto(limiter, 1, 201 * 10000, &out);
        admitInto(limiter, 2, 202 * 10000, &out);
    }
    QCOMPARE(out.join(' '), results);
    QCOMPARE(limiter.suppressed(), suppressed);
}

void CoalescerTest::test_T6_problem_log_data()
{
    QTest::addColumn<QString>("list");
    QTest::addColumn<int>("sinceLoad");
    QTest::newRow("E8") << "runtime:42×2* console:7×1*" << 2;
    QTest::newRow("E9") << "runtime:42×2 console:7×1 runtime:42×1*" << 1;
    QTest::newRow("E10") << "" << 0;
    QTest::newRow("E11") << "load:1×1*P runtime:106×1* runtime:107×1* …(194)… runtime:302×1* runtime:303×1* runtime:304×1*" << 200;
    QTest::newRow("E12") << "runtime:1×1* runtime:2×1* runtime:3×1* …(15)… runtime:19×1* runtime:20×1* runtime:0×1*" << 21;
    QTest::newRow("E13") << "runtime:1×1* runtime:2×1* runtime:3×1* …(16)… runtime:20×1* runtime:0×1* runtime:26×1*" << 22;
}

/** T6: ProblemLog는 같은 문제를 합쳐 세고, 새 불러오기 뒤의 같은 문제는 새 줄로 두며, 200개를 넘으면 고정한 첫 load 문제는 두고
 *  오래된 것부터 빼고, 막은 것이 있는 창이 끝나면 요약 한 줄을 남기고 새 창을 열어요(E8~E13; E9·E10은 E8에, E13은 E12에 이어서). */
void CoalescerTest::test_T6_problem_log()
{
    QFETCH(QString, list);
    QFETCH(int, sinceLoad);
    const QByteArray row = QTest::currentDataTag();
    QTemporaryDir dir;
    QVERIFY(dir.isValid());
    ProblemLog log(dir.path(), nullptr);
    const QString p = QStringLiteral("p");
    log.markLoaded(p);
    if (row == "E8" || row == "E9" || row == "E10") {
        log.add(p, problem("runtime", 42, 0));
        log.add(p, problem("runtime", 42, 100));
        log.add(p, problem("console", 7, 200));
        if (row != "E8") {
            log.markLoaded(p);
            log.add(p, problem("runtime", 42, 20000));
        }
        if (row == "E10") log.clear(p);
    } else if (row == "E11") {
        log.add(p, problem("load", 1, 0));
        for (int line = 100; line <= 304; ++line) log.add(p, problem("runtime", line, (line - 99) * 10000));
    } else {
        for (int line = 1; line <= 25; ++line) log.add(p, problem("runtime", line, line - 1));
        log.endWindow(p, QDateTime::fromMSecsSinceEpoch(at(10000), kBase.timeZone()));
        QCOMPARE(log.list(p).last().text, QStringLiteral("Problems suppressed: 5 in 10 s"));
        if (row == "E13") log.add(p, problem("runtime", 26, 10001));
    }
    QCOMPARE(listText(log.list(p)), list);
    QCOMPARE(log.sinceLoad(p), sinceLoad);
}

void CoalescerTest::test_T6_plugin_of_file_data()
{
    QTest::addColumn<bool>("windows");
    QTest::addColumn<QString>("file");
    QTest::addColumn<QString>("plugin");
    const QString l = QStringLiteral("/home/u/.local/share/K-GroundControl/plugins/");
    const QString w = QStringLiteral("C:/Users/u/AppData/Local/K-GroundControl/plugins/");
    QTest::newRow("c1") << false << "file://" + l + "glance/Panel.qml" << "glance";
    QTest::newRow("c2") << false << "file://" + l + "glance/sub/lib.js" << "glance";
    QTest::newRow("c3") << false << "file://" + l + "other/Panel.qml" << "other";
    QTest::newRow("c4") << false << "file://" + l + "glance-evil/Panel.qml" << "";
    QTest::newRow("c5") << false << "file://" + l + "Glance/Panel.qml" << "";
    QTest::newRow("c6") << false << "file://" + l + "glance/../other/Panel.qml" << "other";
    QTest::newRow("c7") << false << "file://" + l + "glance/%2e%2e/other/x.js" << "other";
    QTest::newRow("c8") << false << l + "glance/Panel.qml" << "glance";
    QTest::newRow("c9") << false << "qrc:/qt/qml/Kgc/Fly/FlyPanel.qml" << "";
    QTest::newRow("c10") << false << "qrc:/qt/qml/Kgc/Ui/components/Toast.qml" << "";
    QTest::newRow("c11") << false << "Panel.qml" << "";
    QTest::newRow("c12") << false << "" << "";
    QTest::newRow("c13") << true << "file:///" + w + "glance/Panel.qml" << "glance";
    QTest::newRow("c14") << true << "file:///c:/users/U/APPDATA/local/k-groundcontrol/plugins/GLANCE/Panel.qml" << "glance";
    QTest::newRow("c15") << true << R"(C:\Users\u\AppData\Local\K-GroundControl\plugins\glance\Panel.qml)" << "glance";
    QTest::newRow("c16") << true << "file:///" + w + "glance2/Panel.qml" << "";
}

/** T6: 콘솔 줄의 context.file은 file: 주소나 절대 경로일 때만 보고, 정리한 경로가 플러그인 폴더와 같거나 "폴더/"로 시작하면
 *  그 플러그인 것이에요(형제 머리·qrc·상대 이름은 아무 것도 아님, 윈도 꼴은 대소문자 무시; c1~c16). */
void CoalescerTest::test_T6_plugin_of_file()
{
    QFETCH(bool, windows);
    QFETCH(QString, file);
    QFETCH(QString, plugin);
    const QHash<QString, QString> onLinux{{QStringLiteral("/home/u/.local/share/K-GroundControl/plugins/glance"), "glance"},
                                       {QStringLiteral("/home/u/.local/share/K-GroundControl/plugins/other"), "other"}};
    const QHash<QString, QString> win{{QStringLiteral("C:/Users/u/AppData/Local/K-GroundControl/plugins/glance"), "glance"}};
    QCOMPARE(pluginOfFile(file, windows ? win : onLinux), plugin);
}

void CoalescerTest::test_T6_line_limiter_data()
{
    QTest::addColumn<int>("perWindow");
    QTest::addColumn<QStringList>("steps");
    QTest::addColumn<QStringList>("results");
    // 걸음: "t" 숫자는 take, "e" 숫자는 expire, "f"는 flush예요. 결과: W·D(+n)는 take, 수는 expire·flush가 돌려준 것이에요.
    const auto takes = [](qint64 from, qint64 to, qint64 step, QStringList* steps, QStringList* results, const QString& r) {
        for (qint64 t = from; t <= to; t += step) {
            *steps << QStringLiteral("t%1").arg(t);
            *results << r;
        }
    };
    QStringList s, r;
    takes(0, 19, 1, &s, &r, "W");
    takes(20, 24, 1, &s, &r, "D");
    QTest::newRow("l1") << 20 << s + QStringList{"t10000", "f"} << r + QStringList{"W(+5)", "0"};
    QTest::newRow("l2") << 2 << QStringList{"t0", "t9999", "t10000"} << QStringList{"W", "W", "W"};
    QTest::newRow("l3") << 2 << QStringList{"t0", "t1", "t2", "t3", "t15000", "f"} << QStringList{"W", "W", "D", "D", "W(+2)", "0"};
    QTest::newRow("l4") << 2 << QStringList{"t0", "t1", "t2", "f", "f"} << QStringList{"W", "W", "D", "1", "0"};
    QTest::newRow("l5") << 2 << QStringList{"t5000", "t5001", "t100", "t15000"} << QStringList{"W", "W", "D", "W(+1)"};
    s.clear(); r.clear();
    takes(0, 490, 10, &s, &r, "W");
    takes(500, 590, 10, &s, &r, "D");
    QTest::newRow("l6") << 50 << s + QStringList{"t10000", "t10001"} << r + QStringList{"W(+10)", "W"};
    s.clear(); r.clear();
    takes(0, 49, 1, &s, &r, "W");
    takes(50, 199, 1, &s, &r, "D");
    QTest::newRow("l7") << 50 << s + QStringList{"e9999", "e10000", "e10100", "t10150", "f"}
                        << r + QStringList{"0", "150", "0", "W", "0"};
    QTest::newRow("l8") << 2 << QStringList{"t0", "t1", "e10000", "t10001", "t10002", "t10003", "e20000", "e20001", "t20002"}
                        << QStringList{"W", "W", "0", "W", "W", "D", "0", "1", "W"};
    QTest::newRow("l9") << 2 << QStringList{"t0", "t1", "t2", "t12000", "e21999", "e22000", "t22001"}
                        << QStringList{"W", "W", "D", "W(+1)", "0", "0", "W"};
}

/** T6: LineLimiter는 고정 10 s 창마다 n줄을 쓰고, 앞 창에서 버린 수를 다음 창 첫 줄(또는 먼저 온 expire)에 한 번만 알리며,
 *  시간이 거꾸로 가면 같은 창이고 flush는 지금 창의 버린 수를 비워요(l1~l9). */
void CoalescerTest::test_T6_line_limiter()
{
    QFETCH(int, perWindow);
    QFETCH(QStringList, steps);
    QFETCH(QStringList, results);
    LineLimiter limiter(perWindow);
    QStringList out;
    for (const QString& step : steps) {
        const qint64 t = step.mid(1).toLongLong();
        if (step.startsWith('t')) {
            const auto taken = limiter.take(t);
            out << QString(taken.write ? "W" : "D") + (taken.summary > 0 ? QStringLiteral("(+%1)").arg(taken.summary) : QString());
        } else {
            out << QString::number(step.startsWith('e') ? limiter.expire(t) : limiter.flush());
        }
    }
    QCOMPARE(out, results);
}

void CoalescerTest::test_T6_console_runs_data()
{
    QTest::addColumn<int>("perWindow");
    QTest::addColumn<QList<qint64>>("messages");
    QTest::addColumn<bool>("pulsed");
    QTest::addColumn<int>("written");
    QTest::addColumn<qint64>("summaryAt");
    QTest::addColumn<int>("summary");
    QTest::newRow("r1") << 20 << range(0, 999, 1) << false << 20 << qint64(-1) << 0;
    QTest::newRow("r2") << 50 << range(1000, 1199, 1) << true << 50 << qint64(11000) << 150;
    QTest::newRow("r3") << 50 << QList<qint64>{0} + range(5000, 5199, 1) << true << 50 << qint64(10000) << 151;
}

/** T6: ConsoleTap처럼 1 ms마다 줄이 오고 kgc.qt 한도만 0부터 100 ms마다 expire를 받으면(같은 ms면 줄 먼저), 첫 창에 n줄을 쓰고
 *  버린 수는 무리가 시작한 창의 10 s 뒤 맥박에 알려요; console 한도는 맥박이 없어 요약하지 않아요(r1~r3). */
void CoalescerTest::test_T6_console_runs()
{
    QFETCH(int, perWindow);
    QFETCH(QList<qint64>, messages);
    QFETCH(bool, pulsed);
    QFETCH(int, written);
    QFETCH(qint64, summaryAt);
    QFETCH(int, summary);
    LineLimiter limiter(perWindow);
    int firstWindow = 0;
    qint64 seenAt = -1;
    int seen = 0;
    for (qint64 t = 0; t <= 20000 && seenAt < 0; ++t) {
        if (messages.contains(t)) {
            const auto taken = limiter.take(t);
            if (taken.summary > 0) std::tie(seenAt, seen) = std::pair<qint64, int>{t, taken.summary};
            else firstWindow += taken.write ? 1 : 0;
        }
        if (pulsed && seenAt < 0 && t % 100 == 0)
            if (const int n = limiter.expire(t); n > 0) std::tie(seenAt, seen) = std::pair<qint64, int>{t, n};
    }
    QCOMPARE(firstWindow, written);
    QCOMPARE(seenAt, summaryAt);
    QCOMPARE(seen, summary);
}

QTEST_GUILESS_MAIN(CoalescerTest)
#include "test_T6_coalescer.moc"
