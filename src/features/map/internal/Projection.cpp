// [0.7.0 2.6 T2] specs/features/0.7.0-mission-code.md
#include <kgc/map/Projection.h>
#include "Constants.h"
#include "TileMath.h"
#include <QtMath>
#include <algorithm>
#include <cmath>
#include <limits>
#include <numbers>
#include <optional>
namespace kgc::map {
namespace {
// 웹 메르카토르의 세로 자리(북극 쪽 0, 남극 쪽 1)예요.
double mercatorOf(double latDeg)
{
    const double phi = qDegreesToRadians(std::clamp(latDeg, -kMaxMercatorLatitude, kMaxMercatorLatitude));
    return (1 - std::asinh(std::tan(phi)) / std::numbers::pi) / 2;
}
// 보는 곳에서 한 번만 셈하는 값이에요. 기호는 스펙 §2.6의 t·k·세상이에요.
struct Lens {
    QPointF middle;
    double sinT;
    double cosT;
    double k;
    double world;
    double centerLonDeg;
    double centerMercator;
};
Lens lensOf(const MapView& view)
{
    const auto& camera = view.camera;
    const double t = qDegreesToRadians(camera.tiltDeg);
    return {{camera.width / 2, camera.height / 2}, std::sin(t), std::cos(t),
            camera.height / (2 * std::tan(qDegreesToRadians(camera.fieldOfViewDeg) / 2)),
            kTileSize * std::exp2(camera.zoom), view.centerLonDeg, mercatorOf(view.centerLatDeg)};
}
// 카메라에서 본 점이에요(x 오른쪽, y 아래, depth 앞, px).
struct CameraPoint { double x; double y; double depth; };
CameraPoint cameraPoint(const Lens& lens, const MapPoint& point, double rise)
{
    const double east = std::remainder(point.lonDeg - lens.centerLonDeg, 360.0) / 360.0 * lens.world;
    const double north = (lens.centerMercator - mercatorOf(point.latDeg)) * lens.world;
    return {east, -north * lens.cosT - rise * lens.sinT, lens.k + north * lens.sinT - rise * lens.cosT};
}
QPointF screenPoint(const Lens& lens, const CameraPoint& at)
{
    return lens.middle + QPointF(lens.k * at.x / at.depth, lens.k * at.y / at.depth);
}
// 그릴 높이(px)예요. 위에서 보기와 기둥이 없는 높이는 땅이에요.
double risePx(const MapCamera& camera, const MapPoint& point)
{
    if (!(camera.tiltDeg > 0) || !std::isfinite(point.heightM) || point.heightM < kPoleMinAltitudeM) return 0;
    return point.heightM / metersPerPixel(point.latDeg, camera.zoom);
}
// 점 하나의 화면 자리와, 기둥이 그려졌는지(땅과 다른 꼭대기)예요.
struct DrawnPoint { ProjectedPoint at; bool pole = false; double depth = 0; };
DrawnPoint drawnPoint(const MapView& view, const Lens& lens, const MapPoint& point, double minLength)
{
    const auto ground = cameraPoint(lens, point, 0);
    DrawnPoint drawn;
    drawn.depth = ground.depth;
    if (!(ground.depth > 0)) return drawn;
    drawn.at.ahead = true;
    drawn.at.ground = drawn.at.top = screenPoint(lens, ground);
    const auto offset = poleOffset(view.camera, drawn.at.ground.x(), drawn.at.ground.y(), point.latDeg, point.heightM, minLength);
    drawn.pole = offset.valid;
    if (offset.valid) drawn.at.top += QPointF(offset.dx, offset.dy);
    return drawn;
}
// 화면에 그릴 선분 하나와 양 끝이 잘렸는지예요.
struct Segment { QPointF from; QPointF to; bool fromCut = false; bool toCut = false; };
// 두 카메라 점 사이를 깊이 nearDepth에서 자른 화면 점이에요. 뒤 끝의 깊이는 늘 nearDepth 이하예요.
QPointF cutAt(const Lens& lens, const CameraPoint& front, const CameraPoint& behind, double nearDepth)
{
    // 앞 끝의 꼭대기만 앞 평면보다 가까우면(화면에서 멀리 벗어난 점) 앞 끝에서 잘라요.
    const double s = front.depth > nearDepth ? (front.depth - nearDepth) / (front.depth - behind.depth) : 0;
    const CameraPoint cut{std::lerp(front.x, behind.x, s), std::lerp(front.y, behind.y, s), std::lerp(front.depth, behind.depth, s)};
    return screenPoint(lens, cut);
}
// 선분의 한 축이 [low, high]에 드는 만큼 구간 [t0, t1]을 줄여요(Liang-Barsky). 남는 것이 없으면 거짓이에요.
bool clipAxis(double start, double delta, double low, double high, double& t0, double& t1)
{
    // 테두리에 나란한 선분은 안쪽일 때만 남아요.
    if (delta == 0) return start >= low && start <= high;
    const double a = (low - start) / delta;
    const double b = (high - start) / delta;
    t0 = std::max(t0, std::min(a, b));
    t1 = std::min(t1, std::max(a, b));
    return t0 <= t1;
}
// 선분을 여백을 더한 화면으로 잘라요. 남는 것이 없으면 값이 없어요.
std::optional<Segment> clipped(const Segment& segment, const MapCamera& camera, double margin)
{
    const QPointF delta = segment.to - segment.from;
    double t0 = 0;
    double t1 = 1;
    if (!clipAxis(segment.from.x(), delta.x(), -margin, camera.width + margin, t0, t1)) return std::nullopt;
    if (!clipAxis(segment.from.y(), delta.y(), -margin, camera.height + margin, t0, t1)) return std::nullopt;
    return Segment{t0 > 0 ? segment.from + t0 * delta : segment.from, t1 < 1 ? segment.from + t1 * delta : segment.to,
                   segment.fromCut || t0 > 0, segment.toCut || t1 < 1};
}
}
QList<ProjectedPoint> projectPoints(const MapView& view, const QList<MapPoint>& points, double minLength)
{
    const auto lens = lensOf(view);
    QList<ProjectedPoint> projected;
    projected.reserve(points.size());
    for (const auto& point : points) projected.append(drawnPoint(view, lens, point, minLength).at);
    return projected;
}
QList<QList<QPointF>> routePieces(const MapView& view, const QList<MapPoint>& points, double minLength, double margin)
{
    const auto lens = lensOf(view);
    const double nearDepth = kNearPlaneRatio * lens.k;
    QList<DrawnPoint> drawn;
    drawn.reserve(points.size());
    for (const auto& point : points) drawn.append(drawnPoint(view, lens, point, minLength));
    // 앞 끝은 기둥이 그려졌으면 참 높이, 아니면 땅의 카메라 점에서 잘라요. 뒤 끝은 늘 참 높이예요.
    const auto cutEnd = [&](qsizetype index, bool front) {
        const bool high = !front || drawn[index].pole;
        return cameraPoint(lens, points[index], high ? risePx(view.camera, points[index]) : 0);
    };
    const auto segmentOf = [&](qsizetype index) -> std::optional<Segment> {
        const bool first = drawn[index].depth > nearDepth;
        const bool second = drawn[index + 1].depth > nearDepth;
        if (first && second) return Segment{drawn[index].at.top, drawn[index + 1].at.top};
        if (!first && !second) return std::nullopt;
        const auto front = first ? index : index + 1;
        const auto behind = first ? index + 1 : index;
        const auto cut = cutAt(lens, cutEnd(front, true), cutEnd(behind, false), nearDepth);
        if (first) return Segment{drawn[front].at.top, cut, false, true};
        return Segment{cut, drawn[front].at.top, true, false};
    };
    QList<QList<QPointF>> pieces;
    bool open = false;
    for (qsizetype index = 0; index + 1 < points.size(); ++index) {
        const auto whole = segmentOf(index);
        const auto kept = whole ? clipped(*whole, view.camera, margin) : std::nullopt;
        if (!kept) {
            open = false;
            continue;
        }
        if (!open || kept->fromCut) pieces.append({kept->from});
        pieces.last().append(kept->to);
        open = !kept->toCut;
    }
    return pieces;
}
QPointF groundFor(const MapCamera& camera, QPointF top, double latitudeDeg, double heightM, double minLength)
{
    QPointF ground = top;
    for (int round = 0; round < kGroundRounds; ++round) {
        const auto offset = poleOffset(camera, ground.x(), ground.y(), latitudeDeg, heightM, minLength);
        const QPointF next = offset.valid ? top - QPointF(offset.dx, offset.dy) : top;
        const QPointF moved = next - ground;
        ground = next;
        if (std::hypot(moved.x(), moved.y()) < kGroundStepPx) break;
    }
    return ground;
}
MapFit fitPoints(const QList<MapPoint>& points, double width, double height, double margin, double minZoom, double maxZoom)
{
    if (points.isEmpty()) return {};
    // 경도는 첫 점에서 가까운 쪽으로 잰 차라 날짜 변경선을 넘는 상자도 맞아요.
    const double firstLon = points.first().lonDeg;
    double west = std::numeric_limits<double>::infinity();
    double east = -west;
    double top = west;
    double bottom = -west;
    for (const auto& point : points) {
        const double lon = std::remainder(point.lonDeg - firstLon, 360.0);
        const double y = mercatorOf(point.latDeg);
        west = std::min(west, lon);
        east = std::max(east, lon);
        top = std::min(top, y);
        bottom = std::max(bottom, y);
    }
    const double across = (east - west) / 360.0;
    const double down = bottom - top;
    const auto scaleFor = [margin](double size, double span) {
        return span > 0 ? std::max(size - 2 * margin, 1.0) / span : std::numeric_limits<double>::infinity();
    };
    const double scale = std::min(scaleFor(width, across), scaleFor(height, down));
    // 지도는 정수 확대만 쓰므로 내림해요. 상자의 크기가 0이면 잴 것이 없어 정한 확대를 써요.
    const double zoom = std::isfinite(scale) ? std::floor(std::log2(scale / kTileSize)) : kFitSingleZoom;
    return {true, qRadiansToDegrees(std::atan(std::sinh(std::numbers::pi * (1 - (top + bottom))))),
            std::remainder(firstLon + (west + east) / 2, 360.0), std::clamp(zoom, minZoom, maxZoom)};
}
}
