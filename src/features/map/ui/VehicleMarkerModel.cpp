// [0.6.2 5.3 T3 T4 T5 T6 T7 T9] specs/features/0.6.2-vehicle-motion.md
// [0.6.1 5.6 T7] specs/features/0.6.1-map-tilt.md
// [0.6.0 5.9 T26] specs/features/0.6.0-fly.md
// [0.5.0 5.6.9 T18 T20] specs/features/0.5.0-map.md
#include "VehicleMarkerModel.h"
#include "Trail.h"
#include <kgc/vehicle/registry/VehicleRegistry.h>
#include <kgc/vehicle/states/VehicleStates.h>
#include <cmath>
#include <limits>
namespace kgc::map {
using kgc::vehicle::registry::Vehicle;
using kgc::vehicle::registry::VehicleRegistry;
using kgc::vehicle::states::VehicleStates;
namespace {
enum Role {
    Sysid = Qt::UserRole + 1, Coordinate, Heading, Active, HomeCoordinate, HasHome, HasPosition, AltitudeText, AltitudeRelM, Landed,
    ShownCoordinate, ShownHeightM, ShownHeading
};
// 자세의 yaw가 먼저이고, 없으면 위치의 기수 방향, 그것도 없으면 위(0°)예요.
double headingOf(const VehicleStates& states)
{
    const double yaw = states.attitude().yawDeg;
    if (std::isfinite(yaw)) return yaw;
    const double heading = states.position().headingDeg;
    return std::isfinite(heading) ? heading : 0.0;
}
// 값이 바뀌었는지예요. 둘 다 모르는 값(NaN)이면 바뀌지 않은 것으로 봐요.
bool differs(double a, double b) { return a != b && !(std::isnan(a) && std::isnan(b)); }
}
VehicleMarkerModel::VehicleMarkerModel(VehicleRegistry& registry, QObject* parent)
    : QAbstractListModel(parent), registry_(registry)
{
    clock_.start();
    for (const auto& vehicle : registry_.vehicles()) {
        if (vehicle) add(vehicle);
    }
    connect(&registry_, &VehicleRegistry::vehicleAdded, this, &VehicleMarkerModel::add);
    connect(&registry_, &VehicleRegistry::vehicleRemoved, this, &VehicleMarkerModel::remove);
    connect(&registry_, &VehicleRegistry::activeChanged, this, [this] {
        if (!rows_.isEmpty()) emit dataChanged(index(0), index(int(rows_.size()) - 1), {Active});
    });
}
int VehicleMarkerModel::rowCount(const QModelIndex& parent) const { return parent.isValid() ? 0 : int(rows_.size()); }
QVariant VehicleMarkerModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= rows_.size() || !rows_[index.row()].vehicle) return {};
    const Row& row = rows_[index.row()];
    const Vehicle* vehicle = row.vehicle;
    const auto* states = vehicle->states();
    const auto position = states->position();
    switch (role) {
    case Sysid: return vehicle->sysid();
    case Coordinate: return QVariant::fromValue(QGeoCoordinate(position.latDeg, position.lonDeg));
    case Heading: return headingOf(*states);
    case Active: return vehicle == registry_.active();
    case HomeCoordinate: return QVariant::fromValue(QGeoCoordinate(position.homeLatDeg, position.homeLonDeg));
    case HasHome: return isMapPosition(position.homeLatDeg, position.homeLonDeg);
    case HasPosition: return isMapPosition(position.latDeg, position.lonDeg);
    // 홈 기준 고도를 정수 m로 반올림한 글이에요(번역하지 않아요). 모르면 빈 값이라 글이 숨어요.
    case AltitudeText: return std::isfinite(position.altRelM) ? QStringLiteral("%1 m").arg(qRound(position.altRelM)) : QString();
    // 기둥 높이에 쓰는 숫자 고도예요. 모르면 NaN 그대로라 기둥을 그리지 않아요.
    case AltitudeRelM: return position.altRelM;
    // 착륙 상태가 땅(1)일 때만 참이에요. 모름(−1·0)·공중·이륙 중·착륙 중은 거짓이라 0.5 m 규칙을 따라요.
    case Landed: return states->flight().landedState == 1;
    case ShownCoordinate: return QVariant::fromValue(QGeoCoordinate(row.shown.latDeg, row.shown.lonDeg));
    case ShownHeightM: return row.shown.heightM;
    case ShownHeading: return row.shownHeading;
    default: return {};
    }
}
QHash<int, QByteArray> VehicleMarkerModel::roleNames() const
{
    return {{Sysid, "sysid"}, {Coordinate, "coordinate"}, {Heading, "heading"}, {Active, "active"},
            {HomeCoordinate, "homeCoordinate"}, {HasHome, "hasHome"}, {HasPosition, "hasPosition"},
            {AltitudeText, "altitudeText"}, {AltitudeRelM, "altitudeRelM"}, {Landed, "landed"},
            {ShownCoordinate, "shownCoordinate"}, {ShownHeightM, "shownHeightM"}, {ShownHeading, "shownHeading"}};
}
void VehicleMarkerModel::advance()
{
    const qint64 nowMs = clock_.elapsed();
    bool moving = false;
    for (int at = 0; at < rows_.size(); ++at) {
        if (!rows_[at].vehicle) continue;
        publish(at, nowMs);
        moving = moving || isMoving(rows_[at].track, nowMs) || isTurning(rows_[at].turn, nowMs);
    }
    setMoving(moving);
}
QGeoCoordinate VehicleMarkerModel::shownOf(int sysid) const
{
    const int at = rowOf(sysid);
    return at < 0 ? QGeoCoordinate() : QGeoCoordinate(rows_[at].shown.latDeg, rows_[at].shown.lonDeg);
}
void VehicleMarkerModel::holdTrailPoint(int sysid, const QGeoCoordinate& coordinate)
{
    // 궤적 책이 이 목록보다 먼저 positionChanged를 들으므로 점이 먼저 오고 그 위치가 뒤에 와요.
    const int at = rowOf(sysid);
    if (at >= 0) rows_[at].held.append({clock_.elapsed(), coordinate});
}
int VehicleMarkerModel::heldOf(int sysid) const
{
    const int at = rowOf(sysid);
    return at < 0 ? 0 : int(rows_[at].held.size());
}
void VehicleMarkerModel::dropHeld()
{
    for (auto& row : rows_) row.held.clear();
}
void VehicleMarkerModel::add(Vehicle* vehicle)
{
    // 등록부의 기체 목록은 sysid 순서라서 같은 순서로 끼워 넣어요.
    int row = 0;
    while (row < rows_.size() && rows_[row].vehicle && rows_[row].vehicle->sysid() < vehicle->sysid()) ++row;
    beginInsertRows({}, row, row);
    rows_.insert(row, Row{vehicle});
    endInsertRows();
    receive(vehicle);
    auto* states = vehicle->states();
    connect(states, &VehicleStates::positionChanged, this, [this, vehicle] {
        changed(vehicle, {Coordinate, Heading, HomeCoordinate, HasHome, HasPosition, AltitudeText, AltitudeRelM});
        receive(vehicle);
    });
    connect(states, &VehicleStates::attitudeChanged, this, [this, vehicle] {
        changed(vehicle, {Heading});
        receive(vehicle);
    });
    // 역할 목록에 Landed가 있어야 기둥이 착륙·이륙을 따라가요.
    connect(states, &VehicleStates::flightChanged, this, [this, vehicle] { changed(vehicle, {Landed}); });
}
void VehicleMarkerModel::remove(Vehicle* vehicle)
{
    vehicle->states()->disconnect(this);
    const int row = rowOf(vehicle->sysid());
    if (row < 0) return;
    beginRemoveRows({}, row, row);
    rows_.removeAt(row);
    endRemoveRows();
}
void VehicleMarkerModel::changed(const Vehicle* vehicle, const QList<int>& roles)
{
    const int row = rowOf(vehicle->sysid());
    if (row >= 0) emit dataChanged(index(row), index(row), roles);
}
int VehicleMarkerModel::rowOf(int sysid) const
{
    for (int at = 0; at < rows_.size(); ++at) {
        if (rows_[at].vehicle && rows_[at].vehicle->sysid() == sysid) return at;
    }
    return -1;
}
void VehicleMarkerModel::receive(const Vehicle* vehicle)
{
    const int at = rowOf(vehicle->sysid());
    if (at < 0) return;
    Row& row = rows_[at];
    const auto* states = vehicle->states();
    const auto position = states->position();
    const bool known = isMapPosition(position.latDeg, position.lonDeg);
    // 위치 없음((0, 0)·NaN)은 모르는 자리로 넘겨, 돌아온 위치를 이어 그리지 않고 바로 옮기게 해요.
    const MotionPose fix{known ? position.latDeg : std::numeric_limits<double>::quiet_NaN(),
                         known ? position.lonDeg : std::numeric_limits<double>::quiet_NaN(), position.altRelM};
    const qint64 nowMs = clock_.elapsed();
    const bool glide = glides(states->arming().armed, position.groundSpeedMs);
    // 같은 자리·같은 기수는 순수 함수가 그대로 두므로 위치와 자세 신호가 이 함수를 같이 불러요.
    row.track = trackFix(row.track, fix, glide, nowMs);
    row.turn = trackTurn(row.turn, headingOf(*states), glide, nowMs);
    if (isMoving(row.track, nowMs) || isTurning(row.turn, nowMs)) setMoving(true);
    publish(at, nowMs);
}
// 그릴 값을 바꾸는 곳은 여기뿐이에요. 표식(역할)과 따라가기(shownChanged)가 같은 사건에서 같은 값을 봐요.
void VehicleMarkerModel::publish(int at, qint64 nowMs)
{
    Row& row = rows_[at];
    const MotionPose shown = shownAt(row.track, nowMs);
    const double shownHeading = shownTurn(row.turn, nowMs);
    QList<int> roles;
    if (differs(shown.latDeg, row.shown.latDeg) || differs(shown.lonDeg, row.shown.lonDeg)) roles.append(ShownCoordinate);
    if (differs(shown.heightM, row.shown.heightM)) roles.append(ShownHeightM);
    if (differs(shownHeading, row.shownHeading)) roles.append(ShownHeading);
    row.shown = shown;
    row.shownHeading = shownHeading;
    if (!roles.isEmpty()) emit dataChanged(index(at), index(at), roles);
    if (roles.contains(ShownCoordinate)) emit shownChanged(row.vehicle->sysid());
    // 궤적 점은 그린 기체가 닿을 때 내보내요. 그래서 선이 그린 기체보다 앞서지 않아요.
    while (!row.held.isEmpty() && trailReached(row.track, row.held.constFirst().atMs, nowMs))
        emit trailPointReached(row.vehicle->sysid(), row.held.takeFirst().coordinate);
}
void VehicleMarkerModel::setMoving(bool moving)
{
    if (moving == moving_) return;
    moving_ = moving;
    emit movingChanged();
}
}
