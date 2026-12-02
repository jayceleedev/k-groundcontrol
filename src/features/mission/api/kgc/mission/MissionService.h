// [0.7.0 5.3 5.9 T36 T37 T38] specs/features/0.7.0-mission-code.md
// [0.7.0 5.3] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/app/errors/Result.h>
#include <kgc/app/job/Job.h>
#include <kgc/mission/MissionStates.h>
#include <kgc/mission/MissionTypes.h>
#include <kgc/vehicle/registry/Vehicle.h>
#include <kgc/vehicle/safety/ArmedPolicy.h>
#include <QObject>
#include <memory>
#include <optional>
namespace kgc::mission {
/** 기체 하나의 미션 목록을 받고, 보내고, 지우고, 초안과 같은지 견주고, 시작·이어가기·여기부터를 실행하는 기체별 서비스예요(부모 = Vehicle).
 * 입력: 기체(상태·송신 문·메시지·단계 실행기·플러그인의 미션 규칙), 시동 정책, 그 기체의 파라미터(착륙 요구·재시작 값)예요.
 * 출력: 동기 묶음 sync, 마지막으로 안 기체 목록 list, 도는 전송의 Job과 진행 수, 마지막 전송의 끝과 그 신호들,
 *       시작 단추·여기부터의 판정과 그 실행의 끝(actionFinished·actionReason)이에요.
 *       만들어지면 링크·종류·system_status가 갖춰지는 대로 기체 목록을 조용히 받아요.
 * 실패: 검사에 걸린 보내기·받기·지우기·시작은 오류를 돌려주고 아무것도 보내지 않아요. 전송의 실패는 transferFinished와 Job으로,
 *       시작의 실패는 actionFinished로 알려요.
 */
class MissionService : public QObject {
    Q_OBJECT
public:
/** 기체에 붙는 서비스를 만들고 지금 상태로 자동 받기를 한 번 봐요.
 * 입력: 기체 vehicle, 시동 정책 policy, 부모 parent(기체)예요. 같은 기체의 ParamService가 먼저 있어야 착륙 요구·재시작 파라미터 값을 읽어요.
 * 출력: 상태 Unknown, 자동 받기 까닭 Connect로 시작한 서비스예요. 링크·종류·system_status 3 이상이 이미 갖춰져 있으면
 *       (보통 그래요) Connect 받기를 곧바로 시작해, 돌아올 때는 상태 Reading이고 job()이 있고 까닭은 비어 있어요.
 * 실패: 없어요.
 */
    MissionService(kgc::vehicle::registry::Vehicle& vehicle, kgc::vehicle::safety::ArmedPolicy& policy, QObject* parent);
/** 서비스를 지워요. 기체의 함수를 부르지 않고 플러그인과 상태를 읽지 않아요(기체 속이 먼저 사라져요).
 * 입력: 없어요.
 * 출력: 자동 받기 까닭을 비우고, 도는 Job이 있으면 Gone으로 끝내요.
 * 실패: 없어요.
 */
    ~MissionService() override;                 // Vehicle의 함수를 부르지 않는다(아래)
/** 기체의 미션 서비스를 찾아요.
 * 입력: 기체 vehicle이에요.
 * 출력: 기체의 직접 자식인 서비스예요.
 * 실패: 기체가 nullptr이거나 서비스가 없으면 nullptr이에요.
 */
    static MissionService* of(kgc::vehicle::registry::Vehicle* vehicle);          // findChild(…, Qt::FindDirectChildrenOnly), nullptr이면 nullptr
/** 서비스가 붙은 기체를 읽어요.
 * 입력: 없어요.
 * 출력: 만들 때 받은 기체예요.
 * 실패: 없어요.
 */
    kgc::vehicle::registry::Vehicle& vehicle() const;
/** 기체 종류를 한 번이라도 알았는지 읽어요.
 * 입력: 없어요.
 * 출력: 알았으면 참이고, 그 뒤 링크가 끊겨도 참으로 남아요.
 * 실패: 없어요.
 */
    bool classKnown() const;                    // 종류를 한 번이라도 알았음
/** 줄을 짤 기준을 읽어요.
 * 입력: 없어요.
 * 출력: {planFirmwareType(), 마지막으로 안 종류}예요.
 * 실패: 종류를 모르면 vehicleClass가 Unknown이에요.
 */
    MissionKind kind() const;                   // planFirmwareType()과 마지막으로 안 종류
/** 미션 동기 묶음을 읽어요.
 * 입력: 없어요.
 * 출력: 목록 상태·줄 수·MISSION_CURRENT·끝남·거부 칸이에요.
 * 실패: 없어요.
 */
    MissionSyncBundle sync() const;
/** 마지막으로 안 기체의 목록을 읽어요.
 * 입력: 없어요.
 * 출력: 홈을 뺀 줄 목록이에요. 받는 중에는 앞 목록이에요.
 * 실패: 받은 적이 없으면 빈 목록이에요.
 */
    const QList<MissionEntry>& list() const;    // 마지막으로 안 기체의 목록
/** list()를 견주고 날 수 있는지 읽어요(코드 스펙 §5.10).
 * 입력: 없어요.
 * 출력: 상태 Known이거나, Known에서 시작한 다시 받기(끊겼다 이어짐·사용자)이고 기체의 전체 수가 다르지 않으면 참이에요.
 * 실패: 그 밖은 거짓이에요.
 */
    bool listKnown() const;                     // list()를 견주고 날 수 있음(§5.10)
/** 마지막 받기의 홈 항목을 읽어요.
 * 입력: 없어요.
 * 출력: 홈이 항목인 펌웨어의 항목 0 자리예요.
 * 실패: 그 밖의 펌웨어나 받기 전에는 모르는 자리예요.
 */
    PlanPlace listHome() const;                 // 마지막 받기의 항목 0(홈이 항목인 펌웨어만, 아니면 모름)
/** 목록 내용의 판 번호를 읽어요.
 * 입력: 없어요.
 * 출력: list()의 내용이 바뀔 때마다 1씩 느는 수예요.
 * 실패: 없어요.
 */
    int listRevision() const;                   // list()의 내용이 바뀔 때마다 +1
/** 도는 전송의 Job을 읽어요.
 * 입력: 없어요.
 * 출력: 서비스가 소유하는 Job이에요(보내기·확인·지우기는 MissionWrite, 받기는 Read).
 * 실패: 도는 전송이 없으면 nullptr이에요.
 */
    kgc::app::job::Job* job() const;            // 도는 전송, 없으면 nullptr
/** 도는 전송에서 끝난 줄 수를 읽어요.
 * 입력: 없어요.
 * 출력: 줄 수예요(홈이 항목인 펌웨어는 선 위의 수에서 하나 뺀 값).
 * 실패: 도는 전송이 없으면 마지막 값이에요.
 */
    int transferDone() const;                   // 도는 전송에서 끝난 줄 수
/** 도는 전송의 전체 줄 수를 읽어요.
 * 입력: 없어요.
 * 출력: 줄 수예요.
 * 실패: 아직 모르면 0이에요.
 */
    int transferTotal() const;                  // 0 = 아직 모름
/** 도는 전송이 저절로 시작한 것인지 읽어요.
 * 입력: 없어요.
 * 출력: 자동 받기면 참이에요.
 * 실패: 도는 전송이 없으면 마지막 값이에요.
 */
    bool automaticTransfer() const;             // 도는 전송이 사용자가 시킨 것이 아님
/** 상태 Writing일 때 하는 일을 읽어요.
 * 입력: 없어요.
 * 출력: 보내기·확인·지우기·보내기 취소 중 하나예요.
 * 실패: 상태가 Writing이 아니면 None이에요.
 */
    MissionWriteStep writeStep() const;         // 도는 보내기·취소·확인·지우기, 상태가 Writing이 아니면 None
/** 이 기체에 사용자가 시킨 마지막 전송의 끝을 읽어요.
 * 입력: 없어요.
 * 출력: 전송 종류·끝·오류·거부한 줄이에요.
 * 실패: 사용자가 다음 전송을 시작하면 비어요.
 */
    std::optional<TransferOutcome> lastOutcome() const;              // 이 기체에 사용자가 시킨 마지막 전송의 끝. 이 기체에 사용자가 다음 전송을 시작하면 비움
/** 착륙 항목 요구를 정하는 파라미터 값을 읽어요.
 * 입력: 없어요.
 * 출력: 플러그인의 landingParam() 파라미터의 유한한 값이에요.
 * 실패: 이름이 비었거나 아직 읽지 못했으면 빈 값이에요.
 */
    std::optional<double> landingValue() const; // landingParam()의 파라미터 값, 이름이 비었거나 읽지 못했으면 없음
/** 보낼 것이 기체 목록과 같은 미션인지 견줘요.
 * 입력: 보낼 것 plan이에요.
 * 출력: listKnown()이고 기체가 저장하는 값으로 맞춰 같으면 참이에요.
 * 실패: listKnown()이 거짓이면 거짓이에요.
 */
    bool same(const MissionPlan& plan) const;   // listKnown()이 거짓이면 거짓
/** 지금 보낼 수 있는지 검사해요(보내지 않아요).
 * 입력: 보낼 것 plan이에요.
 * 출력: 보낼 수 있으면 성공이에요. 빈 목록도 성공이에요.
 * 실패: NoLink·ClassUnknown·Busy·InMission·PolicyDenied, 줄이 막으면 LockedItem·NoTakeoffPoint·NoPosition·JumpTarget이에요.
 */
    kgc::app::errors::Result<void> checkSend(const MissionPlan& plan) const;
/** checkSend가 줄 때문에 막혔을 때 그 줄 번호를 읽어요.
 * 입력: 보낼 것 plan이에요.
 * 출력: LockedItem·NoTakeoffPoint·NoPosition·JumpTarget을 낸 줄 번호(1부터)예요.
 * 실패: 그 밖이면 0이에요.
 */
    int refusedRow(const MissionPlan& plan) const;                   // checkSend가 LockedItem·NoTakeoffPoint·NoPosition·JumpTarget일 때 그 줄, 아니면 0
/** 보낼 것을 기체에 보내요.
 * 입력: 보낼 것 plan(줄·줄마다의 자리·H)이에요.
 * 출력: 시작했으면 성공이에요. 끝은 sent·transferFinished와 Job으로 와요.
 * 실패: checkSend의 오류, 빈 목록은 NotReady예요. 실패하면 아무것도 보내지 않아요.
 * 흐름:
 *   1. writeBlock으로 링크·종류·바쁨·미션 중·시동 정책을 보고, 빈 목록을 막고, encodeMission으로 선 위 항목을 만들어요.
 *   2. transferStarted를 내고 Job(MissionWrite) "미션 보내는 중"을 취소할 수 있게 만들고 상태를 Writing으로 둬요.
 *   3. MissionTransfer가 COUNT를 보내고 기체가 청하는 항목을 MISSION_ITEM_INT로 보내요(VehicleSender, Mission).
 *   4. 받아들여지면 되읽을 줄이 없을 때 보낸 목록이 기체 목록이 돼요. 되읽을 줄이 있거나 끝이 모호하면 "미션 확인 중"으로 받아 견줘요.
 *   5. 실패·취소면 상태를 Unknown이나 Mixed로 두고 기체 목록을 다시 받을 까닭을 남겨요.
 */
    kgc::app::errors::Result<void> send(const MissionPlan& plan);    // 빈 목록은 NotReady
/** 지금 받을 수 있는지 검사해요.
 * 입력: 없어요.
 * 출력: 받을 수 있으면 성공이에요.
 * 실패: NoLink·ClassUnknown·Busy·PolicyDenied예요.
 */
    kgc::app::errors::Result<void> checkRead() const;
/** 사용자가 시킨 받기를 시작해요.
 * 입력: 없어요.
 * 출력: 시작했으면 성공이에요. 끝은 listChanged·transferFinished와 Job으로 와요.
 * 실패: checkRead의 오류예요.
 * 흐름:
 *   1. readBlock으로 링크·종류·바쁨·시동 정책을 봐요.
 *   2. transferStarted를 내고 Job(Read) "미션 받는 중"을 취소할 수 있게 만들고 상태를 Reading으로 둬요.
 *   3. MissionTransfer가 REQUEST_LIST를 보내고 COUNT 뒤 항목을 하나씩 REQUEST_INT로 청한 뒤 ACK 0을 보내요.
 *   4. decodeMission으로 푼 줄이 기체 목록이 되고 상태가 Known이 돼요.
 */
    kgc::app::errors::Result<void> read();      // 사용자의 받기
/** 지금 지울 수 있는지 검사해요.
 * 입력: 없어요.
 * 출력: 지울 수 있으면 성공이에요.
 * 실패: NoLink·ClassUnknown·Busy·InMission·PolicyDenied예요.
 */
    kgc::app::errors::Result<void> checkClear() const;
/** 기체의 미션을 지워요.
 * 입력: 없어요.
 * 출력: 시작했으면 성공이에요. 끝은 transferFinished와 Job으로 와요.
 * 실패: checkClear의 오류예요.
 * 흐름:
 *   1. writeBlock으로 링크·종류·바쁨·미션 중·시동 정책을 봐요.
 *   2. transferStarted를 내고 Job(MissionWrite) "미션 지우는 중"을 취소할 수 없게 만들고 상태를 Writing으로 둬요.
 *   3. MissionTransfer가 MISSION_CLEAR_ALL을 보내고 ACK를 기다려요.
 *   4. 받아들여지면 기체 목록이 비고, 실패하면 상태 Unknown에서 기체 목록을 다시 받아요.
 */
    kgc::app::errors::Result<void> clear();
/** 상단바 시작 단추의 판정을 셈해요(코드 스펙 §5.8 startReadiness).
 * 입력: 초안과 기체 목록의 관계 relation이에요.
 * 출력: 숨길지, 누르면 할 일(시작·공중 시작·이어가기)과 그 줄, 흐린 이유예요. 흐려도 할 일은 채워요.
 * 실패: 종류를 알고 시작 단계가 없으면 hidden만 참이에요.
 */
    MissionReadiness readiness(DraftRelation relation) const;
/** 고른 줄의 "여기부터" 판정을 셈해요(코드 스펙 §5.8 rowReadiness).
 * 입력: 기체 목록의 줄 번호 row(1부터)와 초안과의 관계 relation이에요.
 * 출력: 할 일 GoFrom과 그 줄, 흐린 이유(공중이 아님·비행 줄이 아님 등)예요.
 * 실패: 줄이 목록 밖이면 비행 줄이 아닌 것으로 봐요. 종류를 알고 시작 단계가 없으면 hidden만 참이에요.
 */
    MissionReadiness goFromReadiness(int row, DraftRelation relation) const;
/** 시작 단추의 할 일(시작·공중 시작·이어가기)을 실행해요.
 * 입력: 초안과 기체 목록의 관계 relation이에요.
 * 출력: 단계를 보내기 시작했으면 성공이에요. 끝은 actionFinished(그 뒤 늦은 기체 글은 actionReason)로 와요.
 * 실패: 판정이 숨김이거나 흐리면 NotReady, 시동 정책이 거부하면 PolicyDenied, 단계가 없으면 NotReady이고 아무것도 보내지 않아요.
 * 흐름:
 *   1. readiness(relation) — 숨김이거나 흐리면 NotReady예요.
 *   2. ArmedPolicy::check(MissionStartStop, 이 기체) — Deny면 PolicyDenied예요.
 *   3. MissionRules의 startSteps(땅)·airSteps(공중 시작)·continueSteps(이어가기)로 단계를 받아요. 갈 줄이 RTL이면 RTL 모드도 받아들여요.
 *   4. 공중 시작이고 confirmsCurrent()면 그 줄부터 다음 비행 줄까지의 seq를 확인 범위로 둬요.
 *   5. 로그 ActionStarted를 남기고 MissionRun::start — Vehicle::steps()(StepRunner)가 단계를 하나씩 보내고 ACK·모드·시동을 확인해요.
 *   6. 끝나면 로그 ActionFinished·ActionFailed를 남기고 actionFinished를 내요(성공이면 닿은 항목·거부 글을 잊어요).
 */
    kgc::app::errors::Result<void> start(DraftRelation relation);    // readiness(relation)의 할 일을 한다
/** 기체 목록의 줄 row부터 날게 해요("길게 눌러 여기부터").
 * 입력: 기체 목록의 줄 번호 row(1부터)와 초안과의 관계 relation이에요.
 * 출력: 단계를 보내기 시작했으면 성공이에요. 끝은 actionFinished(그 뒤 늦은 기체 글은 actionReason)로 와요.
 * 실패: 판정이 숨김이거나 흐리면 NotReady, 시동 정책이 거부하면 PolicyDenied, 단계가 없으면 NotReady이고 아무것도 보내지 않아요.
 * 흐름:
 *   1. goFromReadiness(row, relation) — 숨김이거나 흐리면 NotReady예요.
 *   2. ArmedPolicy::check(MissionStartStop, 이 기체) — Deny면 PolicyDenied예요.
 *   3. MissionRules::airSteps(종류, row, 그 줄이 RTL인지)로 단계를 받아요.
 *   4. confirmsCurrent()면 그 줄부터 다음 비행 줄까지의 seq를 확인 범위로 둬요.
 *   5. 로그 ActionStarted를 남기고 MissionRun::start — Vehicle::steps()(StepRunner)가 단계를 보내고 확인해요.
 *   6. 끝나면 로그를 남기고 actionFinished를 내요.
 */
    kgc::app::errors::Result<void> goFrom(int row, DraftRelation relation);
signals:
/** 동기 묶음이나 진행 수·하는 일이 바뀌었음을 알려요.
 * 입력: 없어요.
 * 출력: sync()·transferDone·transferTotal·writeStep을 다시 읽도록 알려요.
 * 실패: 없어요.
 */
    void syncChanged();                         // sync()나 transferDone·transferTotal·writeStep이 바뀜
/** 기체 목록의 내용이 바뀌었음을 알려요.
 * 입력: 없어요.
 * 출력: list()·listRevision·listHome을 다시 읽도록 알려요. 같은 내용으로 다시 받으면 나오지 않아요.
 * 실패: 없어요.
 */
    void listChanged();                         // list()의 내용이 바뀜
/** 도는 전송의 Job이 생기거나 없어졌음을 알려요.
 * 입력: 없어요.
 * 출력: job()을 다시 읽도록 알려요.
 * 실패: 없어요.
 */
    void jobChanged();
/** 줄을 짤 기준의 종류가 바뀌었음을 알려요.
 * 입력: 없어요.
 * 출력: kind()·classKnown()을 다시 읽도록 알려요.
 * 실패: 없어요.
 */
    void kindChanged();
/** 착륙 요구 파라미터 값이 바뀌었음을 알려요.
 * 입력: 없어요.
 * 출력: landingValue()를 다시 읽도록 알려요.
 * 실패: 없어요.
 */
    void landingValueChanged();
/** 단추 판정의 입력이 바뀌었을 수 있음을 알려요.
 * 입력: 없어요.
 * 출력: 듣는 쪽이 판정을 다시 셈해 값으로 견줘요.
 * 실패: 없어요.
 */
    void readinessChanged();                    // readiness의 입력이 바뀌었을 수 있음(값 비교는 듣는 쪽)
/** 전송 하나가 시작했음을 알려요.
 * 입력: 전송 종류 kind와 저절로 시작했는지 automatic이에요.
 * 출력: Job을 만들기 전에 한 번 나와요.
 * 실패: 없어요.
 */
    void transferStarted(kgc::mission::MissionTransferKind kind, bool automatic);
/** 전송 하나가 끝났음을 알려요.
 * 입력: 전송의 끝 outcome이에요.
 * 출력: 목록·상태를 정하고 syncChanged·listChanged를 낸 뒤, Job을 끝내기 전에 한 번 나와요.
 * 실패: 없어요.
 */
    void transferFinished(const kgc::mission::TransferOutcome& outcome);
/** 보내기가 받아들여졌음을 알려요.
 * 입력: 되읽은 줄과 기체가 저장한 값 rows예요(되읽지 않았으면 빈 목록).
 * 출력: 새 기체 목록을 정한 뒤 transferFinished보다 먼저 나와요.
 * 실패: 없어요.
 */
    void sent(const QList<kgc::mission::MissionReadBack>& rows);     // 보내기가 받아들여짐. 되읽은 줄과 기체가 저장한 값(없으면 빈 목록)
/** 시작·이어가기·여기부터 하나가 끝났음을 알려요.
 * 입력: 동작 action, 결과 result(실패는 StepError나 SeqNotChanged), 실패의 까닭이 된 기체 글 vehicleReason(없으면 빈 글)이에요.
 * 출력: start·goFrom이 성공한 실행마다 한 번 나와요(시동 끄기·비상 정지로 끊긴 Preempted도).
 * 실패: 없어요.
 */
    void actionFinished(kgc::mission::MissionAction action, kgc::app::errors::Result<void> result, const QString& vehicleReason);
/** 이유 없이 실패한 실행 뒤 1초 안에 온 기체 글을 알려요.
 * 입력: 동작 action과 기체 글 vehicleReason이에요.
 * 출력: 그 실패의 actionFinished 뒤에 많아야 한 번 나와요.
 * 실패: 없어요.
 */
    void actionReason(kgc::mission::MissionAction action, const QString& vehicleReason);   // 이유 없이 실패한 뒤 1초 안에 온 기체 글
private:
    struct Private;
    std::unique_ptr<Private> d_;
};
}
