// [0.7.0 6.4] specs/features/0.7.0-mission-code.md
// [0.7.0 6.1-13~27 6.1-56~61 6.5-5~9] specs/features/0.7.0-mission.md
#include "MissionOverlay.h"
#include "Constants.h"
#include "MissionEditController.h"
#include "MissionEdits.h"
#include "MissionMarkModel.h"
#include "MissionRows.h"
#include "MissionText.h"
#include <kgc/vehicle/states/VehicleStates.h>
#include <algorithm>
#include <limits>
namespace kgc::mission {
namespace {
using kgc::map::MapPoint;
constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
bool writingOrReading(int state)
{
    return state == int(MissionListState::Reading) || state == int(MissionListState::Writing);
}
}
MissionOverlay::MissionOverlay(QQuickItem* parent)
    : QQuickItem(parent), marks_(new MissionMarkModel(this)), dots_(new MissionMarkModel(this)), handles_(new MissionMarkModel(this))
{
    connect(this, &MissionOverlay::viewChanged, this, &MissionOverlay::markView);
    connect(this, &MissionOverlay::sizesChanged, this, &MissionOverlay::markView);
    if (auto* controller = MissionEditController::instance()) {
        editor_ = &controller->editor();
        for (auto signal : {&MissionEditor::draftChanged, &MissionEditor::placesChanged, &MissionEditor::selectedChanged,
                            &MissionEditor::editingChanged, &MissionEditor::relationChanged, &MissionEditor::kindChanged})
            connect(editor_, signal, this, &MissionOverlay::markModel);
        connect(editor_, &MissionEditor::serviceChanged, this, &MissionOverlay::rebindService);
        rebindService();
    }
    polish();
}
void MissionOverlay::rebindService()
{
    for (const auto& link : std::as_const(serviceLinks_)) disconnect(link);
    serviceLinks_.clear();
    service_ = editor_ ? editor_->service() : nullptr;
    if (service_) {
        serviceLinks_.append(connect(service_, &MissionService::listChanged, this, &MissionOverlay::markModel));
        serviceLinks_.append(connect(service_, &MissionService::syncChanged, this, &MissionOverlay::markModel));
        serviceLinks_.append(connect(service_->vehicle().states(), &kgc::vehicle::states::VehicleStates::armingChanged, this,
                                     &MissionOverlay::markModel));
    }
    markModel();
}
void MissionOverlay::markModel()
{
    modelDirty_ = true;
    polish();
}
void MissionOverlay::markView()
{
    viewDirty_ = true;
    polish();
}
void MissionOverlay::geometryChange(const QRectF& now, const QRectF& before)
{
    QQuickItem::geometryChange(now, before);
    markView();
}
void MissionOverlay::fillModel() const
{
    input_ = OverlayInput{};
    dashed_ = false;
    if (!editor_) return;
    const MissionEditor& editor = *editor_;
    input_.entries = editor.draft().entries;
    input_.rows = editor.rows();
    input_.places = editor.places();
    input_.home = editor.home();
    input_.homeOwned = editor.homeOwned();
    input_.selectedId = editor.selectedId();
    input_.editing = editor.editing();
    input_.relativeTakeoff = relativeTakeoff(editor.rules(), editor.kind().vehicleClass);
    const MissionService* service = editor.service();
    if (!service) return;
    const DraftRelation relation = editor.relation();
    const auto sync = service->sync();
    // 모름인 동안 보내거나 받는 중이면 직전의 "다름" 그림을 이어 그려 점선이 먼저 실선이 되지 않게 해요(6.1-57).
    input_.differs = relation == DraftRelation::Differs
        || (relation == DraftRelation::Unknown && writingOrReading(sync.state) && editor.starred());
    if (input_.differs) input_.vehiclePlaces = editor.vehiclePlaces();
    const bool listed = relation == DraftRelation::Same || relation == DraftRelation::Differs;
    if (listed && service->vehicle().states()->arming().armed && sync.total == sync.count) input_.currentRow = sync.currentRow;
    dashed_ = relation != DraftRelation::Same;
}
void MissionOverlay::compute() const
{
    if (!modelDirty_ && !viewDirty_) return;
    if (modelDirty_) fillModel();
    input_.view = {{width(), height(), tilt_, fieldOfView_, zoom_}, center_.latitude(), center_.longitude()};
    input_.sizes = {poleMinLength_, handleMinLength_, arrowSize_, kClipMarginPx};
    shapes_ = overlayShapes(input_);
    modelDirty_ = viewDirty_ = false;
    published_ = false;
}
void MissionOverlay::updatePolish()
{
    compute();
    if (published_) return;
    published_ = true;
    drawn_ = shapes_;
    drawnDashed_ = dashed_;
    marks_->set(drawn_.marks);
    dots_->set(drawn_.dots);
    QList<OverlayMark> handles;
    handles.reserve(drawn_.handles.size());
    for (const OverlayHandle& handle : std::as_const(drawn_.handles)) {
        OverlayMark mark;
        mark.id = handle.beforeId;
        mark.at = handle.at;
        mark.shown = true;
        handles.append(mark);
    }
    handles_->set(handles);
    emit shapesChanged();
}
bool MissionOverlay::contains(const QPointF& point) const
{
    return markAt(point, false) != 0 || markAt(point, true) != 0 || handleAt(point) != 0;
}
int MissionOverlay::markAt(QPointF point, bool drag) const
{
    compute();
    const int index = markIndexAt(shapes_, point, markRadius_, drag);
    return index >= 0 ? shapes_.marks.at(index).id : 0;
}
int MissionOverlay::handleAt(QPointF point) const
{
    compute();
    const int index = handleIndexAt(shapes_, point, handleRadius_);
    return index >= 0 ? shapes_.handles.at(index).beforeId : 0;
}
QPointF MissionOverlay::markPosition(int id) const
{
    compute();
    for (const OverlayMark& mark : std::as_const(shapes_.marks))
        if (mark.id == id) return mark.at;
    return {};
}
QPointF MissionOverlay::handlePosition(int beforeId) const
{
    compute();
    for (const OverlayHandle& handle : std::as_const(shapes_.handles))
        if (handle.beforeId == beforeId) return handle.at;
    return {};
}
QPointF MissionOverlay::groundPoint(QPointF mark, int id, int beforeId) const
{
    compute();
    if (!(tilt_ > 0)) return mark;
    const auto& camera = input_.view.camera;
    if (id > 0) {
        const int index = indexOfId(input_.entries, id);
        if (index < 0) return mark;
        const RowPlace place = input_.places.value(index);
        return kgc::map::groundFor(camera, mark, place.latDeg, place.heightM, poleMinLength_);
    }
    if (id != 0) return mark;
    // 손잡이로 넣을 줄은 아직 자리가 없어 보는 곳 가운데의 위도와, 그 자리에서 물려받을 고도로 셈해요.
    const int before = indexOfId(input_.entries, beforeId);
    if (before < 0) return mark;
    const double heightM = inheritedAltitude(input_.entries, handleIndex(input_.rows, before));
    return kgc::map::groundFor(camera, mark, center_.latitude(), heightM, poleMinLength_);
}
QVariantMap MissionOverlay::viewFit(double minZoom, double maxZoom) const
{
    if (!editor_ || width() <= 0 || height() <= 0) return {};
    QList<MapPoint> points;
    const QList<RowPlace> places = editor_->places();
    for (const RowPlace& place : places)
        if (place.known) points.append({place.latDeg, place.lonDeg, kNaN});
    const PlanPlace home = editor_->home();
    if (home.known()) points.append({home.latDeg, home.lonDeg, kNaN});
    if (points.isEmpty()) return {};
    const kgc::map::MapView view{{width(), height(), tilt_, fieldOfView_, zoom_}, center_.latitude(), center_.longitude()};
    const auto projected = kgc::map::projectPoints(view, points, poleMinLength_);
    const bool visible = std::any_of(projected.cbegin(), projected.cend(), [this](const kgc::map::ProjectedPoint& point) {
        return point.ahead && point.ground.x() >= 0 && point.ground.x() <= width() && point.ground.y() >= 0
            && point.ground.y() <= height();
    });
    if (visible) return {};
    const auto fit = kgc::map::fitPoints(points, width(), height(), kFitMarginPx, minZoom, std::min(maxZoom, kFitMaxZoom));
    if (!fit.valid) return {};
    return {{QStringLiteral("center"), QVariant::fromValue(QGeoCoordinate(fit.centerLatDeg, fit.centerLonDeg))},
            {QStringLiteral("zoom"), fit.zoom}};
}
bool MissionOverlay::dashed() const { return drawnDashed_; }
QVariant MissionOverlay::line() const { return QVariant::fromValue(drawn_.line); }
QVariant MissionOverlay::flown() const { return QVariant::fromValue(drawn_.flown); }
QVariant MissionOverlay::toHome() const { return QVariant::fromValue(drawn_.toHome); }
QVariant MissionOverlay::poles() const { return QVariant::fromValue(drawn_.poles); }
QVariant MissionOverlay::arrows() const { return QVariant::fromValue(drawn_.arrows); }
QVariant MissionOverlay::vehicleLine() const { return QVariant::fromValue(drawn_.vehicleLine); }
QAbstractItemModel* MissionOverlay::marks() const { return marks_; }
QAbstractItemModel* MissionOverlay::dots() const { return dots_; }
QAbstractItemModel* MissionOverlay::handles() const { return handles_; }
}
