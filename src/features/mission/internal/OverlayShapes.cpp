// [0.7.0 6.3 T12] specs/features/0.7.0-mission-code.md
#include "OverlayShapes.h"
#include "Constants.h"
#include "MissionRows.h"
#include <kgc/comm/mavlink/Mavlink.h>
#include <cmath>
#include <limits>
#include <optional>
#include <tuple>
namespace kgc::mission {
namespace {
using kgc::map::MapPoint;
using kgc::map::ProjectedPoint;
constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
// 자리를 모르는 줄은 NaN 점이라 투영이 카메라 뒤(앞에 있지 않은 점)로 돌려줘요.
MapPoint pointOf(const RowPlace& place)
{
    return place.known ? MapPoint{place.latDeg, place.lonDeg, place.heightM} : MapPoint{kNaN, kNaN, kNaN};
}
QList<MapPoint> pointsOf(const QList<RowPlace>& places)
{
    QList<MapPoint> points;
    points.reserve(places.size());
    for (const RowPlace& place : places) points.append(pointOf(place));
    return points;
}
// R2·R3: 그린 자리와 땅 점, 보이는지와 기둥 위인지예요. 기둥이 없으면 투영이 꼭대기를 땅 점 그대로 주므로 수 그대로 견줘요.
void placeMark(OverlayMark& mark, const ProjectedPoint& projected, bool known)
{
    if (projected.ahead) {
        mark.at = projected.top;
        mark.ground = projected.ground;
    }
    mark.shown = known && projected.ahead;
    mark.lifted = mark.shown && (mark.at.x() != mark.ground.x() || mark.at.y() != mark.ground.y());
}
double lengthOf(QPointF vector) { return std::hypot(vector.x(), vector.y()); }
// R5: 진행 중의 지금 항목이 고른 줄보다 먼저이고, 지나간 줄은 고른 줄 다음이에요.
MarkState stateOf(int number, bool selected, int currentRow)
{
    if (currentRow > 0 && number == currentRow) return MarkState::Current;
    if (selected) return MarkState::Selected;
    if (currentRow > 0 && number < currentRow) return MarkState::Flown;
    return MarkState::Normal;
}
// R1~R5b: 초안 줄 하나의 표식이에요. runningRow는 진행 중일 때만 0보다 커요.
OverlayMark rowMark(const OverlayInput& input, int index, const ProjectedPoint& projected, int runningRow)
{
    const MissionEntry& entry = input.entries.at(index);
    const RowPlace place = input.places.value(index);
    OverlayMark mark;
    mark.id = entry.id;
    mark.number = index + 1;
    mark.kind = input.rows.kinds.value(index, RowKind::Other);
    mark.draggable = place.draggable;
    mark.automatic = place.automatic;
    mark.selected = entry.id == input.selectedId;
    placeMark(mark, projected, place.known);
    const bool altitudeShown = altitudeEditable(entry, mark.kind) || (mark.kind == RowKind::Takeoff && input.relativeTakeoff);
    mark.altitudeM = altitudeShown ? entry.item.param7 : kNaN;
    mark.state = stateOf(mark.number, mark.selected, runningRow);
    // 홈 색 고리는 H와 수 그대로 같은 자동 이륙이 보통·지나감일 때뿐이에요.
    mark.atHome = mark.kind == RowKind::Takeoff && mark.automatic && place.known && input.home.known()
        && place.latDeg == input.home.latDeg && place.lonDeg == input.home.lonDeg
        && (mark.state == MarkState::Normal || mark.state == MarkState::Flown);
    return mark;
}
// R6: 편집기가 그리는 H예요. 땅 점에 놓이고 기둥이 없어요.
OverlayMark homeMark(const ProjectedPoint& projected)
{
    OverlayMark mark;
    mark.id = kHomeRow;
    mark.draggable = true;
    if (projected.ahead) mark.at = mark.ground = projected.ground;
    mark.shown = projected.ahead;
    return mark;
}
// R11: 구간 하나의 화살표 세모예요. 가운데가 여백 밖이면 없어요.
std::optional<QList<QPointF>> arrowOf(const OverlayInput& input, QPointF from, QPointF to)
{
    const double size = input.sizes.arrowSize;
    const QPointF delta = to - from;
    const double length = lengthOf(delta);
    if (!(length >= 4 * size)) return std::nullopt;
    const QPointF middle = from + 0.72 * delta;
    const auto& camera = input.view.camera;
    const double margin = input.sizes.clipMargin;
    if (middle.x() < -margin || middle.x() > camera.width + margin || middle.y() < -margin || middle.y() > camera.height + margin)
        return std::nullopt;
    const QPointF along = delta / length;
    const QPointF across(-along.y(), along.x());
    return QList<QPointF>{middle - along * size + across * size, middle + along * size, middle - along * size - across * size};
}
// R8~R12: 경로 줄을 이은 선, 지나간 구간, RTL 점선, 화살표, 손잡이예요.
void addRoute(const OverlayInput& input, const QList<MapPoint>& points, const QList<ProjectedPoint>& projected, OverlayShapes& shapes)
{
    QList<int> path;
    for (int i = 0; i < input.entries.size(); ++i) {
        const RowPlace place = input.places.value(i);
        if (place.known && place.onPath) path.append(i);
    }
    const bool running = !input.differs && input.currentRow > 0;
    int split = -1;   // 번호 < currentRow인 마지막 경로 줄의 path 자리예요
    for (int k = 0; running && k < path.size(); ++k)
        if (path.at(k) + 1 < input.currentRow) split = k;
    QList<MapPoint> flown;
    QList<MapPoint> line;
    for (int k = 0; k < path.size(); ++k) {
        if (k <= split) flown.append(points.at(path.at(k)));
        if (k >= split) line.append(points.at(path.at(k)));
    }
    const auto& sizes = input.sizes;
    shapes.flown = kgc::map::routePieces(input.view, flown, sizes.poleMinLength, sizes.clipMargin);
    shapes.line = kgc::map::routePieces(input.view, line, sizes.poleMinLength, sizes.clipMargin);
    const bool rtlEnd = !input.entries.isEmpty() && input.rows.kinds.value(input.entries.size() - 1) == RowKind::End
        && input.entries.last().item.command == MAV_CMD_NAV_RETURN_TO_LAUNCH;
    if (rtlEnd && input.home.known() && !path.isEmpty()) {
        const QList<MapPoint> toHome{points.at(path.last()), MapPoint{input.home.latDeg, input.home.lonDeg, kNaN}};
        shapes.toHome = kgc::map::routePieces(input.view, toHome, sizes.poleMinLength, sizes.clipMargin);
    }
    for (int k = 0; k + 1 < path.size(); ++k) {
        const ProjectedPoint& from = projected.at(path.at(k));
        const ProjectedPoint& to = projected.at(path.at(k + 1));
        if (!from.ahead || !to.ahead) continue;
        if (k >= split) {
            if (const auto arrow = arrowOf(input, from.top, to.top)) shapes.arrows.append(*arrow);
        }
        if (input.editing && lengthOf(to.top - from.top) > sizes.handleMinLength)
            shapes.handles.append({input.entries.at(path.at(k + 1)).id, (from.top + to.top) / 2});
    }
}
// R13: 기체 목록의 점과 선이에요. 번호·고도 글·기둥이 없어요.
void addVehicle(const OverlayInput& input, OverlayShapes& shapes)
{
    const QList<MapPoint> points = pointsOf(input.vehiclePlaces);
    const auto projected = kgc::map::projectPoints(input.view, points, input.sizes.poleMinLength);
    QList<MapPoint> route;
    for (int i = 0; i < input.vehiclePlaces.size(); ++i) {
        const RowPlace& place = input.vehiclePlaces.at(i);
        OverlayMark dot;
        dot.id = dot.number = i + 1;
        placeMark(dot, projected.at(i), place.known);
        dot.state = dot.number == input.currentRow ? MarkState::Current : MarkState::Normal;
        shapes.dots.append(dot);
        if (place.known && place.onPath) route.append(points.at(i));
    }
    shapes.vehicleLine = kgc::map::routePieces(input.view, route, input.sizes.poleMinLength, input.sizes.clipMargin);
}
// N3: 겹친 후보끼리 끌 수 있는 것, 고른 것, 자기 자리 차례로 견줘요(같으면 뒤의 것).
std::tuple<bool, bool, bool> rankOf(const OverlayMark& mark) { return {mark.draggable, mark.selected, !mark.automatic}; }
}
OverlayShapes overlayShapes(const OverlayInput& input)
{
    OverlayShapes shapes;
    QList<MapPoint> points = pointsOf(input.places);
    points.resize(input.entries.size(), MapPoint{kNaN, kNaN, kNaN});
    points.append(MapPoint{input.home.latDeg, input.home.lonDeg, kNaN});
    const auto projected = kgc::map::projectPoints(input.view, points, input.sizes.poleMinLength);
    if (input.homeOwned && input.home.known()) shapes.marks.append(homeMark(projected.last()));
    const int runningRow = !input.differs ? input.currentRow : 0;
    for (int i = 0; i < input.entries.size(); ++i) shapes.marks.append(rowMark(input, i, projected.at(i), runningRow));
    for (const OverlayMark& mark : std::as_const(shapes.marks))
        if (mark.shown && mark.lifted) shapes.poles.append({mark.ground, mark.at});
    addRoute(input, points, projected, shapes);
    if (input.differs) addVehicle(input, shapes);
    return shapes;
}
int markIndexAt(const OverlayShapes& shapes, QPointF at, double radius, bool drag)
{
    const auto candidate = [&](const OverlayMark& mark) {
        return mark.id > 0 && mark.shown && (!drag || mark.draggable) && lengthOf(mark.at - at) <= radius;
    };
    int best = -1;
    double nearest = std::numeric_limits<double>::infinity();
    for (int i = 0; i < shapes.marks.size(); ++i) {
        const OverlayMark& mark = shapes.marks.at(i);
        if (!candidate(mark)) continue;
        const double distance = lengthOf(mark.at - at);
        if (distance <= nearest) {
            best = i;
            nearest = distance;
        }
    }
    if (best < 0) {
        // N4: 줄 표식이 없을 때 끌기만 보이는 H를 잡아요.
        for (int i = 0; drag && i < shapes.marks.size(); ++i) {
            const OverlayMark& mark = shapes.marks.at(i);
            if (mark.id == kHomeRow && mark.shown && lengthOf(mark.at - at) <= radius) return i;
        }
        return -1;
    }
    int chosen = best;
    for (int i = 0; i < shapes.marks.size(); ++i) {
        const OverlayMark& mark = shapes.marks.at(i);
        if (!candidate(mark) || lengthOf(mark.at - at) > nearest + kMarkTiePx) continue;
        if (rankOf(mark) >= rankOf(shapes.marks.at(chosen))) chosen = i;
    }
    return chosen;
}
int handleIndexAt(const OverlayShapes& shapes, QPointF at, double radius)
{
    int best = -1;
    double nearest = std::numeric_limits<double>::infinity();
    for (int i = 0; i < shapes.handles.size(); ++i) {
        const double distance = lengthOf(shapes.handles.at(i).at - at);
        if (distance <= radius && distance <= nearest) {
            best = i;
            nearest = distance;
        }
    }
    return best;
}
}
