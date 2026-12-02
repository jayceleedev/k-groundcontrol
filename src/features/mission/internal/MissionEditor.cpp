// [0.7.0 4.10 4.11 4.12] specs/features/0.7.0-mission-code.md
// [0.7.0 6.4] specs/features/0.7.0-mission.md
#include "MissionEditorPrivate.h"
#include "MissionEdits.h"
#include "MissionIds.h"
#include "MissionRows.h"
#include "MissionStats.h"
#include <kgc/comm/mavlink/Mavlink.h>
#include <kgc/vehicle/firmware/FirmwarePluginFactory.h>
#include <kgc/vehicle/firmware/MissionRules.h>
#include <kgc/vehicle/registry/VehicleRegistry.h>
#include <kgc/vehicle/states/VehicleStates.h>
#include <QCoreApplication>
#include <QFileInfo>
namespace kgc::mission {
namespace {
using kgc::vehicle::firmware::VehicleClass;
constexpr double kUnknown = std::numeric_limits<double>::quiet_NaN();
// 칸마다 견주고 NaN끼리는 같다고 봐요(모르는 자리끼리 같아요).
bool samePlanPlace(const PlanPlace& a, const PlanPlace& b)
{
    return sameNumber(a.latDeg, b.latDeg) && sameNumber(a.lonDeg, b.lonDeg) && sameNumber(a.altAmslM, b.altAmslM);
}
bool sameRowPlaces(const QList<RowPlace>& a, const QList<RowPlace>& b)
{
    if (a.size() != b.size()) return false;
    for (qsizetype i = 0; i < a.size(); ++i) {
        const RowPlace& left = a.at(i);
        const RowPlace& right = b.at(i);
        if (left.known != right.known || left.onPath != right.onPath || left.draggable != right.draggable
            || left.automatic != right.automatic || !sameNumber(left.latDeg, right.latDeg)
            || !sameNumber(left.lonDeg, right.lonDeg) || !sameNumber(left.heightM, right.heightM))
            return false;
    }
    return true;
}
}
MissionEditor::Private::Private(MissionEditor& self, kgc::vehicle::registry::VehicleRegistry& registry) : q(self), vehicles(registry)
{
    // 앱을 켜면 첫 펌웨어(ArduPilot)의 멀티콥터예요(기능 스펙 6.1-49).
    draft.kind = {kgc::vehicle::firmware::FirmwarePluginFactory::choices().value(0).autopilot, VehicleClass::Multicopter};
    draft.document.id = nextMissionId();
    draft.document.savedKind = draft.kind;
    lastClass = draft.kind.vehicleClass;
}
const kgc::vehicle::firmware::MissionRules& MissionEditor::Private::rulesOf(std::uint8_t autopilot) const
{
    auto& plugin = plugins[autopilot];
    if (!plugin) plugin = kgc::vehicle::firmware::FirmwarePluginFactory::create(autopilot);
    return plugin->missionRules();
}
std::optional<double> MissionEditor::Private::landingValue() const
{
    return service ? service->landingValue() : std::nullopt;
}
MissionEditor::Private::Seen MissionEditor::Private::seen() const
{
    return {selected, q.kind(), warning, home, takeoffHome, places};
}
bool MissionEditor::Private::placesMoved(const Seen& before) const
{
    return before.home.owned != home.owned || !samePlanPlace(before.home.place, home.place)
        || !samePlanPlace(before.takeoffHome, takeoffHome) || !sameRowPlaces(before.places, places);
}
// 고침의 ⑦: 늘 내는 신호 다음에 바뀐 것만 알려요.
void MissionEditor::Private::announce(const Seen& before, bool steps)
{
    if (steps) emit q.historyChanged();
    emit q.draftChanged();
    if (before.selected != selected) emit q.selectedChanged();
    if (!(before.kind == q.kind())) emit q.kindChanged();
    if (!(before.warning == warning)) emit q.warningChanged();
    if (placesMoved(before)) emit q.placesChanged();
}
// §4.12 1~4: 줄 셈, H, 계획 홈, 이륙 H와 기수, 착륙 줄의 점, 둘째 자리 표시, 자리와 경고를 다시 셈해요.
// 착륙 점이나 자리 표시로 초안의 줄이 바뀌었으면 참이에요(밖의 사건이면 부르는 쪽이 draftChanged를 내요).
bool MissionEditor::Private::recompute()
{
    const MissionKind kind = q.kind();
    const auto& rules = rulesOf(kind.autopilot);
    rows = missionRows(draft.entries, rules.takeoffCommand(kind.vehicleClass));
    HomeInput input;
    input.hasVehicle = service != nullptr;
    double yawDeg = kUnknown;
    if (service) {
        const auto* states = service->vehicle().states();
        const auto position = states->position();
        input.armed = states->arming().armed;
        input.vehicle = {position.latDeg, position.lonDeg, position.altAmslM};
        input.vehicleHome = {position.homeLatDeg, position.homeLonDeg, position.homeAltAmslM};
        yawDeg = states->attitude().yawDeg;
    }
    input.planned = draft.plannedHome;
    input.inUse = home.place;
    input.firstPoint = firstPoint(draft.entries);
    home = planHome(input);
    // planHome과 같은 차례로 갈래를 정해요. ①·③의 흔들림 막기는 자리만 바꾸고 갈래는 바꾸지 않아요.
    if (input.hasVehicle && !input.armed && input.vehicle.known()) source = HomeSource::VehicleSpot;
    else if (input.hasVehicle && input.vehicleHome.known()) source = HomeSource::VehicleHome;
    else if (input.hasVehicle && input.vehicle.known()) source = HomeSource::FlyingSpot;
    else if (home.fromFirstPoint) source = HomeSource::BesideFirst;
    else source = home.owned ? HomeSource::Planned : HomeSource::None;
    if (home.fromFirstPoint) {
        // 첫 점 옆의 H는 계획 홈이 되지만 단계도 "저장 안 됨"도 아니라서 저장한 때 값과 모든 단계에도 적어요.
        draft.plannedHome = draft.document.savedHome = home.place;
        history.rebase(draft.document.id, home.place, std::nullopt);
        if (drag.id != 0) drag.start.plannedHome = home.place;
    }
    followTakeoffHome(input.armed, yawDeg);
    bool changed = false;
    if (source != HomeSource::FlyingSpot) {
        // ③인 동안은 앞 셈의 앎과 모름이 남아요(나는 기체의 위치는 착륙 점이 되지 않아요).
        const bool known = home.place.known();
        if (!homeKnown && known && lastClass != VehicleClass::Multicopter && kind.vehicleClass != VehicleClass::Multicopter)
            changed = giveLandingPoints(kind);
        homeKnown = known;
    }
    lastClass = kind.vehicleClass;
    if (markPending && (source == HomeSource::VehicleSpot || source == HomeSource::VehicleHome)) changed = markAgain() || changed;
    if (changed) rows = missionRows(draft.entries, rules.takeoffCommand(kind.vehicleClass));
    places = rowPlaces(draft.entries, rows, {rules, kind.vehicleClass, home.place, takeoffHome, headingDeg});
    warning = rowWarning(draft.entries, rows, rules, kind.vehicleClass, landingValue());
    if (service && service->classKnown()) vehicleKind = service->kind();
    keepSelection();
    return changed;
}
// §4.12 3: 이 기체의 H를 ①·②로 처음 볼 때까지는 H를 따르고(③~⑥도), 그 뒤에는 시동이 꺼진 ①~③일 때만 따라요.
void MissionEditor::Private::followTakeoffHome(bool armed, double yawDeg)
{
    if (!service) {
        takeoffHome = home.place;
        headingDeg = kUnknown;
        return;
    }
    const bool vehicleHome = source == HomeSource::VehicleSpot || source == HomeSource::VehicleHome;
    const bool follows = !homeSeen || ((vehicleHome || source == HomeSource::FlyingSpot) && !armed);
    if (!follows) return;
    takeoffHome = home.place;
    headingDeg = yawDeg;
    if (vehicleHome) homeSeen = true;
}
// §4.12 4: H를 처음 알면 고정익·VTOL의 자동 착륙 줄에 그 점을 줘요. 초안·저장한 때의 목록·같은 문서의 단계·시작 때 초안을
// 저마다 보고(기체가 종류를 주지 않으면 그 목록의 종류가 멀티콥터인 것은 빼요), 단계도 "저장 안 됨"도 아니에요.
bool MissionEditor::Private::giveLandingPoints(const MissionKind& kind)
{
    const bool fromVehicle = q.kindFromVehicle();
    const PlanPlace point = home.place;
    const auto give = [this, point](QList<MissionEntry>& entries, const MissionKind& listKind) {
        if (listKind.vehicleClass == VehicleClass::Multicopter || entries.isEmpty()) return false;
        const MissionEntry& last = entries.last();
        const std::uint16_t command = last.item.command;
        if ((command != MAV_CMD_NAV_LAND && command != MAV_CMD_NAV_VTOL_LAND) || last.ownPlace || last.fromVehicle) return false;
        const MissionRows listRows = missionRows(entries, rulesOf(listKind.autopilot).takeoffCommand(listKind.vehicleClass));
        if (listRows.kinds.last() != RowKind::End) return false;
        return setEndCommand(entries, listRows, command, listKind.vehicleClass, point);
    };
    const auto own = [fromVehicle, kind](const MissionKind& listKind) { return fromVehicle ? kind : listKind; };
    const bool changed = give(draft.entries, kind);
    give(draft.document.savedEntries, own(draft.document.savedKind));
    history.rebase(draft.document.id, [&](QList<MissionEntry>& entries, const MissionKind& stepKind) { give(entries, own(stepKind)); });
    if (drag.id != 0) give(drag.start.entries, own(drag.start.kind));
    return changed;
}
// 고른 것은 id로 따라가요. 그 줄이 없어지거나 가짜 줄이 숨으면 고른 것이 없어져요.
void MissionEditor::Private::keepSelection()
{
    const bool kept = (selected > 0 && indexOfId(draft.entries, selected) >= 0) || (selected == kTopRow && rows.virtualTop)
        || (selected == kBottomRow && rows.virtualBottom);
    if (!kept) selected = kNoRow;
}
MissionEditor::MissionEditor(kgc::vehicle::registry::VehicleRegistry& vehicles, QObject* parent)
    : QObject(parent), d_(std::make_unique<Private>(*this, vehicles))
{
    // 링크가 끊길 때 기체를 하나씩 빼며 다른 기체가 잠깐 활성이 되므로 다음 차례에 한 번 묶어요.
    connect(&vehicles, &kgc::vehicle::registry::VehicleRegistry::activeChanged, this, [this] { d_->queueRebind(); });
    d_->recompute();
    if (vehicles.active()) d_->queueRebind();
}
MissionEditor::~MissionEditor() = default;
kgc::vehicle::registry::VehicleRegistry& MissionEditor::vehicles() const { return d_->vehicles; }
MissionService* MissionEditor::service() const { return d_->service.data(); }
const MissionDraft& MissionEditor::draft() const { return d_->draft; }
const MissionRows& MissionEditor::rows() const { return d_->rows; }
QList<RowPlace> MissionEditor::places() const { return d_->places; }
QList<RowPlace> MissionEditor::vehiclePlaces() const
{
    if (!d_->service) return {};
    const MissionKind current = kind();
    const auto& missionRules = rules();
    const QList<MissionEntry>& list = d_->service->list();
    return rowPlaces(list, missionRows(list, missionRules.takeoffCommand(current.vehicleClass)),
                     {missionRules, current.vehicleClass, d_->home.place, d_->takeoffHome, d_->headingDeg});
}
MissionPlan MissionEditor::plan() const { return {d_->draft.entries, d_->places, d_->home.place}; }
MissionStats MissionEditor::stats() const
{
    return missionStats(d_->draft.entries, d_->rows, d_->places, d_->home.place, kind().vehicleClass);
}
PlanPlace MissionEditor::home() const { return d_->home.place; }
bool MissionEditor::homeOwned() const { return d_->home.owned; }
MissionKind MissionEditor::kind() const { return kindFromVehicle() ? d_->service->kind() : d_->draft.kind; }
bool MissionEditor::kindFromVehicle() const { return d_->service && d_->service->classKnown(); }
const kgc::vehicle::firmware::MissionRules& MissionEditor::rules() const { return d_->rulesOf(kind().autopilot); }
RowWarning MissionEditor::warning() const { return d_->warning; }
DraftRelation MissionEditor::relation() const { return d_->relation; }
QString MissionEditor::title() const
{
    const MissionDocument& document = d_->draft.document;
    if (d_->draft.entries.isEmpty()) return QStringLiteral("—");
    if (!document.filePath.isEmpty()) return QFileInfo(document.filePath).completeBaseName();
    if (document.origin == MissionOrigin::Vehicle) return QCoreApplication::translate("Mission", QT_TRANSLATE_NOOP("Mission", "기체 미션"));
    return QCoreApplication::translate("Mission", QT_TRANSLATE_NOOP("Mission", "새 미션"));
}
bool MissionEditor::starred() const
{
    if (!d_->service) return unsaved();
    if (d_->relation == DraftRelation::Differs) return true;
    if (d_->relation == DraftRelation::Same) return false;
    return d_->star;
}
bool MissionEditor::unsaved() const
{
    const MissionDraft& draft = d_->draft;
    return !sameEntries(draft.entries, draft.document.savedEntries) || !samePlanPlace(draft.plannedHome, draft.document.savedHome);
}
bool MissionEditor::editing() const { return d_->editing; }
void MissionEditor::setEditing(bool editing)
{
    // 편집을 끄면 끌던 것은 놓은 것으로 남아요.
    if (!editing) endDrag(true);
    if (d_->editing == editing) return;
    d_->editing = editing;
    emit editingChanged();
}
int MissionEditor::selectedId() const { return d_->selected; }
void MissionEditor::select(int id)
{
    int next = kNoRow;
    if (id > 0 && indexOfId(d_->draft.entries, id) >= 0) next = id;
    else if (id == kTopRow && d_->rows.virtualTop) next = kTopRow;
    else if (id == kBottomRow && d_->rows.virtualBottom) next = kBottomRow;
    if (next == d_->selected) return;
    d_->selected = next;
    emit selectedChanged();
}
bool MissionEditor::canUndo() const { return d_->history.canUndo(); }
bool MissionEditor::canRedo() const { return d_->history.canRedo(); }
int MissionEditor::failedItem() const { return d_->failedItem; }
int MissionEditor::dragId() const { return d_->drag.id; }
}
