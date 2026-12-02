// [0.7.0 4.8 T6] specs/features/0.7.0-mission-code.md
#include "DraftHistory.h"
#include "Constants.h"
#include "MissionEdits.h"
namespace kgc::mission {
namespace {
// 한쪽 끝을 꺼내고 지금 초안을 반대쪽에 넣어요. 같은 문서면 지금 문서를 남겨요(저장한 파일 이름과 저장 상태).
std::optional<MissionDraft> take(QList<MissionDraft>& from, QList<MissionDraft>& to, const MissionDraft& now)
{
    if (from.isEmpty()) return std::nullopt;
    MissionDraft draft = from.takeLast();
    to << now;
    if (draft.document.id == now.document.id) draft.document = now.document;
    return draft;
}
}
void DraftHistory::push(const MissionDraft& before)
{
    undo_ << before;
    if (undo_.size() > kUndoLimit) undo_.removeFirst();
    redo_.clear();
}
std::optional<MissionDraft> DraftHistory::undo(const MissionDraft& now)
{
    return take(undo_, redo_, now);
}
std::optional<MissionDraft> DraftHistory::redo(const MissionDraft& now)
{
    return take(redo_, undo_, now);
}
void DraftHistory::rebase(int documentId, const std::optional<PlanPlace>& plannedHome, const std::optional<MissionKind>& kind)
{
    for (QList<MissionDraft>* steps : {&undo_, &redo_}) {
        for (MissionDraft& draft : *steps) {
            if (draft.document.id != documentId) continue;
            if (plannedHome) draft.plannedHome = *plannedHome;
            if (kind) draft.kind = *kind;
        }
    }
}
void DraftHistory::rebase(int documentId, const std::function<void(QList<MissionEntry>& entries, const MissionKind& kind)>& change)
{
    for (QList<MissionDraft>* steps : {&undo_, &redo_})
        for (MissionDraft& draft : *steps)
            if (draft.document.id == documentId) change(draft.entries, draft.kind);
}
void DraftHistory::amend(const QList<MissionReadBack>& rows)
{
    for (QList<MissionDraft>* steps : {&undo_, &redo_})
        for (MissionDraft& draft : *steps) amendEntries(draft.entries, rows);
}
bool DraftHistory::canUndo() const
{
    return !undo_.isEmpty();
}
bool DraftHistory::canRedo() const
{
    return !redo_.isEmpty();
}
}
