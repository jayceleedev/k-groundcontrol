// [0.6.1 5.2 T1] specs/features/0.6.1-map-tilt.md
#include "TiltMath.h"
#include "Constants.h"
#include "TileMath.h"
#include <QtMath>
#include <algorithm>
#include <cmath>
namespace kgc::map {
namespace {
// 각을 [0, 360)으로 접어요. fmod가 음수를 남기면 한 바퀴 더하고, 반올림으로 360이 되면 0으로 봐요.
double foldDegrees(double degrees)
{
    double folded = std::fmod(degrees, 360.0);
    if (folded < 0) folded += 360.0;
    return folded >= 360.0 ? 0.0 : folded;
}
}
PoleOffset poleOffset(const MapCamera& camera, double groundX, double groundY, double latitudeDeg, double heightM, double minLength)
{
    // 기호는 스펙 §5.2 식 그대로예요. 화면 px로 잰 Qt 카메라에서 땅 점을 거꾸로 풀어 꼭대기를 다시 투영해요.
    if (!(camera.tiltDeg > 0) || !std::isfinite(heightM) || heightM < kPoleMinAltitudeM) return {};
    if (!std::isfinite(groundX) || !std::isfinite(groundY)) return {};
    const double t = qDegreesToRadians(camera.tiltDeg);
    const double k = camera.height / (2 * std::tan(qDegreesToRadians(camera.fieldOfViewDeg) / 2));
    const double A = groundY - camera.height / 2;
    const double B = groundX - camera.width / 2;
    const double ppm = 1 / metersPerPixel(latitudeDeg, camera.zoom);
    const double Hh = heightM * ppm;
    const double Q = k * std::cos(t) + A * std::sin(t);
    // 땅 점이 카메라 뒤예요.
    if (!(Q > 0)) return {};
    const double D0 = k * k * std::cos(t) / Q;
    const double D1 = D0 - Hh * std::cos(t);
    // 꼭대기가 카메라 뒤예요.
    if (!(D1 > 0)) return {};
    // 꼭대기가 가상 카메라 높이 이상이에요. 화면 안 땅 점은 길이 검사에 먼저 걸리지만 screenHeading과 같은 경계를 둬요.
    if (!(Hh < k * std::cos(t))) return {};
    const double s = Hh / D1;
    double dx = s * B * std::cos(t);
    double dy = s * (A * std::cos(t) - k * std::sin(t));
    const double L = std::hypot(dx, dy);
    // 지도 높이보다 긴 기둥은 그리지 않아요. 길이 0은 수직선 소실점 위의 땅 점뿐이에요.
    if (L > camera.height || !(L > 0)) return {};
    if (L < minLength) {
        dx *= minLength / L;
        dy *= minLength / L;
    }
    return {true, dx, dy};
}
double screenHeading(const MapCamera& camera, double groundX, double groundY, double latitudeDeg, double heightM, double headingDeg)
{
    // 위에서 보기에서는 기수 그대로예요(0.6.0과 같은 그림).
    if (!(camera.tiltDeg > 0) || !std::isfinite(groundX) || !std::isfinite(groundY)) return foldDegrees(headingDeg);
    const double t = qDegreesToRadians(camera.tiltDeg);
    const double k = camera.height / (2 * std::tan(qDegreesToRadians(camera.fieldOfViewDeg) / 2));
    const double A = groundY - camera.height / 2;
    const double B = groundX - camera.width / 2;
    const double ppm = 1 / metersPerPixel(latitudeDeg, camera.zoom);
    const double z = std::isfinite(heightM) && heightM > 0 ? heightM * ppm : 0;
    const double Q = k * std::cos(t) + A * std::sin(t);
    if (!(Q > 0)) return foldDegrees(headingDeg);
    const double D0 = k * k * std::cos(t) / Q;
    const double D1 = D0 - z * std::cos(t);
    const double u = k * std::cos(t) - z;
    if (!(D1 > 0) || !(u > 0)) return foldDegrees(headingDeg);
    // 수평 한 걸음(동 sin h, 북 cos h)이 화면에서 움직이는 방향의 미분이에요. r는 땅 점의 화면 가로 성분이에요.
    const double h = qDegreesToRadians(headingDeg);
    const double r = B * D0 / k;
    const double X = D1 * std::sin(h) - r * std::sin(t) * std::cos(h);
    const double Y = u * std::cos(h);
    return foldDegrees(qRadiansToDegrees(std::atan2(X, Y)));
}
double dragTilt(double startTilt, double dyPixels)
{
    return std::clamp(startTilt - dyPixels * kTiltPerPixel, kTiltMin, kTiltMax);
}
double tiltFromSaved(double stored)
{
    // 0·음수·NaN은 위에서 보기예요. 0 초과 30 미만은 3D의 가장 작은 기울기로 열어요.
    if (!(stored > 0)) return 0;
    return std::clamp(stored, kTiltMin, kTiltMax);
}
}
