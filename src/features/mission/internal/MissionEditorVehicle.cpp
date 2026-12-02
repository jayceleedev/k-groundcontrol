// [0.7.0 4.12 4.13] specs/features/0.7.0-mission-code.md
// [0.7.0 6.2-3 6.2-5] specs/features/0.7.0-mission.md
#include "MissionEditorPrivate.h"
#include "Constants.h"
#include "MissionEdits.h"
#include "MissionIds.h"
#include "MissionRows.h"
#include <kgc/app/geo/Geodesy.h>
#include <kgc/comm/mavlink/Mavlink.h>
#include <kgc/vehicle/firmware/MissionRules.h>
#include <kgc/vehicle/registry/VehicleRegistry.h>
#include <kgc/vehicle/states/VehicleStates.h>
namespace kgc::mission {
namespace {
using kgc::vehicle::firmware::TakeoffPlace;
using kgc::vehicle::states::VehicleStates;
bool liftingCommand(std::uint16_t command) { return command == MAV_CMD_NAV_TAKEOFF || command == MAV_CMD_NAV_VTOL_TAKEOFF; }
}
void MissionEditor::Private::queueRebind()
{
    if (rebindQueued) return;
    rebindQueued = true;
    QMetaObject::invokeMethod(&q, [this] { rebind(); }, Qt::QueuedConnection);
}
// §4.13 다시 묶기: 떠난 기체의 H·종류를 남기고 새 활성 기체의 서비스에 묶은 뒤 모두 다시 셈하고 견줘요.
void MissionEditor::Private::rebind()
{
    rebindQueued = false;
    MissionService* next = MissionService::of(vehicles.active());
    if (bound && next && next == service.data()) return;
    const Seen before = seen();
    if (bound) leave();
    for (const auto& link : std::as_const(links)) QObject::disconnect(link);
    links.clear();
    service = next;
    bound = next != nullptr;
    listNews = bound;
    star = false;
    homeSeen = false;
    headingDeg = std::numeric_limits<double>::quiet_NaN();
    markPending = false;
    if (next) connectService();
    recompute();
    emit q.serviceChanged();
    emit q.kindChanged();
    emit q.draftChanged();
    emit q.placesChanged();
    emit q.warningChanged();
    if (before.selected != selected) emit q.selectedChanged();
    checkDrag();
    reconcile();
}
// §4.12 "기체가 떠남": 기억한 값만 써요(그 기체의 속은 이미 사라졌을 수 있어요). 단계도 "저장 안 됨"도 아니에요.
void MissionEditor::Private::leave()
{
    std::optional<PlanPlace> planned;
    if (source == HomeSource::VehicleSpot || source == HomeSource::VehicleHome) planned = home.place;
    else if (source == HomeSource::FlyingSpot && homeSeen) planned = takeoffHome;   // 시동을 건 때의 H를 써요
    if (planned) {
        draft.plannedHome = draft.document.savedHome = *planned;
        if (drag.id != 0) drag.start.plannedHome = *planned;
    }
    if (vehicleKind) {
        draft.kind = draft.document.savedKind = *vehicleKind;
        if (drag.id != 0) drag.start.kind = *vehicleKind;
    }
    if (planned || vehicleKind) history.rebase(draft.document.id, planned, vehicleKind);
    vehicleKind.reset();
    bound = false;
}
void MissionEditor::Private::connectService()
{
    MissionService* s = service.data();
    const VehicleStates* states = s->vehicle().states();
    links << QObject::connect(s, &MissionService::listChanged, &q, [this] {
        listNews = true;
        reconcile();
    });
    links << QObject::connect(s, &MissionService::syncChanged, &q, [this] { reconcile(); });
    links << QObject::connect(s, &MissionService::kindChanged, &q, [this] { serviceKindChanged(); });
    links << QObject::connect(s, &MissionService::landingValueChanged, &q, [this] {
        const MissionKind kind = q.kind();
        const RowWarning next = rowWarning(draft.entries, rows, rulesOf(kind.autopilot), kind.vehicleClass, landingValue());
        if (next == warning) return;
        warning = next;
        emit q.warningChanged();
    });
    links << QObject::connect(s, &MissionService::transferStarted, &q, [this](MissionTransferKind kind, bool automatic) {
        // 사용자의 보내기·지우기가 시작되면 손댄 초안이에요(실패·취소·되받기로 초안이 바뀌지 않게).
        if (!automatic && kind != MissionTransferKind::Download) touch();
    });
    links << QObject::connect(s, &MissionService::sent, &q, [this](const QList<MissionReadBack>& rows) { sentRows(rows); });
    links << QObject::connect(s, &MissionService::transferFinished, &q, [this](const TransferOutcome& outcome) {
        const bool sentSame = outcome.kind == MissionTransferKind::Upload && outcome.end == TransferEnd::Done;
        if (sentSame && relation == DraftRelation::Same && drag.id == 0) q.setEditing(false);
    });
    links << QObject::connect(states, &VehicleStates::positionChanged, &q, [this] { vehicleMoved(); });
    links << QObject::connect(states, &VehicleStates::armingChanged, &q, [this] { vehicleMoved(); });
    links << QObject::connect(states, &VehicleStates::attitudeChanged, &q, [this] { headingMoved(); });
}
// §4.13 reconcile: 관계를 정하고, 손대지 않은 초안이면 새 기체 목록을 따라가요. 끝에 관계·별표가 바뀌었으면 알려요.
void MissionEditor::Private::reconcile()
{
    const DraftRelation before = relation;
    MissionService* s = service.data();
    if (!s) {
        relation = DraftRelation::NoVehicle;
    } else if (!s->listKnown()) {
        relation = DraftRelation::Unknown;
    } else {
        relation = s->same(q.plan()) ? DraftRelation::Same : DraftRelation::Differs;
        if (relation == DraftRelation::Same) {
            clean = true;
            // 지금 H가 기체의 것(①~③)이 아닌데 초안에 견주는 자동 자리가 있으면, 기체의 H가 오면서 같음이 달라질 수 있어 소식을 남겨요.
            // 그래야 목록과 위치가 어느 차례로 오든 기체의 H가 올 때 따라갈지를 다시 봐요(T21 ⑨).
            const bool homeFromVehicle = source == HomeSource::VehicleSpot || source == HomeSource::VehicleHome
                || source == HomeSource::FlyingSpot;
            if (homeFromVehicle || !comparedAutomatic()) listNews = false;
        } else if (!listNews || s->list().isEmpty() || !clean) {
            listNews = false;
        } else if (drag.id == 0 && !(comparedAutomatic() && source == HomeSource::FlyingSpot)) {
            // 끄는 동안이나 시동 중 홈을 모르는 ③인 동안은 listNews를 남겨 끌기나 ③이 끝날 때 다시 봐요.
            const bool pushed = !(draft.entries.isEmpty() && !history.canUndo() && !history.canRedo());
            if (pushed) history.push(draft);
            listToDraft(pushed);
            relation = s->same(q.plan()) ? DraftRelation::Same : DraftRelation::Differs;
        }
    }
    if (relation == DraftRelation::Differs) star = true;
    else if (relation == DraftRelation::Same) star = false;
    // 화면이 마지막으로 본 별표와 견줘요. 다시 묶기가 star를 거짓으로 돌려도 보이던 별표가 꺼지면 알려요.
    const bool nowStar = q.starred();
    if (relation == before && nowStar == starShown) return;
    starShown = nowStar;
    emit q.relationChanged();
}
// §4.13 목록을 초안으로 옮겨요(따라가기와 takeVehicleList가 같은 차례를 써요). 되돌리기 단계는 부르는 쪽이 넣어요.
void MissionEditor::Private::listToDraft(bool pushed)
{
    const Seen before = seen();
    MissionService* s = service.data();
    draft.entries = s->list();
    const auto position = s->vehicle().states()->position();
    if (s->listHome().known() && !kgc::app::geo::isKnownPosition(position.homeLatDeg, position.homeLonDeg))
        draft.plannedHome = s->listHome();
    draft.document = {nextMissionId(), MissionOrigin::Vehicle, {}, {}, draft.entries, draft.plannedHome, draft.kind};
    clean = true;
    listNews = false;
    markPending = false;
    recompute();
    // 자리 표시의 기준은 기체의 H(①·②)뿐이에요. 모르면(③도) 처음 ①·②의 H를 볼 때 한 번 더 해요.
    const bool vehicleHome = source == HomeSource::VehicleSpot || source == HomeSource::VehicleHome;
    if (markPlaces(draft.entries, q.kind(), vehicleHome ? home.place : PlanPlace{})) recompute();
    markPending = !vehicleHome;
    markDocument = draft.document.id;
    selected = kNoRow;
    announce(before, pushed);
    if (!placesMoved(before)) emit q.placesChanged();
}
// §4.13 4 자리 표시: markOwnPlaces 뒤, 자동이 된 이륙의 자동 자리가 온 점에서 10 m 넘게 멀면 자기 자리로 둬요
// (PX4 고정익·84의 앞쪽 자리: 막 받은 목록은 늘 기체와 같아요). 자기 자리 표시가 바뀌었으면 참이에요.
bool MissionEditor::Private::markPlaces(QList<MissionEntry>& entries, const MissionKind& kind, const PlanPlace& reference) const
{
    if (entries.isEmpty()) return false;
    const bool firstOwn = entries.first().ownPlace;
    const bool lastOwn = entries.last().ownPlace;
    markOwnPlaces(entries, reference);
    const auto& rules = rulesOf(kind.autopilot);
    const MissionRows listRows = missionRows(entries, rules.takeoffCommand(kind.vehicleClass));
    MissionEntry& first = entries.first();
    if (listRows.kinds.first() == RowKind::Takeoff && !first.ownPlace) {
        const RowPlace automatic = rowPlaces(entries, listRows, {rules, kind.vehicleClass, home.place, takeoffHome, headingDeg}).first();
        const double latDeg = first.item.param5;
        const double lonDeg = first.item.param6;
        if (automatic.known && kgc::app::geo::isKnownPosition(latDeg, lonDeg)
            && kgc::app::geo::distanceMeters(automatic.latDeg, automatic.lonDeg, latDeg, lonDeg) > kHomeHysteresisM)
            first.ownPlace = true;
    }
    return first.ownPlace != firstOwn || entries.last().ownPlace != lastOwn;
}
// §4.13 5 둘째 자리 표시: 그 사이 손대지 않았고 문서가 그대로일 때만, 처음 본 기체의 H로 한 번 더 해요(되돌리기 단계는 아니에요).
bool MissionEditor::Private::markAgain()
{
    markPending = false;
    if (markDocument != draft.document.id || !clean) return false;
    const PlanPlace reference = home.place;
    const MissionKind kind = q.kind();
    const bool fromVehicle = q.kindFromVehicle();
    const bool changed = markPlaces(draft.entries, kind, reference);
    history.rebase(draft.document.id, [&](QList<MissionEntry>& entries, const MissionKind& stepKind) {
        markPlaces(entries, fromVehicle ? kind : stepKind, reference);
    });
    if (drag.id != 0) markPlaces(drag.start.entries, fromVehicle ? kind : drag.start.kind, reference);
    return changed;
}
// 초안에 기체의 점과 견주는 자동 자리가 있는지예요(ArduPilot처럼 이륙 자리를 쓰지 않는 이륙은 빼요, §5.4 S8).
bool MissionEditor::Private::comparedAutomatic() const
{
    const MissionKind kind = q.kind();
    const auto& rules = rulesOf(kind.autopilot);
    for (qsizetype i = 0; i < places.size(); ++i) {
        if (!places.at(i).automatic) continue;
        const std::uint16_t command = draft.entries.at(i).item.command;
        if (liftingCommand(command) && rules.takeoffPlace(kind.vehicleClass, command) == TakeoffPlace::Ignored) continue;
        return true;
    }
    return false;
}
// §4.12 5: 위치·시동·기수로 다시 셈해요. 자리가 바뀌었거나 ③이 끝났으면 다시 견줘요.
void MissionEditor::Private::vehicleMoved()
{
    const Seen before = seen();
    const bool wasFlying = source == HomeSource::FlyingSpot;
    const bool changed = recompute();
    if (changed) emit q.draftChanged();
    if (before.selected != selected) emit q.selectedChanged();
    if (!(before.warning == warning)) emit q.warningChanged();
    const bool moved = changed || placesMoved(before);
    if (moved) emit q.placesChanged();
    const int dragging = drag.id;
    checkDrag();
    if (dragging != drag.id) return;   // 끌기가 끝나며 이미 견줬어요.
    if (moved || (wasFlying && source != HomeSource::FlyingSpot)) reconcile();
}
// 기수는 첫 점이 없는 자동 앞쪽 이륙 자리만 바꿔요(§4.12).
void MissionEditor::Private::headingMoved()
{
    if (rows.kinds.isEmpty() || rows.kinds.first() != RowKind::Takeoff || draft.entries.first().ownPlace) return;
    const MissionKind kind = q.kind();
    const std::uint16_t command = draft.entries.first().item.command;
    if (rulesOf(kind.autopilot).takeoffPlace(kind.vehicleClass, command) != TakeoffPlace::Ahead || firstPoint(draft.entries)) return;
    vehicleMoved();
}
void MissionEditor::Private::serviceKindChanged()
{
    const Seen before = seen();
    recompute();
    emit q.kindChanged();
    emit q.draftChanged();
    emit q.warningChanged();
    if (before.selected != selected) emit q.selectedChanged();
    if (placesMoved(before)) emit q.placesChanged();
    reconcile();
}
// 보낸 뒤 되읽은 값을 그 줄이 보낸 그대로인 초안·단계·시작 때 초안에 적어요(되돌리기 단계를 새로 만들지 않고, clean_과 저장한 때 값도 바꾸지 않아요).
void MissionEditor::Private::sentRows(const QList<MissionReadBack>& readBack)
{
    const Seen before = seen();
    amendEntries(draft.entries, readBack);
    history.amend(readBack);
    if (drag.id != 0) amendEntries(drag.start.entries, readBack);
    recompute();
    announce(before, false);
}
// 끌던 H가 기체의 것이 되었거나 끌던 줄이 없어지면 끌기를 시작 때로 돌려요.
void MissionEditor::Private::checkDrag()
{
    const bool homeLost = drag.id == kHomeRow && !home.owned;
    const bool rowLost = drag.id > 0 && indexOfId(draft.entries, drag.id) < 0;
    if (homeLost || rowLost) finishDrag(false);
}
// 사용자가 초안에 손댔어요. 기다리던 둘째 자리 표시도 취소해요.
void MissionEditor::Private::touch()
{
    clean = false;
    markPending = false;
}
bool MissionEditor::takeVehicleList()
{
    MissionService* s = d_->service.data();
    if (!s || !s->listKnown() || d_->drag.id != 0) return false;
    d_->history.push(d_->draft);
    d_->listToDraft(true);
    d_->reconcile();
    return true;
}
}
