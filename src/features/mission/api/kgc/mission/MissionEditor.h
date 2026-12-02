// [0.7.0 4.10 4.11 4.12 4.13 4.14] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/app/errors/Result.h>
#include <kgc/mission/MissionTypes.h>
#include <QObject>
#include <memory>
#include <optional>
namespace kgc::vehicle::firmware { class MissionRules; }
namespace kgc::vehicle::registry { class VehicleRegistry; }
namespace kgc::mission {
class MissionService;
/** 앱에 하나뿐인 미션 초안을 쥐고 고치고, 활성 기체의 목록과 견주고 따라가는 전역 편집기예요.
 * 입력: 기체 등록부(활성 기체가 바뀌면 다음 차례에 그 기체의 MissionService에 묶어요), 사용자의 고침·끌기·파일이에요.
 * 출력: 초안과 거기서 셈한 줄 종류·자리·H·거리·경고·관계·이름, 그리고 바뀜을 알리는 신호들이에요.
 * 실패: 고치는 함수는 바뀌는 것이 없거나(새 미션은 늘 한 단계예요) 끄는 중이면 거부하고 초안을 그대로 둬요. 파일은 오류를 돌려줘요.
 */
class MissionEditor : public QObject {
    Q_OBJECT
public:
/** 빈 초안(ArduPilot 멀티콥터)으로 편집기를 만들어요.
 * 입력: 기체 등록부 vehicles와 부모 parent예요. 등록부의 activeChanged를 큐를 거쳐 들어요.
 * 출력: 기체가 없는 편집기예요. 이미 활성 기체가 있으면 다음 차례에 묶어요.
 * 실패: 없어요.
 */
    MissionEditor(kgc::vehicle::registry::VehicleRegistry& vehicles, QObject* parent);
/** 편집기를 지워요. 기체의 함수를 부르지 않아요.
 * 입력: 없어요.
 * 출력: 없어요.
 * 실패: 없어요.
 */
    ~MissionEditor() override;
/** 기체 등록부를 읽어요. 입력: 없어요. 출력: 만들 때 받은 등록부예요. 실패: 없어요. */
    kgc::vehicle::registry::VehicleRegistry& vehicles() const;
/** 묶은 활성 기체의 미션 서비스를 읽어요.
 * 입력: 없어요.
 * 출력: activeChanged 다음 차례에 묶은 서비스예요.
 * 실패: 기체가 없으면 nullptr이에요.
 */
    MissionService* service() const;
/** 초안을 읽어요. 입력: 없어요. 출력: 줄·계획 홈·종류·문서예요. 실패: 없어요. */
    const MissionDraft& draft() const;
/** 초안의 줄 셈을 읽어요.
 * 입력: 없어요.
 * 출력: kind()의 이륙 명령으로 셈한 줄 종류와 자리 범위예요.
 * 실패: 없어요.
 */
    const MissionRows& rows() const;
/** 초안의 줄마다 그릴 자리를 읽어요.
 * 입력: 없어요.
 * 출력: 줄마다 하나의 자리예요(자동 자리면 보낼 자리).
 * 실패: 자리가 없는 줄은 known이 거짓이에요.
 */
    QList<RowPlace> places() const;
/** 기체 목록을 그릴 자리를 읽어요.
 * 입력: 없어요.
 * 출력: service()->list()의 줄마다 kind()의 규칙과 지금 H로 셈한 자리예요.
 * 실패: 서비스가 없으면 빈 목록이에요.
 */
    QList<RowPlace> vehiclePlaces() const;
/** 보내고 견줄 것을 만들어요.
 * 입력: 없어요.
 * 출력: {초안의 줄, places(), home()}이에요.
 * 실패: 없어요.
 */
    MissionPlan plan() const;
/** 초안 경로의 거리와 시간을 셈해요.
 * 입력: 없어요.
 * 출력: 수평 거리와 어림 시간이에요.
 * 실패: 경로가 없으면 0이에요.
 */
    MissionStats stats() const;
/** 지금 H를 읽어요.
 * 입력: 없어요.
 * 출력: 기체 위치·기체 홈·계획 홈·첫 점 옆 가운데 먼저 맞는 자리예요(코드 스펙 §4.5 planHome).
 * 실패: 모르면 모르는 자리예요.
 */
    PlanPlace home() const;
/** H를 편집기가 그리고 끄는지 읽어요.
 * 입력: 없어요.
 * 출력: H가 계획 홈이거나 첫 점 옆이면 참이에요.
 * 실패: 기체의 H이거나 H를 모르면 거짓이에요.
 */
    bool homeOwned() const;
/** 줄을 짜는 종류를 읽어요.
 * 입력: 없어요.
 * 출력: 종류를 아는 기체가 활성이면 그 기체의 것, 아니면 초안의 종류예요.
 * 실패: 없어요.
 */
    MissionKind kind() const;
/** 종류를 기체가 정하는지 읽어요.
 * 입력: 없어요.
 * 출력: 종류를 아는 기체가 활성이면 참이에요(그동안 chooseKind는 거부돼요).
 * 실패: 없어요.
 */
    bool kindFromVehicle() const;
/** 기체가 없거나 종류를 주지 않을 때 초안의 종류를 골라요(한 단계).
 * 입력: 고를 종류 kind예요.
 * 출력: 초안의 종류가 바뀌고 이륙·끝 줄이 그 종류에 맞춰져요.
 * 실패: 기체가 종류를 정하거나, 같은 종류이거나, 끄는 중이면 아무것도 하지 않아요.
 * 흐름:
 *   1. 끄는 중·기체의 종류·같은 종류를 거부해요.
 *   2. 바꾸기 전 초안을 되돌리기에 넣고 draft.kind를 바꿔요.
 *   3. adaptEntries로 이륙 줄의 명령·param1과 내지 않는 끝을 그 종류의 것으로 바꿔요.
 *   4. 줄·H·자리를 다시 셈하고 신호를 낸 뒤 기체 목록과 다시 견줘요.
 */
    void chooseKind(const MissionKind& kind);
/** 종류의 미션 규칙을 읽어요.
 * 입력: 없어요.
 * 출력: kind().autopilot의 규칙이에요. 편집기가 플러그인을 쥐어서 기체가 사라져도 유효해요.
 * 실패: 없어요.
 */
    const kgc::vehicle::firmware::MissionRules& rules() const;
/** 탭의 경고 한 줄을 읽어요.
 * 입력: 없어요.
 * 출력: 패턴·점프 대상·종류·이륙·착륙 가운데 먼저 맞는 경고와 그 줄이에요.
 * 실패: 맞는 것이 없으면 None이에요.
 */
    RowWarning warning() const;
/** 초안과 활성 기체 목록의 관계를 읽어요.
 * 입력: 없어요.
 * 출력: 기체 없음·모름·같음·다름이에요.
 * 실패: 없어요.
 */
    DraftRelation relation() const;
/** 초안의 이름을 만들어요(번역 문맥 "Mission").
 * 입력: 없어요.
 * 출력: 줄이 없으면 "—", 파일이 있으면 확장자 뺀 파일 이름, 기체에서 온 것이면 "기체 미션", 아니면 "새 미션"이에요.
 * 실패: 없어요.
 */
    QString title() const;
/** 이름 뒤에 별표를 붙일지 읽어요.
 * 입력: 없어요.
 * 출력: 기체가 있으면 관계가 다름일 때(모름인 동안은 이 기체에서 마지막으로 안 값), 기체가 없으면 저장하지 않은 변경이 있을 때 참이에요.
 * 실패: 없어요.
 */
    bool starred() const;
/** 파일에 저장하지 않은 변경이 있는지 읽어요.
 * 입력: 없어요.
 * 출력: 줄이나 계획 홈이 문서의 저장한 때 값과 다르면 참이에요.
 * 실패: 없어요.
 */
    bool unsaved() const;
/** 편집이 켜졌는지 읽어요. 입력: 없어요. 출력: 켜졌으면 참이에요. 실패: 없어요. */
    bool editing() const;
/** 편집을 켜거나 꺼요(완료·Esc는 끄기예요). 끄면 끌던 것은 놓은 것으로 남아요.
 * 입력: 켤지 editing이에요.
 * 출력: 바뀌면 editingChanged예요. 끄면 편집이 이미 꺼져 있어도 먼저 끌던 것을 놓아요(움직였거나 넣기 끌기면 한 단계). 초안을 되돌리지는 않아요.
 * 실패: 그 밖에 같은 값이면 아무것도 하지 않아요.
 * 흐름:
 *   1. 끄는 것이면 endDrag(true)로 끌던 것을 놓아요(끌기가 없으면 아무것도 하지 않아요).
 *   2. 같은 값이면 끝내고, 아니면 값을 바꾸고 editingChanged를 내요.
 */
    void setEditing(bool editing);
/** 고른 것을 읽어요. 입력: 없어요. 출력: 줄 id, kTopRow, kBottomRow, kNoRow 가운데 하나예요. 실패: 없어요. */
    int selectedId() const;
/** 줄이나 가짜 줄을 골라요(끄는 중에도 되고, 단계가 아니에요).
 * 입력: 줄 id, kTopRow, kBottomRow인 id예요.
 * 출력: 있는 줄이나 보이는 가짜 줄이면 그것을 골라요.
 * 실패: 그 밖은 kNoRow예요.
 * 흐름:
 *   1. 초안에 있는 줄 id, 보이는 가짜 위 줄(kTopRow)·아래 줄(kBottomRow)이면 그것, 아니면 kNoRow로 정해요.
 *   2. 지금 고른 것과 다르면 바꾸고 selectedChanged를 내요.
 */
    void select(int id);
/** 되돌릴 단계가 있는지 읽어요. 입력: 없어요. 출력: 있으면 참이에요. 실패: 없어요. */
    bool canUndo() const;
/** 다시 할 단계가 있는지 읽어요. 입력: 없어요. 출력: 있으면 참이에요. 실패: 없어요. */
    bool canRedo() const;
/** 한 단계 되돌려요.
 * 입력: 없어요.
 * 출력: 줄·계획 홈·종류·문서가 그때로 돌아와요. 고른 줄은 남아 있으면 그대로예요.
 * 실패: 되돌릴 것이 없거나 끄는 중이면 아무것도 하지 않아요.
 * 흐름:
 *   1. DraftHistory::undo가 지금 초안을 다시 하기에 넣고 앞 단계를 꺼내요(같은 문서면 지금 문서를 남겨요).
 *   2. 손댄 초안으로 두고, 줄·H·자리를 다시 셈하고 신호를 내요.
 *   3. 기체 목록과 다시 견줘 같아지면 "기체와 같음"이 돼요.
 */
    void undo();
/** 되돌린 단계를 다시 해요.
 * 입력: 없어요.
 * 출력: undo와 같은 길로 다음 단계가 돌아와요.
 * 실패: 다시 할 것이 없거나 끄는 중이면 아무것도 하지 않아요.
 * 흐름:
 *   1. DraftHistory::redo가 지금 초안을 되돌리기에 넣고 다음 단계를 꺼내요.
 *   2. 손댄 초안으로 두고, 줄·H·자리를 다시 셈하고 신호를 내요(고른 줄은 남아 있으면 그대로).
 *   3. 기체 목록과 다시 견줘요.
 */
    void redo();
/** 새 미션을 만들어요(한 단계, 새 문서).
 * 입력: 없어요.
 * 출력: 그 종류의 이륙 50 m와 기본 끝 줄이 초안이 되고 이륙 줄이 골라져요. 계획 홈과 종류는 남아요.
 * 실패: 끄는 중이면 아무것도 하지 않아요. 이륙이 없는 종류는 빈 목록이에요.
 * 흐름:
 *   1. 바꾸기 전 초안을 되돌리기에 넣어요(바뀜을 보지 않아요).
 *   2. newEntries가 이륙과 끝 줄을 만들고, 새 문서(New, 파일 없음)의 저장한 때 값을 지금 값으로 둬요.
 *   3. 줄·H·자리를 다시 셈하고 신호를 낸 뒤 기체 목록과 다시 견줘요.
 */
    void newMission();
/** 활성 기체의 목록을 바로 초안으로 가져와요(한 단계, 새 문서 "기체 미션").
 * 입력: 없어요.
 * 출력: 가져왔으면 참이에요. 고른 것은 없어져요.
 * 실패: 서비스가 없거나 목록을 모르거나 끄는 중이면 거짓이에요.
 * 흐름:
 *   1. 바꾸기 전 초안을 되돌리기에 넣어요(빈 목록도 초안이 돼요).
 *   2. service()->list()가 줄이 되고, 기체가 홈을 모르면 받은 홈 항목이 계획 홈이 돼요.
 *   3. 기체의 H로 이륙·착륙이 자기 자리인지 자동인지 정해요(H를 모르면 처음 알 때 한 번 더).
 *   4. 신호를 내고 기체 목록과 다시 견줘요.
 */
    bool takeVehicleList();
/** .plan 파일을 열어 초안으로 해요(한 단계, 새 문서).
 * 입력: 파일 경로 path예요.
 * 출력: 성공이면 그 파일의 줄·계획 홈·종류가 초안이 되고 고른 것은 없어요.
 * 실패: 끄는 중이면 NotReady, 못 읽으면 FileOpen, 형식이 틀리면 FileNotPlan·FileVersion·FileItem·FileJump(항목은 failedItem)이고 초안은 그대로예요.
 * 흐름:
 *   1. 파일을 읽고 parsePlan으로 풀어요(실패하면 로그 FileFailed).
 *   2. 바꾸기 전 초안을 되돌리기에 넣고, 줄·계획 홈·종류·새 문서(그 파일)를 초안으로 둬요.
 *   3. markOwnPlaces가 파일의 홈으로 이륙·착륙이 자기 자리인지 정해요.
 *   4. 줄·H·자리를 다시 셈하고 신호를 내고 기체 목록과 다시 견줘요(로그 FileOpened).
 */
    kgc::app::errors::Result<void> openFile(const QString& path);
/** 초안을 .plan 파일로 저장해요(되돌리기 단계 아님).
 * 입력: 쓸 경로 path예요(확장자는 부르는 쪽이 붙여요).
 * 출력: 성공이면 문서의 파일과 저장한 때 값이 지금 것이 돼요.
 * 실패: 대상이 없는 점프 줄이 있으면 JumpTarget(그 줄은 failedItem), 쓰지 못하면 FileWrite이고 앞 파일은 그대로예요.
 * 흐름:
 *   1. jumpMissing인 줄이 있으면 거부해요.
 *   2. writePlan이 읽은 뿌리 객체에 줄·자리·H·종류를 덧써 만든 바이트를 writeWhole로 통째로 써요.
 *   3. 문서의 파일 이름과 저장한 때의 줄·홈·종류를 지금 것으로 두고 로그 FileSaved와 draftChanged를 내요.
 */
    kgc::app::errors::Result<void> saveFile(const QString& path);
/** 마지막 열기·저장이 실패한 항목 번호를 읽어요. 입력: 없어요. 출력: 항목 번호(1부터)예요. 실패: 항목 탓이 아니거나 성공했으면 0이에요(끄는 중이라 거부된 열기는 앞 값을 남겨요). */
    int failedItem() const;
/** 고른 것 뒤(없으면 끝 줄 앞)에 웨이포인트를 넣어요(한 단계).
 * 입력: 땅 점의 위도 latDeg·경도 lonDeg(도)예요.
 * 출력: 새 줄의 id예요. 고도는 앞의 비행 줄에서 물려받고 새 줄이 골라져요.
 * 실패: 자리를 모르거나 끄는 중이면 0이에요.
 * 흐름:
 *   1. insertIndex가 고른 것과 lo·hi로 넣을 자리를 정해요.
 *   2. newItem(16)에 inheritedAltitude와 그 점을 넣은 자기 자리 줄을 넣고 바꾸기 전 초안을 되돌리기에 넣어요.
 *   3. 줄·H(첫 점이면 그 북쪽 30 m가 계획 홈)·자리를 다시 셈하고 신호를 낸 뒤 기체 목록과 다시 견줘요.
 */
    int insertWaypoint(double latDeg, double lonDeg);
/** 구간 가운데 손잡이로 그 구간 둘째 줄 앞에 웨이포인트를 넣어요(한 단계).
 * 입력: 둘째 줄의 id와 땅 점 latDeg·lonDeg예요.
 * 출력: 새 줄의 id예요. 새 줄이 골라져요.
 * 실패: id가 줄이 아니거나 자리를 모르거나 끄는 중이면 0이에요.
 * 흐름:
 *   1. 끄는 중·줄이 아닌 id·모르는 자리를 거부하고, handleIndex가 그 줄 앞의 넣을 자리를 정해요.
 *   2. 사본에 newItem(16)·inheritedAltitude·그 점으로 자기 자리 줄을 넣고, 바꾸기 전 초안을 되돌리기에 넣고 손댄 초안으로 둬요. 새 줄을 골라요.
 *   3. 줄·H·자리·경고를 다시 셈하고 historyChanged·draftChanged와 바뀐 신호를 낸 뒤 reconcile로 기체 목록과 다시 견줘요.
 */
    int insertBefore(int id, double latDeg, double lonDeg);
/** 줄을 지워요(한 단계).
 * 입력: 줄 id예요.
 * 출력: 지웠으면 참이에요. 같은 자리의 줄이 골라지고, 이어 지워도 끝 줄과 이륙은 남게 골라요.
 * 실패: 줄이 아니거나 끄는 중이면 거짓이에요.
 * 흐름:
 *   1. 끄는 중·줄이 아닌 id를 거부하고, 사본에 removeEntry를 돌려요.
 *   2. 바꾸기 전 초안을 되돌리기에 넣고 손댄 초안으로 둬요. 같은 자리의 줄을 고르되, 지운 것이 끝 줄·이륙이 아니면 끝 줄과 이륙은 고르지 않아요.
 *   3. 줄·H·자리·경고를 다시 셈하고 historyChanged·draftChanged와 바뀐 신호를 낸 뒤 reconcile로 기체 목록과 다시 견줘요.
 */
    bool remove(int id);
/** 줄을 한 칸 위나 아래로 옮겨요(한 단계).
 * 입력: 줄 id와 방향 by(-1·+1)예요.
 * 출력: 옮겼으면 참이에요.
 * 실패: lo~hi − 1 밖으로 가거나 끄는 중이면 거짓이에요.
 * 흐름:
 *   1. 끄는 중이면 거부하고, 사본에 moveEntry를 돌려 lo~hi − 1 밖으로 가면 거부해요.
 *   2. 바꾸기 전 초안을 되돌리기에 넣고 손댄 초안으로 둬요(고른 것은 그대로).
 *   3. 줄·H·자리·경고를 다시 셈하고 historyChanged·draftChanged와 바뀐 신호를 낸 뒤 reconcile로 기체 목록과 다시 견줘요.
 */
    bool move(int id, int by);
/** 이륙·웨이포인트 줄의 고도를 바꿔요(한 단계, 0.1 m로 맞춤).
 * 입력: 줄 id와 고도 meters(홈 기준 m)예요.
 * 출력: 바꿨으면 참이에요.
 * 실패: 고칠 수 없는 줄, 1~5000 m 밖, 같은 값, 끄는 중이면 거짓이에요.
 * 흐름:
 *   1. 끄는 중이면 거부하고, 사본의 그 줄에 setEntryAltitude를 돌려 고칠 수 없는 줄·범위 밖·같은 값이면 거부해요.
 *   2. 바꾸기 전 초안을 되돌리기에 넣고 손댄 초안으로 둬요(고른 것은 그대로).
 *   3. 줄·H·자리·경고를 다시 셈하고 historyChanged·draftChanged와 바뀐 신호를 낸 뒤 reconcile로 기체 목록과 다시 견줘요.
 */
    bool setAltitude(int id, double meters);
/** 웨이포인트의 대기 시간을 바꿔요(한 단계).
 * 입력: 줄 id와 초 seconds예요.
 * 출력: 바꿨으면 참이에요.
 * 실패: 웨이포인트가 아니거나 0~65535 밖이거나 같은 값이거나 끄는 중이면 거짓이에요.
 * 흐름:
 *   1. 끄는 중·웨이포인트가 아님·0~65535 밖·같은 값을 거부하고, 사본의 param1을 그 초로, fromVehicle을 거짓으로 둬요.
 *   2. 바꾸기 전 초안을 되돌리기에 넣고 손댄 초안으로 둬요(고른 것은 그대로).
 *   3. 줄·H·자리·경고를 다시 셈하고 historyChanged·draftChanged와 바뀐 신호를 낸 뒤 reconcile로 기체 목록과 다시 견줘요.
 */
    bool setHold(int id, int seconds);
/** 모든 웨이포인트의 고도를 그 줄의 고도로 바꿔요(한 단계).
 * 입력: 고도를 줄 줄 id예요.
 * 출력: 바뀐 줄 수예요.
 * 실패: 고도를 고칠 수 없는 줄이거나 바뀌는 줄이 없거나 끄는 중이면 0이에요.
 * 흐름:
 *   1. 끄는 중·altitudeEditable이 아닌 줄을 거부하고, 사본의 웨이포인트마다 setEntryAltitude(그 줄의 고도)를 돌려 바뀐 줄이 없으면 거부해요.
 *   2. 바꾸기 전 초안을 되돌리기에 넣고 손댄 초안으로 둬요(고른 것은 그대로).
 *   3. 줄·H·자리·경고를 다시 셈하고 historyChanged·draftChanged와 바뀐 신호를 낸 뒤 reconcile로 기체 목록과 다시 견줘요.
 */
    int applyAltitude(int id);
/** 끝 줄을 바꾸거나 없애거나 새로 둬요(한 단계).
 * 입력: 끝 명령 command(0 = 끝 줄 없이)예요.
 * 출력: 바꿨으면 참이에요. 가짜 끝 줄을 골랐으면 새 끝 줄이, 끝 줄을 골랐는데 없앴으면 가짜 끝 줄이 골라져요.
 * 실패: 바뀌는 것이 없거나 끄는 중이면 거짓이에요.
 * 흐름:
 *   1. 끄는 중이면 거부하고, 사본에 setEndCommand(그 명령, 종류, H)를 돌려 안 바뀌면 거부해요.
 *   2. 바꾸기 전 초안을 되돌리기에 넣고 손댄 초안으로 둬요. 고른 것을 새 끝 줄이나 가짜 끝 줄로 옮겨요.
 *   3. 줄·H·자리·경고를 다시 셈하고 historyChanged·draftChanged와 바뀐 신호를 낸 뒤 reconcile로 기체 목록과 다시 견줘요.
 */
    bool setEnd(std::uint16_t command);
/** 맨 위에 그 종류의 이륙 50 m를 넣어요(한 단계).
 * 입력: 없어요.
 * 출력: 넣었으면 참이고 새 줄이 골라져요.
 * 실패: 가짜 위 줄이 없거나(이륙 줄이 있거나 이륙 명령이 없는 종류) 끄는 중이면 거짓이에요.
 * 흐름:
 *   1. 끄는 중이거나 가짜 위 줄이 없으면 거부하고, 사본 맨 앞에 newItem(그 종류의 이륙 명령, 50 m)을 자동 자리로 넣어요.
 *   2. 바꾸기 전 초안을 되돌리기에 넣고 손댄 초안으로 둬요. 새 줄을 골라요.
 *   3. 줄·H·자리·경고를 다시 셈하고 historyChanged·draftChanged와 바뀐 신호를 낸 뒤 reconcile로 기체 목록과 다시 견줘요.
 */
    bool addTakeoff();
/** 끌고 있는 것을 읽어요. 입력: 없어요. 출력: 줄 id, kHomeRow, 끌기가 없으면 0이에요. 실패: 없어요. */
    int dragId() const;
/** 줄 표식이나 편집기의 H를 끌기 시작해요.
 * 입력: 줄 id나 kHomeRow예요.
 * 출력: 시작했으면 참이에요. 줄이면 그 줄을 골라요.
 * 실패: 이미 끄는 중, 없는 줄, 옮길 수 없는 자리, 편집기가 그리지 않는 H면 거짓이에요.
 * 흐름:
 *   1. 이미 끄는 중, 없는 줄, draggable이 아닌 자리, homeOwned가 아닌 H를 거부해요.
 *   2. 지금 초안과 고른 것을 시작 때 값으로 쥐고 dragId를 그 id로 둬요(단계 아님).
 *   3. 줄이면 그 줄을 골라 바뀌었으면 selectedChanged를 내고, dragChanged를 내요.
 */
    bool beginDrag(int id);
/** 손잡이로 줄을 넣고 곧바로 그 줄을 끌기 시작해요(놓을 때 넣기와 끌기가 한 단계).
 * 입력: 구간 둘째 줄의 id와 땅 점 latDeg·lonDeg예요.
 * 출력: 새 줄의 id예요. 새 줄이 골라져요.
 * 실패: 끄는 중, 줄이 아님, 자리를 모르면 0이에요.
 * 흐름:
 *   1. 끄는 중·줄이 아닌 id·모르는 자리를 거부해요.
 *   2. 넣기 전 초안을 시작 때 초안으로 쥐고, handleIndex 자리에 insertBefore와 같은 줄을 넣되 되돌리기에 넣지 않아요.
 *   3. 새 줄을 골라 줄·H·자리를 다시 셈하고 draftChanged·selectedChanged·바뀐 신호와 dragChanged를 내요.
 */
    int beginInsertDrag(int beforeId, double latDeg, double lonDeg);
/** 끌던 것을 그 점으로 옮겨요(단계 없음).
 * 입력: 끌던 id와 땅 점 latDeg·lonDeg예요.
 * 출력: 옮겼으면 참이에요. 줄은 자기 자리가 되고, H면 계획 홈의 위도·경도가 바뀌어요.
 * 실패: 끌던 것이 아니거나 자리를 모르면 거짓이에요.
 * 흐름:
 *   1. 끌던 id가 아니거나 모르는 자리면 거부해요.
 *   2. 줄이면 param5·6을 그 점으로, 자기 자리로, fromVehicle을 거짓으로 두고, H면 계획 홈의 위도·경도만 바꿔요.
 *   3. 움직였다고 적고 줄·H·자리를 다시 셈해 draftChanged·placesChanged를 내요.
 */
    bool dragTo(int id, double latDeg, double lonDeg);
/** 끌기를 끝내요.
 * 입력: 남길지 keep이에요(놓음·편집 끄기는 참, Esc·사라짐은 거짓).
 * 출력: 남기면 움직였거나 넣기 끌기일 때 한 단계, 남기지 않으면 시작 때의 줄·계획 홈·종류·고른 것이에요.
 * 실패: 끌기가 없으면 아무것도 하지 않아요.
 * 흐름:
 *   1. 남기고 움직였거나 넣기 끌기면 시작 때 초안을 되돌리기에 넣고 손댄 초안으로 둬요.
 *   2. 남기지 않으면 줄·계획 홈·종류·고른 것을 시작 때로 돌려요(문서는 지금 것).
 *   3. 끌기를 비우고 줄·H·자리를 다시 셈해 historyChanged(단계를 넣었으면)·dragChanged·draftChanged·바뀐 신호를 내요.
 *   4. reconcile로 기체 목록과 다시 견줘요(끄는 동안 미뤄 둔 새 목록을 여기서 따라가요).
 */
    void endDrag(bool keep);
signals:
    /** 초안이 바뀌었음을 알려요. 입력: 없어요. 출력: 줄·자리·거리·이름·저장 상태를 다시 읽게 해요. 실패: 없어요. */
    void draftChanged();
    /** 자리가 바뀌었음을 알려요. 입력: 없어요. 출력: H(homeOwned 포함)·이륙 H·자동 자리를 다시 읽게 해요. 실패: 없어요. */
    void placesChanged();
    /** 관계나 별표가 바뀌었음을 알려요. 입력: 없어요. 출력: relation()·starred()를 다시 읽게 해요. 실패: 없어요. */
    void relationChanged();
    /** 종류가 바뀌었을 수 있음을 알려요. 입력: 없어요. 출력: kind()·rules()·kindFromVehicle()을 다시 읽게 해요. 실패: 없어요. */
    void kindChanged();
    /** 경고가 바뀌었음을 알려요. 입력: 없어요. 출력: warning()을 다시 읽게 해요. 실패: 없어요. */
    void warningChanged();
    /** 고른 것이 바뀌었음을 알려요. 입력: 없어요. 출력: selectedId()를 다시 읽게 해요. 실패: 없어요. */
    void selectedChanged();
    /** 편집이 켜지거나 꺼졌음을 알려요. 입력: 없어요. 출력: editing()을 다시 읽게 해요. 실패: 없어요. */
    void editingChanged();
    /** 되돌리기 단계가 바뀌었음을 알려요. 입력: 없어요. 출력: canUndo()·canRedo()를 다시 읽게 해요. 실패: 없어요. */
    void historyChanged();
    /** 끌기가 시작되거나 끝났음을 알려요. 입력: 없어요. 출력: dragId()를 다시 읽게 해요. 실패: 없어요. */
    void dragChanged();
    /** 활성 기체가 바뀌어 다시 묶었음을 알려요. 입력: 없어요. 출력: service()를 다시 읽게 해요. 실패: 없어요. */
    void serviceChanged();
private:
    struct Private;
    std::unique_ptr<Private> d_;
};
}
