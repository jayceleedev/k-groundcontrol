// [0.7.0 4.8 T6] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/mission/MissionTypes.h>
#include <functional>
#include <optional>
namespace kgc::mission {
/** 초안의 되돌리기와 다시 하기를 들고 있어요(100단계).
 * 입력: 바꾸기 전 초안(push), 지금 초안(undo·redo), 단계 없이 바뀐 값(rebase·amend)이에요.
 * 출력: 되살릴 초안이에요. 같은 문서 안에서는 지금 문서(파일 이름·저장한 때의 줄과 종류)를 그대로 둬요.
 * 실패: 꺼낼 단계가 없으면 nullopt이에요.
 */
class DraftHistory {
public:
/** 바꾸기 전 초안을 한 단계로 남겨요.
 * 입력: 바꾸기 전 초안 before예요.
 * 출력: 되돌리기 쪽 끝에 넣고 다시 하기를 비워요. 100단계를 넘으면 가장 오래된 것을 버려요.
 * 실패: 없어요.
 */
    void push(const MissionDraft& before);
/** 한 단계 되돌려요.
 * 입력: 지금 초안 now예요(다시 하기 쪽에 넣어요).
 * 출력: 되살릴 초안이에요. 그 문서가 now와 같으면 문서는 now의 것이에요.
 * 실패: 되돌릴 단계가 없으면 nullopt이에요.
 */
    std::optional<MissionDraft> undo(const MissionDraft& now);
/** 한 단계 다시 해요.
 * 입력: 지금 초안 now예요(되돌리기 쪽에 넣어요).
 * 출력: 되살릴 초안이에요. 그 문서가 now와 같으면 문서는 now의 것이에요.
 * 실패: 다시 할 단계가 없으면 nullopt이에요.
 */
    std::optional<MissionDraft> redo(const MissionDraft& now);
/** 단계 없이 바뀐 계획 홈·종류를 그 문서의 모든 단계에 적어요.
 * 입력: 문서 번호 documentId, 계획 홈 plannedHome, 종류 kind예요. nullopt인 값은 그대로 둬요.
 * 출력: 양쪽 목록에서 그 문서의 단계가 바뀌어요(되돌려도 자동 변화가 움직이지 않게).
 * 실패: 없어요.
 */
    void rebase(int documentId, const std::optional<PlanPlace>& plannedHome, const std::optional<MissionKind>& kind);
/** 단계 없이 바뀐 줄도 같은 길로 그 문서의 모든 단계에 적어요.
 * 입력: 문서 번호 documentId와 단계마다 부를 change(그 단계의 줄과 종류)예요.
 * 출력: 양쪽 목록에서 그 문서의 단계마다 change를 한 번 불러요.
 * 실패: 없어요.
 */
    void rebase(int documentId, const std::function<void(QList<MissionEntry>& entries, const MissionKind& kind)>& change);
/** 보낸 뒤 되읽은 값을 모든 단계에 적어요.
 * 입력: 되읽은 줄 rows예요.
 * 출력: 양쪽 목록의 모든 단계에 amendEntries를 해요(줄 id가 앱에 하나뿐이라 문서를 보지 않아요).
 * 실패: 없어요.
 */
    void amend(const QList<MissionReadBack>& rows);
/** 되돌릴 단계가 있는지 알려요.
 * 입력: 없어요.
 * 출력: 있으면 참이에요.
 * 실패: 없어요.
 */
    bool canUndo() const;
/** 다시 할 단계가 있는지 알려요.
 * 입력: 없어요.
 * 출력: 있으면 참이에요.
 * 실패: 없어요.
 */
    bool canRedo() const;
private:
    QList<MissionDraft> undo_, redo_;
};
}
