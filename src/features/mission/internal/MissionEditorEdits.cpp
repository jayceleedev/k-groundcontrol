// [0.7.0 4.11] specs/features/0.7.0-mission-code.md
// [0.7.0 6.1-28 6.1-30 6.1-41] specs/features/0.7.0-mission.md
#include "MissionEditorPrivate.h"
#include "Constants.h"
#include "MissionEdits.h"
#include "MissionIds.h"
#include "MissionRows.h"
#include <kgc/app/geo/Geodesy.h>
#include <kgc/comm/mavlink/Mavlink.h>
#include <kgc/vehicle/firmware/MissionRules.h>
#include <algorithm>
namespace kgc::mission {
namespace {
using kgc::app::geo::isKnownPosition;
// 줄을 지운 뒤 고를 줄이에요(§4.11 remove). 이어 누른 지우기가 끝 줄과 이륙을 지우지 않게 골라요.
int chosenAfterRemoval(const QList<MissionEntry>& entries, int index, RowKind removed)
{
    if (entries.isEmpty()) return kNoRow;
    const int last = int(entries.size()) - 1;
    if (removed == RowKind::End || removed == RowKind::Takeoff) return entries.at(std::min(index, last)).id;
    const MissionRows after = missionRows(entries, 0);
    int at = std::min(index, last);
    while (at >= 0 && after.kinds.at(at) == RowKind::End) --at;
    if (at < 0) return kNoRow;
    const std::uint16_t command = entries.at(at).item.command;
    if (command == MAV_CMD_NAV_TAKEOFF || command == MAV_CMD_NAV_VTOL_TAKEOFF) return kNoRow;
    return entries.at(at).id;
}
}
// §4.11 고치는 함수의 공통 차례 ①~⑧이에요. change가 사본을 바꾸지 않으면(거짓) 단계 없이 거부해요.
bool MissionEditor::Private::edit(const std::function<bool(MissionDraft& next, int& chosen)>& change)
{
    if (drag.id != 0) return false;
    MissionDraft next = draft;
    int chosen = selected;
    if (!change(next, chosen)) return false;
    const Seen before = seen();
    history.push(draft);
    draft = std::move(next);
    touch();
    selected = chosen;
    recompute();
    announce(before, true);
    reconcile();
    return true;
}
// 되돌리기·다시 하기가 꺼낸 초안으로 바꿔요. 고른 줄은 그 id가 남아 있으면 그대로예요.
void MissionEditor::Private::step(const std::optional<MissionDraft>& restored)
{
    if (!restored) return;
    const Seen before = seen();
    draft = *restored;
    touch();
    recompute();
    announce(before, true);
    reconcile();
}
// 끌기를 끝내요(§4.11 끌기의 endDrag). 남기면 움직였거나 넣기 끌기일 때만 시작 때 초안을 한 단계로 넣어요.
void MissionEditor::Private::finishDrag(bool keep)
{
    if (drag.id == 0) return;
    const Seen before = seen();
    const bool steps = keep && (drag.moved || drag.inserted);
    if (steps) {
        history.push(drag.start);
        touch();
    }
    if (!keep) {
        // 문서는 지금 것이에요(끄는 동안 저장했을 수 있어요).
        draft.entries = drag.start.entries;
        draft.plannedHome = drag.start.plannedHome;
        draft.kind = drag.start.kind;
        selected = drag.startSelected;
    }
    drag = {};
    recompute();
    if (steps) emit q.historyChanged();
    emit q.dragChanged();
    announce(before, false);
    reconcile();
}
// index에 새 웨이포인트(고도는 물려받고 자기 자리예요)를 넣고 그 id를 돌려줘요.
int MissionEditor::Private::insertAt(int index, double latDeg, double lonDeg, MissionDraft& next) const
{
    MissionEntry entry;
    entry.id = nextMissionId();
    entry.item = newItem(MAV_CMD_NAV_WAYPOINT, q.kind().vehicleClass, inheritedAltitude(next.entries, index));
    entry.item.param5 = latDeg;
    entry.item.param6 = lonDeg;
    entry.ownPlace = true;
    next.entries.insert(index, entry);
    return entry.id;
}
int MissionEditor::insertWaypoint(double latDeg, double lonDeg)
{
    int id = 0;
    d_->edit([&](MissionDraft& next, int& chosen) {
        if (!isKnownPosition(latDeg, lonDeg)) return false;
        const int index = insertIndex(d_->rows, d_->selected, indexOfId(next.entries, d_->selected));
        id = chosen = d_->insertAt(index, latDeg, lonDeg, next);
        return true;
    });
    return id;
}
int MissionEditor::insertBefore(int id, double latDeg, double lonDeg)
{
    int added = 0;
    d_->edit([&](MissionDraft& next, int& chosen) {
        const int before = indexOfId(next.entries, id);
        if (before < 0 || !isKnownPosition(latDeg, lonDeg)) return false;
        added = chosen = d_->insertAt(handleIndex(d_->rows, before), latDeg, lonDeg, next);
        return true;
    });
    return added;
}
bool MissionEditor::remove(int id)
{
    return d_->edit([&](MissionDraft& next, int& chosen) {
        const int index = indexOfId(next.entries, id);
        if (index < 0) return false;
        const RowKind removed = d_->rows.kinds.at(index);
        removeEntry(next.entries, index);
        chosen = chosenAfterRemoval(next.entries, index, removed);
        return true;
    });
}
bool MissionEditor::move(int id, int by)
{
    return d_->edit([&](MissionDraft& next, int&) { return moveEntry(next.entries, d_->rows, indexOfId(next.entries, id), by); });
}
bool MissionEditor::setAltitude(int id, double meters)
{
    return d_->edit([&](MissionDraft& next, int&) {
        const int index = indexOfId(next.entries, id);
        return index >= 0 && setEntryAltitude(next.entries[index], d_->rows.kinds.at(index), meters);
    });
}
bool MissionEditor::setHold(int id, int seconds)
{
    return d_->edit([&](MissionDraft& next, int&) {
        const int index = indexOfId(next.entries, id);
        if (index < 0 || d_->rows.kinds.at(index) != RowKind::Waypoint || seconds < 0 || seconds > kHoldMaxS) return false;
        MissionEntry& entry = next.entries[index];
        if (entry.item.param1 == seconds) return false;
        entry.item.param1 = seconds;
        entry.fromVehicle = false;
        return true;
    });
}
int MissionEditor::applyAltitude(int id)
{
    int count = 0;
    d_->edit([&](MissionDraft& next, int&) {
        const int index = indexOfId(next.entries, id);
        if (index < 0 || !altitudeEditable(next.entries.at(index), d_->rows.kinds.at(index))) return false;
        const double meters = next.entries.at(index).item.param7;
        for (qsizetype i = 0; i < next.entries.size(); ++i)
            if (d_->rows.kinds.at(i) == RowKind::Waypoint && setEntryAltitude(next.entries[i], RowKind::Waypoint, meters)) ++count;
        return count > 0;
    });
    return count;
}
bool MissionEditor::setEnd(std::uint16_t command)
{
    return d_->edit([&](MissionDraft& next, int& chosen) {
        const bool hadEnd = !d_->rows.kinds.isEmpty() && d_->rows.kinds.last() == RowKind::End;
        const int endId = hadEnd ? next.entries.last().id : kNoRow;
        if (!setEndCommand(next.entries, d_->rows, command, kind().vehicleClass, home())) return false;
        // 가짜 끝 줄을 골랐으면 새 끝 줄로, 고른 끝 줄을 없앴으면 가짜 끝 줄로 옮겨요.
        if (!hadEnd && command != 0 && chosen == kBottomRow) chosen = next.entries.last().id;
        if (hadEnd && command == 0 && chosen == endId) chosen = kBottomRow;
        return true;
    });
}
bool MissionEditor::addTakeoff()
{
    return d_->edit([&](MissionDraft& next, int& chosen) {
        if (!d_->rows.virtualTop) return false;
        const MissionKind current = kind();
        MissionEntry entry;
        entry.id = nextMissionId();
        entry.item = newItem(rules().takeoffCommand(current.vehicleClass), current.vehicleClass, kFirstAltitudeM);
        entry.ownPlace = false;
        next.entries.prepend(entry);
        chosen = entry.id;
        return true;
    });
}
void MissionEditor::newMission()
{
    d_->edit([&](MissionDraft& next, int& chosen) {
        const MissionKind current = kind();
        next.entries = newEntries(rules(), current.vehicleClass, home());
        next.document = {nextMissionId(), MissionOrigin::New, {}, {}, next.entries, next.plannedHome, next.kind};
        chosen = next.entries.isEmpty() ? kNoRow : next.entries.first().id;
        return true;
    });
}
void MissionEditor::undo()
{
    if (d_->drag.id == 0) d_->step(d_->history.undo(d_->draft));
}
void MissionEditor::redo()
{
    if (d_->drag.id == 0) d_->step(d_->history.redo(d_->draft));
}
bool MissionEditor::beginDrag(int id)
{
    if (d_->drag.id != 0) return false;
    if (id == kHomeRow) {
        if (!d_->home.owned) return false;
    } else {
        const int index = indexOfId(d_->draft.entries, id);
        if (index < 0 || !d_->places.at(index).draggable) return false;
    }
    d_->drag = {id, d_->draft, d_->selected, false, false};
    const int was = d_->selected;
    if (id > 0) d_->selected = id;
    if (was != d_->selected) emit selectedChanged();
    emit dragChanged();
    return true;
}
int MissionEditor::beginInsertDrag(int beforeId, double latDeg, double lonDeg)
{
    const int before = indexOfId(d_->draft.entries, beforeId);
    if (d_->drag.id != 0 || before < 0 || !isKnownPosition(latDeg, lonDeg)) return 0;
    const Private::Seen seen = d_->seen();
    MissionDraft start = d_->draft;
    const int id = d_->insertAt(handleIndex(d_->rows, before), latDeg, lonDeg, d_->draft);
    // 넣기는 되돌리기에 넣지 않고 놓을 때 끌기와 한 단계가 돼요.
    d_->drag = {id, std::move(start), seen.selected, false, true};
    d_->selected = id;
    d_->recompute();
    d_->announce(seen, false);
    emit dragChanged();
    return id;
}
bool MissionEditor::dragTo(int id, double latDeg, double lonDeg)
{
    if (id == 0 || id != d_->drag.id || !isKnownPosition(latDeg, lonDeg)) return false;
    if (id == kHomeRow) {
        d_->draft.plannedHome.latDeg = latDeg;
        d_->draft.plannedHome.lonDeg = lonDeg;
    } else {
        const int index = indexOfId(d_->draft.entries, id);
        if (index < 0) return false;
        MissionEntry& entry = d_->draft.entries[index];
        entry.item.param5 = latDeg;
        entry.item.param6 = lonDeg;
        entry.ownPlace = true;
        entry.fromVehicle = false;
    }
    d_->drag.moved = true;
    d_->recompute();
    emit draftChanged();
    emit placesChanged();
    return true;
}
void MissionEditor::endDrag(bool keep)
{
    d_->finishDrag(keep);
}
}
