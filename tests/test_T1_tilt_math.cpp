// [0.6.1 T1] specs/features/0.6.1-map-tilt.md
#include "TiltMath.h"
#include <QtTest>
#include <cmath>
#include <limits>
using kgc::map::MapCamera;
using kgc::map::dragTilt;
using kgc::map::poleOffset;
using kgc::map::screenHeading;
using kgc::map::tiltFromSaved;
namespace {
// 벡터의 허용 오차(px·°)예요. 기대값은 Qt 6.12.0 투영 행렬과 이 안에서 맞아요.
constexpr double kTolerance = 1e-3;
constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
// 하네스 지도(1440×1000), 시야각 20°, 확대 17의 카메라예요. 기울기만 바꿔 써요.
MapCamera wide(double tiltDeg, double zoom = 17) { return {1440, 1000, tiltDeg, 20, zoom}; }
// 두 값이 허용 오차 안인지 봐요.
bool isClose(double actual, double wanted) { return std::abs(actual - wanted) <= kTolerance; }
}
class TiltMathTest : public QObject {
    Q_OBJECT
private:
    // poleOffset 한 경우가 {valid, dx, dy}와 같은지 봐요. 무효면 dx·dy도 0이어야 해요.
    static void expectPole(const MapCamera& camera, double groundX, double groundY, double latitudeDeg, double heightM,
                           double minLength, bool valid, double dx, double dy)
    {
        const auto result = poleOffset(camera, groundX, groundY, latitudeDeg, heightM, minLength);
        QCOMPARE(result.valid, valid);
        QVERIFY2(isClose(result.dx, dx), qPrintable(QStringLiteral("dx %1 != %2").arg(result.dx, 0, 'f', 6).arg(dx)));
        QVERIFY2(isClose(result.dy, dy), qPrintable(QStringLiteral("dy %1 != %2").arg(result.dy, 0, 'f', 6).arg(dy)));
    }
    // screenHeading 한 경우가 기대 각(도)과 같은지 봐요.
    static void expectHeading(const MapCamera& camera, double groundX, double groundY, double latitudeDeg, double heightM,
                              double headingDeg, double wanted)
    {
        const double result = screenHeading(camera, groundX, groundY, latitudeDeg, heightM, headingDeg);
        QVERIFY2(isClose(result, wanted), qPrintable(QStringLiteral("heading %1 != %2").arg(result, 0, 'f', 6).arg(wanted)));
    }
private slots:
    /** T1: 화면 가운데와 북쪽 200 m의 기둥은 곧게 위로 뻗고, 길이는 Qt 투영과 같아요(시야각 45°의 손 계산 포함). */
    void test_T1_pole_center()
    {
        expectPole({1280, 800, 45, 45, 17}, 640, 273.931, 35.160499, 50, 16, true, 0, -36.7917);
        expectPole(wide(45), 720, 500, 35.1587, 50, 16, true, 0, -36.6769);
        expectPole(wide(60), 720, 500, 35.1587, 50, 16, true, 0, -44.7503);
        expectPole(wide(30), 720, 500, 35.1587, 50, 16, true, 0, -26.0101);
    }
    /** T1: 화면 가장자리의 기둥은 소실점에서 땅 점으로 가는 직선 위로 기울어요. */
    void test_T1_pole_off_center()
    {
        expectPole(wide(60), 1200, 300, 35.162697, 120, 16, true, 9.3084, -99.1241);
        expectPole(wide(45, 18), 100, 900, 35.156526, 30, 16, true, -11.0329, -43.3424);
        expectPole(wide(60), 300, 700, 35.155573, 50, 16, true, -4.2989, -48.2241);
        expectPole(wide(45), 925.0560, 500.0016, 35.1587, 50, 16, true, 2.6522, -36.6769);
    }
    /** T1: 실제 길이가 최소 길이보다 짧으면 방향은 그대로 두고 최소 길이로 늘려요. */
    void test_T1_pole_min_length()
    {
        expectPole(wide(45, 15), 720, 500, 35.1587, 10, 16, true, 0, -16);
        expectPole(wide(45, 15), 1200, 300, 35.169376, 10, 16, true, 2.4989, -15.8037);
        expectPole(wide(45, 15), 720, 500, 35.1587, 10, 0, true, 0, -1.8116);
        expectPole(wide(45), 720, 500, 35.1587, 0.5, 16, true, 0, -16);
        expectPole(wide(45), 720, 500, 35.1587, 0.5, 0, true, 0, -0.3621);
    }
    /** T1: 0.5 m 미만·0·음수·NaN 높이, 위에서 보기, 유한하지 않은 땅 점은 무효 {거짓, 0, 0}이에요. */
    void test_T1_pole_not_drawn()
    {
        for (const double heightM : {0.49, 0.0, -3.0, kNaN})
            expectPole(wide(45), 720, 500, 35.1587, heightM, 16, false, 0, 0);
        expectPole(wide(0), 720, 500, 35.1587, 50, 16, false, 0, 0);
        expectPole(wide(45), kNaN, 500, 35.1587, 50, 16, false, 0, 0);
    }
    /** T1: 높은 위도에서는 1 m가 더 많은 px라 기둥이 길어요. */
    void test_T1_pole_latitude()
    {
        expectPole(wide(45), 720, 500, 60, 50, 16, true, 0, -60.4679);
    }
    /** T1: 긴 기둥은 지도 높이까지 그리고, 그보다 길면 무효예요. */
    void test_T1_pole_max_length()
    {
        expectPole(wide(45, 19), 720, 500, 35.1587, 150, 16, true, 0, -513.1293);
        expectPole(wide(45, 19), 720, 500, 35.1587, 200, 16, true, 0, -728.0901);
        expectPole(wide(45, 20), 720, 500, 35.1587, 120, 16, true, 0, -921.0042);
        expectPole(wide(60, 20), 720, 500, 35.1587, 110, 16, true, 0, -927.9585);
        expectPole(wide(60, 20), 720, 500, 35.1587, 120, 16, false, 0, 0);
    }
    /** T1: 땅 점이 카메라 뒤(Q ≤ 0), 꼭대기가 카메라 뒤(D1 ≤ 0), 꼭대기가 카메라 높이 이상이면 무효예요. */
    void test_T1_pole_behind_camera()
    {
        expectPole(wide(60), 720, -5000, 35.1587, 30, 16, false, 0, 0);
        expectPole(wide(45, 19), 720, 8000, 35.1587, 300, 16, false, 0, 0);
        expectPole(wide(45, 19), 720, -2300, 35.1587, 500, 16, false, 0, 0);
    }
    /** T1: 화면 가운데 땅에서 대각선 기수는 기울기만큼 세로가 눌린 각으로 보여요. */
    void test_T1_heading_center()
    {
        expectHeading(wide(45), 720, 500, 35.1587, 0, 45, 54.7356);
        expectHeading(wide(60), 720, 500, 35.1587, 0, 45, 63.4349);
        expectHeading(wide(30), 720, 500, 35.1587, 0, 45, 49.1066);
        expectHeading(wide(45), 720, 500, 35.1587, 0, 90, 90);
        expectHeading(wide(45), 720, 500, 35.1587, 0, 180, 180);
        expectHeading(wide(45), 720, 500, 35.1587, 0, 270, 270);
        expectHeading(wide(45), 720, 500, 35.1587, 0, -45, 305.2644);
        expectHeading(wide(45), 720, 500, 35.1587, 0, 405, 54.7356);
    }
    /** T1: 위에서 보기에서는 기수를 [0, 360)으로 접은 값 그대로예요. */
    void test_T1_heading_top_down()
    {
        expectHeading(wide(0), 1000, 200, 35.1587, 50, 45, 45);
        expectHeading(wide(0), 1000, 200, 35.1587, 0, -90, 270);
    }
    /** T1: 화면 가장자리와 기둥 꼭대기에서는 원근 때문에 각이 달라져요. */
    void test_T1_heading_off_center()
    {
        expectHeading(wide(45), 1200, 300, 35.1587, 0, 0, 349.6785);
        expectHeading(wide(45), 240, 300, 35.1587, 0, 0, 10.3215);
        expectHeading(wide(45), 1200, 300, 35.1587, 0, 45, 53.2551);
        expectHeading(wide(45), 720, 500, 35.1587, 50, 45, 55.0865);
        expectHeading(wide(60), 1200, 300, 35.162697, 120, 45, 64.3384);
        expectHeading(wide(60), 300, 700, 35.155573, 50, 30, 52.3014);
        expectHeading(wide(60), 300, 700, 35.155573, 0, 30, 51.5097);
        expectHeading(wide(45), 925.0560, 500.0016, 35.1587, 50, 45, 53.6437);
        expectHeading(wide(45), 925.0560, 500.0016, 35.1587, 0, 0, 355.8639);
    }
    /** T1: 셈이 무효면 접은 기수를, 높이가 NaN이면 땅에서 셈한 각을 내요. */
    void test_T1_heading_fallback()
    {
        expectHeading(wide(60), 720, -5000, 35.1587, 0, 45, 45);
        expectHeading(wide(45, 19), 720, -2300, 35.1587, 500, 45, 45);
        expectHeading(wide(45), 720, 500, 35.1587, kNaN, 45, 54.7356);
    }
    /** T1: 오른쪽 끌기는 1 px에 0.25°, 위로 끌면 더 기울고 30~60°로 잘려요. */
    void test_T1_drag_tilt()
    {
        QCOMPARE(dragTilt(45, -40), 55.0);
        QCOMPARE(dragTilt(45, 40), 35.0);
        QCOMPARE(dragTilt(45, -400), 60.0);
        QCOMPARE(dragTilt(45, 200), 30.0);
        QCOMPARE(dragTilt(30, 0), 30.0);
        QCOMPARE(dragTilt(60, -10), 60.0);
        QCOMPARE(dragTilt(52, 8), 50.0);
        QCOMPARE(dragTilt(0, -40), 30.0);
    }
    /** T1: 저장된 기울기는 0 이하·NaN이면 위에서 보기, 아니면 30~60°로 잘라 열어요. */
    void test_T1_tilt_from_saved()
    {
        QCOMPARE(tiltFromSaved(0), 0.0);
        QCOMPARE(tiltFromSaved(-5), 0.0);
        QCOMPARE(tiltFromSaved(kNaN), 0.0);
        QCOMPARE(tiltFromSaved(15), 30.0);
        QCOMPARE(tiltFromSaved(30), 30.0);
        QCOMPARE(tiltFromSaved(52.5), 52.5);
        QCOMPARE(tiltFromSaved(60), 60.0);
        QCOMPARE(tiltFromSaved(75), 60.0);
    }
};
QTEST_APPLESS_MAIN(TiltMathTest)
#include "test_T1_tilt_math.moc"
