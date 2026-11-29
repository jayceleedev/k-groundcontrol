// [0.6.2 5.1 T1] specs/features/0.6.2-vehicle-motion.md
#include "MotionMath.h"
#include <QGeoCoordinate>
#include <QtMath>
#include <QtTest>
#include <cmath>
#include <limits>
using kgc::map::MotionPose;
using kgc::map::MotionTrack;
using kgc::map::TurnTrack;
using kgc::map::glides;
using kgc::map::isMoving;
using kgc::map::isTurning;
using kgc::map::shownAt;
using kgc::map::shownTurn;
using kgc::map::trackFix;
using kgc::map::trackTurn;
using kgc::map::trailReached;
namespace {
// 위도·경도·기수(도)와 높이(m)의 허용 오차예요.
constexpr double kTolerance = 1e-9;
constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
// 스펙 §8 T1의 자리예요(위도, 경도, 높이). B는 A에서 동쪽 3.7454 m, C는 B에서 5.0156 m예요.
constexpr MotionPose A{35.1587, 129.1604, 50};
constexpr MotionPose B{35.1587, 129.1604412, 51};
constexpr MotionPose C{35.15873, 129.1604824, 52};
constexpr MotionPose M{35.1587, 129.16043433333333, 50.833333333333336};
constexpr MotionPose N{kNaN, kNaN, kNaN};
// 1000에 처음 받은 자리 하나로 시작한 이어 그리기예요.
MotionTrack track(const MotionPose& fix) { return trackFix({}, fix, true, 1000); }
// A에 있다가 1250에 B를 받은 이어 그리기(g)와, 기수 a에 있다가 1000에 b를 받은 이어 돌리기(u)예요.
MotionTrack g() { return trackFix(track(A), B, true, 1250); }
TurnTrack u(double a, double b) { return trackTurn(trackTurn({}, a, false, 0), b, true, 1000); }
// 두 값이 허용 오차 안이거나 둘 다 모르는 값(NaN)인지 봐요.
bool isClose(double actual, double wanted)
{
    return std::isnan(wanted) ? std::isnan(actual) : std::abs(actual - wanted) <= kTolerance;
}
}
class MotionMathTest : public QObject {
    Q_OBJECT
private:
    // 값 하나가 기대값과 같은지 봐요.
    static void expectValue(double actual, double wanted)
    {
        QVERIFY2(isClose(actual, wanted), qPrintable(QStringLiteral("%1 != %2").arg(actual, 0, 'f', 12).arg(wanted, 0, 'f', 12)));
    }
    // 자리 하나의 세 값이 기대값과 같은지 봐요.
    static void expectPose(const MotionPose& actual, const MotionPose& wanted)
    {
        expectValue(actual.latDeg, wanted.latDeg);
        expectValue(actual.lonDeg, wanted.lonDeg);
        expectValue(actual.heightM, wanted.heightM);
    }
    // 이어 그리기의 네 값이 기대값과 같은지 봐요.
    static void expectTrack(const MotionTrack& actual, const MotionPose& from, const MotionPose& to, qint64 atMs, qint64 spanMs)
    {
        expectPose(actual.from, from);
        expectPose(actual.to, to);
        QCOMPARE(actual.atMs, atMs);
        QCOMPARE(actual.spanMs, spanMs);
    }
    // 이어 돌리기의 네 값이 기대값과 같은지 봐요.
    static void expectTurn(const TurnTrack& actual, double fromDeg, double toDeg, qint64 atMs, qint64 spanMs)
    {
        expectValue(actual.fromDeg, fromDeg);
        expectValue(actual.toDeg, toDeg);
        QCOMPARE(actual.atMs, atMs);
        QCOMPARE(actual.spanMs, spanMs);
    }
    // 동쪽 15 m/s로 나는 기체의 위치를 everyMs마다 넣고 10 ms마다 보아, 3초 뒤부터 늦음과 한 걸음이 일정한지 봐요.
    static void expectSteady(qint64 everyMs)
    {
        const double degreesPerMeter = qRadiansToDegrees(1 / (6371007.2 * std::cos(qDegreesToRadians(A.latDeg))));
        MotionTrack flight = trackFix({}, A, true, 0);
        double before = kNaN;
        for (qint64 nowMs = 0; nowMs <= 6000; nowMs += 10) {
            const double east = 0.015 * double(nowMs);
            if (nowMs > 0 && nowMs % everyMs == 0)
                flight = trackFix(flight, {A.latDeg, A.lonDeg + east * degreesPerMeter, A.heightM}, true, nowMs);
            const double shown = (shownAt(flight, nowMs).lonDeg - A.lonDeg) / degreesPerMeter;
            if (nowMs > 3000) {
                QVERIFY2(std::abs(east - shown - 4.5) <= 1e-3, qPrintable(QStringLiteral("%1 m").arg(east - shown, 0, 'f', 6)));
                QVERIFY2(std::abs(shown - before - 0.15) <= 1e-3, qPrintable(QStringLiteral("%1 m").arg(shown - before, 0, 'f', 6)));
            }
            before = shown;
        }
    }
private slots:
    /** T1: 시동이 켜졌거나 대지 속도가 0.5 m/s 이상이면 이어 그리고, 속도를 모르면 시동만 봐요. */
    void test_T1_glides()
    {
        QVERIFY(glides(true, kNaN));
        QVERIFY(glides(true, 0));
        QVERIFY(glides(false, 0.5));
        QVERIFY(glides(false, 15));
        QVERIFY(!glides(false, kNaN));
        QVERIFY(!glides(false, 0.49));
    }
    /** T1 1: 첫 위치는 바로 그 자리예요. */
    void test_T1_first_fix()
    {
        expectTrack(track(A), A, A, 1000, 0);
        QVERIFY(!isMoving(track(A), 1000));
        expectPose(shownAt(track(A), 1000), A);
    }
    /** T1 2: 새 위치까지 300 ms 동안 같은 빠르기로 가고, 다 움직이면 정확히 받은 자리예요. */
    void test_T1_glide()
    {
        expectTrack(g(), A, B, 1250, 300);
        expectPose(shownAt(g(), 1250), A);
        expectPose(shownAt(g(), 1325), {35.1587, 129.1604103, 50.25});
        expectPose(shownAt(g(), 1400), {35.1587, 129.1604206, 50.5});
        for (const qint64 nowMs : {1550, 5000}) {
            const auto shown = shownAt(g(), nowMs);
            QVERIFY(shown.latDeg == B.latDeg && shown.lonDeg == B.lonDeg && shown.heightM == B.heightM);
        }
        QVERIFY(isMoving(g(), 1549));
        QVERIFY(!isMoving(g(), 1550));
    }
    /** T1 3: 움직이는 도중에 새 위치가 와도 그린 자리에서 이어서 가고 뛰지 않아요. */
    void test_T1_new_fix_on_the_way()
    {
        expectPose(shownAt(g(), 1500), M);
        const auto next = trackFix(g(), C, true, 1500);
        expectTrack(next, M, C, 1500, 300);
        expectPose(shownAt(next, 1500), M);
        expectPose(shownAt(next, 1650), {35.158715, 129.16045836666667, 51.416666666666664});
        expectPose(shownAt(next, 1800), C);
    }
    /** T1 4: 같은 자리를 다시 받으면 이어 그릴 기체든 아니든 하던 움직임을 그대로 둬요. */
    void test_T1_same_fix()
    {
        expectTrack(trackFix(g(), B, true, 1400), A, B, 1250, 300);
        expectTrack(trackFix(g(), B, false, 1400), A, B, 1250, 300);
    }
    /** T1 5: 이어 그리지 않는 기체는 바로 받은 자리이고, 움직이던 중이어도 그래요. */
    void test_T1_no_glide()
    {
        expectTrack(trackFix(track(A), B, false, 1250), B, B, 1250, 0);
        expectTrack(trackFix(g(), C, false, 1400), C, C, 1400, 0);
    }
    /** T1 6: 그린 자리에서 100 m보다 먼 위치는 바로 옮겨요(마지막 받은 자리에서 재지 않아요). */
    void test_T1_jump()
    {
        QCOMPARE(trackFix(track(A), {35.15959, 129.1604, 50}, true, 1250).spanMs, qint64(300));
        QCOMPARE(trackFix(track(A), {35.1596, 129.1604, 50}, true, 1250).spanMs, qint64(0));
        constexpr MotionPose F{35.1587, 129.16151, 51};
        expectTrack(trackFix(g(), F, true, 1300), F, F, 1300, 0);
    }
    /** T1 7: 5 cm와 높이 10 cm보다 덜 움직이면 바로 옮기고, 하나라도 넘으면 이어 그려요. */
    void test_T1_small_move()
    {
        constexpr MotionPose beside{35.1587004, 129.1604, 50};
        const auto still = trackFix(track(A), beside, true, 1250);
        QCOMPARE(still.spanMs, qint64(0));
        expectPose(shownAt(still, 1250), beside);
        QCOMPARE(trackFix(track(A), {35.1587005, 129.1604, 50}, true, 1250).spanMs, qint64(300));
        QCOMPARE(trackFix(track(A), {35.1587, 129.1604, 50.09}, true, 1250).spanMs, qint64(0));
        const auto up = trackFix(track(A), {35.1587, 129.1604, 50.11}, true, 1250);
        QCOMPARE(up.spanMs, qint64(300));
        expectValue(shownAt(up, 1400).heightM, 50.055);
        QCOMPARE(trackFix(track(A), {35.1587004, 129.1604, 50.11}, true, 1250).spanMs, qint64(300));
        QCOMPARE(trackFix(track(A), {35.1587, 129.1604, 49.91}, true, 1250).spanMs, qint64(0));
        QCOMPARE(trackFix(track(A), {35.1587, 129.1604, 49.89}, true, 1250).spanMs, qint64(300));
    }
    /** T1 7: 높이가 덜 바뀌었는지는 마지막 받은 높이가 아니라 그린 높이에서 재요. */
    void test_T1_small_rise_from_shown()
    {
        const auto w = trackFix(track(A), {35.1587, 129.1604, 60}, true, 1250);
        expectValue(shownAt(w, 1400).heightM, 55);
        QCOMPARE(trackFix(w, {35.1587, 129.1604, 55.05}, true, 1400).spanMs, qint64(0));
        expectTrack(trackFix(w, {35.1587, 129.1604, 60.05}, true, 1400), {35.1587, 129.1604, 55}, {35.1587, 129.1604, 60.05}, 1400, 300);
    }
    /** T1 8: 위치를 잃으면 바로 모르는 자리가 되고, 돌아온 위치도 바로 옮겨요. */
    void test_T1_unknown_position()
    {
        const auto lost = trackFix(g(), N, true, 1400);
        expectTrack(lost, N, N, 1400, 0);
        QVERIFY(!isMoving(lost, 1400));
        QVERIFY(std::isnan(shownAt(lost, 1400).latDeg));
        expectTrack(trackFix(lost, B, true, 1500), B, B, 1500, 0);
        QVERIFY(!isMoving(MotionTrack{}, 0));
        expectPose(shownAt(MotionTrack{}, 0), N);
    }
    /** T1 9: 높이를 모르다 알거나 알다 모르면 자리만 이어 그리고 높이는 바로 받은 값이에요. */
    void test_T1_unknown_height()
    {
        constexpr MotionPose flat{35.1587, 129.1604, kNaN};
        const auto known = trackFix(track(flat), B, true, 1250);
        expectTrack(known, {35.1587, 129.1604, 51}, B, 1250, 300);
        expectPose(shownAt(known, 1400), {35.1587, 129.1604206, 51});
        expectPose(shownAt(trackFix(track(A), {35.1587, 129.1604412, kNaN}, true, 1250), 1400), {35.1587, 129.1604206, kNaN});
        QCOMPARE(trackFix(track(flat), flat, true, 1250).spanMs, qint64(0));
    }
    /** T1 10: 180도를 넘을 때 가까운 쪽으로 가고, 경도가 늘 [-180, 180] 안이라 좌표가 유효해요. */
    void test_T1_date_line()
    {
        constexpr MotionPose east{0, 179.9999, 50};
        constexpr MotionPose west{0, -179.9999, 50};
        const auto over = trackFix(trackFix({}, east, true, 0), west, true, 1000);
        const auto back = trackFix(trackFix({}, west, true, 0), east, true, 1000);
        expectValue(shownAt(over, 1000).lonDeg, 179.9999);
        expectValue(shownAt(over, 1075).lonDeg, 179.99995);
        expectValue(std::abs(shownAt(over, 1150).lonDeg), 180);
        expectValue(shownAt(over, 1225).lonDeg, -179.99995);
        expectValue(shownAt(over, 1300).lonDeg, -179.9999);
        expectValue(shownAt(back, 1075).lonDeg, -179.99995);
        expectValue(shownAt(back, 1225).lonDeg, 179.99995);
        for (const auto& crossing : {over, back}) {
            for (qint64 nowMs = 1000; nowMs <= 1300; ++nowMs) {
                const auto shown = shownAt(crossing, nowMs);
                QVERIFY(QGeoCoordinate(shown.latDeg, shown.lonDeg).isValid());
                QVERIFY(std::abs(shown.lonDeg) >= 179.9999 - kTolerance);
            }
        }
    }
    /** T1 11: 고르게 나는 기체는 4·10·50 Hz 어느 간격으로 받아도 늦음이 4.5 m, 10 ms 걸음이 0.15 m로 일정해요. */
    void test_T1_steady_flight()
    {
        for (const qint64 everyMs : {250, 100, 20}) expectSteady(everyMs);
    }
    /** T1 12: 기수는 100 ms 동안 가까운 쪽으로 돌고 [0, 360) 안이에요. */
    void test_T1_turn()
    {
        expectValue(shownTurn(u(350, 10), 1000), 350);
        expectValue(shownTurn(u(350, 10), 1025), 355);
        expectValue(shownTurn(u(350, 10), 1050), 0);
        expectValue(shownTurn(u(350, 10), 1075), 5);
        expectValue(shownTurn(u(350, 10), 1100), 10);
        expectValue(shownTurn(u(10, 350), 1025), 5);
        expectValue(shownTurn(u(10, 350), 1050), 0);
        expectValue(shownTurn(u(10, 350), 1075), 355);
        expectValue(shownTurn(u(10, 350), 1100), 350);
        expectValue(shownTurn(u(0, 180), 1050), 90);
        expectValue(shownTurn(u(180, 0), 1050), 90);
        expectValue(shownTurn(u(0, 180.5), 1050), 270.25);
        expectValue(shownTurn(u(0, 179.5), 1050), 89.75);
        QVERIFY(isTurning(u(350, 10), 1099));
        QVERIFY(!isTurning(u(350, 10), 1100));
    }
    /** T1 13: 0.5도보다 덜 돌거나 이어 그리지 않는 기체의 기수는 바로 돌려요. */
    void test_T1_small_turn()
    {
        QCOMPARE(trackTurn({}, 0.4, true, 1000).spanMs, qint64(0));
        QCOMPARE(trackTurn({}, 0.5, true, 1000).spanMs, qint64(100));
        QCOMPARE(trackTurn({}, 359.6, true, 1000).spanMs, qint64(0));
        QCOMPARE(trackTurn({}, 359.5, true, 1000).spanMs, qint64(100));
        expectTurn(trackTurn(u(0, 90), 120, false, 1050), 120, 120, 1050, 0);
    }
    /** T1 14: 같은 기수는 하던 돌기를 그대로 두고, 새 기수는 그린 기수에서 이어 돌며 작은 돌기도 그린 기수에서 재요. */
    void test_T1_new_heading_on_the_way()
    {
        const auto v = trackTurn({}, 90, true, 1000);
        expectTurn(trackTurn(v, 90, true, 1050), 0, 90, 1000, 100);
        const auto next = trackTurn(v, 120, true, 1050);
        expectTurn(next, 45, 120, 1050, 100);
        expectValue(shownTurn(next, 1100), 82.5);
        expectValue(shownTurn(next, 1150), 120);
        QCOMPARE(trackTurn(v, 45.3, true, 1050).spanMs, qint64(0));
        const auto onward = trackTurn(v, 90.3, true, 1050);
        expectTurn(onward, 45, 90.3, 1050, 100);
        expectValue(shownTurn(onward, 1100), 67.65);
    }
    /** T1 15: 붙들어 둔 궤적 점은 받은 지 300 ms가 지났거나 기체가 더 움직이지 않으면 내보내요. */
    void test_T1_trail_reached()
    {
        QVERIFY(!trailReached(g(), 1250, 1300));
        QVERIFY(!trailReached(g(), 1250, 1549));
        QVERIFY(!trailReached(g(), 1000, 1299));
        QVERIFY(trailReached(g(), 1250, 1550));
        QVERIFY(trailReached(g(), 1000, 1300));
        QVERIFY(trailReached(trackFix({}, A, true, 1250), 1250, 1250));
        const auto next = trackFix(g(), C, true, 1500);
        QVERIFY(!trailReached(next, 1250, 1549));
        QVERIFY(trailReached(next, 1250, 1550));
    }
};
QTEST_APPLESS_MAIN(MotionMathTest)
#include "test_T1_motion_math.moc"
