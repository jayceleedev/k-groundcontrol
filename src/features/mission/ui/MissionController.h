// [0.8.0 2.5.1] specs/features/0.8.0-addon-code.md
// [0.7.0 6.7 T35 T36 T37 T38] specs/features/0.7.0-mission-code.md
// [0.7.0 6.3 6.6-4 6.6-5 6.6-8] specs/features/0.7.0-mission.md
// [0.7.0 6.7] specs/features/0.7.0-mission-code.md
// [0.7.0 6.2 6.6] specs/features/0.7.0-mission.md
#pragma once
#include <kgc/app/job/Job.h>
#include <kgc/mission/MissionEditor.h>
#include <kgc/mission/MissionService.h>
#include <kgc/ui/Slots.h>
#include <QList>
#include <QMetaObject>
#include <QPointer>
#include <QQmlEngine>
#include <QString>
#include <QVariantList>
#include <optional>
namespace kgc::vehicle::registry { class Vehicle; }
namespace kgc::mission {
/** 활성 기체의 미션 동기·전송·결과·시작을 상단바·미션 탭·편집 띠의 표시값으로 옮기고 MissionService를 불러요.
 * 입력: 전역 편집기(serviceChanged마다 그 서비스와 Job에 다시 묶어요, 초안·관계·고른 줄·끌기), 상단바 슬롯(시작 단추를 숨길 때 써요),
 *       기체 등록부의 vehicleRemoved, 묶인 기체의 시동이에요.
 * 출력: 상태 줄·전송 글·결과 줄과 그 색, 보내기·받기·지우기·취소를 누를 수 있는지와 흐린 이유, 진행 Job,
 *       시작 단추·여기부터의 글·누름·흐린 이유, 진행 글 "WP n / 전체", 토스트 글이에요.
 *       판정은 서비스가 맡고, 화면 글은 읽을 때마다 그때 언어로 만들어요(번역 문맥 "Mission").
 * 실패: 실패는 toast로 알려요. 누른 단추의 기체가 지금 활성 기체가 아니거나, 시작을 누른 때의 시동·할 일·목록 판이
 *       달라졌으면 아무것도 보내지 않아요.
 */
class MissionController : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool hasVehicle READ hasVehicle NOTIFY vehicleChanged)
    Q_PROPERTY(int sysid READ sysid NOTIFY vehicleChanged)
    Q_PROPERTY(QString syncText READ syncText NOTIFY stateChanged)
    Q_PROPERTY(QString syncLevel READ syncLevel NOTIFY stateChanged)
    Q_PROPERTY(QString transferText READ transferText NOTIFY stateChanged)
    Q_PROPERTY(bool canCancel READ canCancel NOTIFY stateChanged)
    Q_PROPERTY(bool canSend READ canSend NOTIFY stateChanged)
    Q_PROPERTY(QString sendHint READ sendHint NOTIFY stateChanged)
    Q_PROPERTY(bool canRead READ canRead NOTIFY stateChanged)
    Q_PROPERTY(bool canClear READ canClear NOTIFY stateChanged)
    Q_PROPERTY(bool readAgain READ readAgain NOTIFY stateChanged)
    Q_PROPERTY(bool armed READ armed NOTIFY stateChanged)
    Q_PROPERTY(QString startText READ startText NOTIFY stateChanged)
    Q_PROPERTY(bool canStart READ canStart NOTIFY stateChanged)
    Q_PROPERTY(QString startHint READ startHint NOTIFY stateChanged)
    Q_PROPERTY(int startAction READ startAction NOTIFY stateChanged)
    Q_PROPERTY(bool goFromShown READ goFromShown NOTIFY stateChanged)
    Q_PROPERTY(bool canGoFrom READ canGoFrom NOTIFY stateChanged)
    Q_PROPERTY(QString goFromHint READ goFromHint NOTIFY stateChanged)
    Q_PROPERTY(int listRevision READ listRevision NOTIFY stateChanged)
    Q_PROPERTY(QString progressText READ progressText NOTIFY stateChanged)
    Q_PROPERTY(QObject* job READ job NOTIFY jobChanged)
    Q_PROPERTY(bool transferring READ transferring NOTIFY jobChanged)
    Q_PROPERTY(QString resultText READ resultText NOTIFY resultChanged)
    Q_PROPERTY(QString resultLevel READ resultLevel NOTIFY resultChanged)
public:
    /** 입력: 전역 편집기(부모)와 상단바 슬롯(시작 단추를 숨길 때 써요)이에요. 출력: 편집기가 소유하고 그 서비스에 묶인 컨트롤러예요. 실패: 두 번 만들면 프로그래밍 오류예요. */
    MissionController(MissionEditor& editor, kgc::ui::TopbarSlot& topbar);
    /** 입력: QML 엔진과 스크립트 엔진이에요. 출력: 앱 엔진이면 C++가 소유하는 그 객체, 다른 엔진(플러그인 엔진)이면 nullptr이에요. 실패: 앱 엔진인데 등록 전이거나 다른 스레드의 엔진이면 프로그래밍 오류예요. */
    static MissionController* create(QQmlEngine* engine, QJSEngine* scriptEngine);

    /** 입력: 없어요. 출력: 활성 기체의 서비스에 묶였으면 참이에요. 실패: 없어요. */
    bool hasVehicle() const { return service_; }
    /** 입력: 없어요. 출력: 묶인 기체의 sysid예요. 실패: 없으면 −1이에요. */
    int sysid() const { return service_ ? service_->vehicle().sysid() : -1; }
    /** 입력: 없어요. 출력: 상태 줄 글(기능 스펙 §6.6-2)이에요. 실패: 기체가 없으면 빈 글이에요. */
    QString syncText() const;
    /** 입력: 없어요. 출력: 상태 줄 점의 색 "idle"(회색)·"ok"(초록)·"warn"(주황)·"danger"(빨강)이에요. 실패: 기체가 없으면 빈 글이에요. */
    QString syncLevel() const;
    /** 입력: 없어요. 출력: 도는 전송의 "끝난 줄 / 전체"예요. 실패: 전송이 없거나 전체를 모르면 빈 글이에요. */
    QString transferText() const;
    /** 입력: 없어요. 출력: 사용자의 전송이 돌고 그 Job을 취소할 수 있으면 참이에요. 실패: 없어요. */
    bool canCancel() const;
    /** 입력: 없어요. 출력: 보내기 단추를 누를 수 있으면(sendHint가 비면) 참이에요. 실패: 없어요. */
    bool canSend() const { return sendHint().isEmpty(); }
    /** 입력: 없어요. 출력: 보내기가 흐린 이유(기능 스펙 §6.6-3)예요. 실패: 누를 수 있으면 빈 글이에요. */
    QString sendHint() const;
    /** 입력: 없어요. 출력: 받을 수 있거나, 목록을 알고 다른 전송·명령 때문에만 받지 못하면 참이에요. 실패: 기체가 없으면 거짓이에요. */
    bool canRead() const;
    /** 입력: 없어요. 출력: 지울 수 있으면 참이에요. 실패: 기체가 없으면 거짓이에요. */
    bool canClear() const { return service_ && service_->checkClear(); }
    /** 입력: 없어요. 출력: 받기 실패·일부만 상태이고 전송이 없으면 참("다시 받기")이에요. 실패: 없어요. */
    bool readAgain() const;
    /** 입력: 없어요. 출력: 묶인 기체의 시동 상태예요. 실패: 기체가 없으면 거짓이에요. */
    bool armed() const;
    /** 입력: 없어요. 출력: 시작 단추 글 "미션 시작"·"이어가기"·"미션 진행 중"(기능 스펙 §6.6-4)이에요. 실패: 기체가 없으면 "미션 시작"이에요. */
    QString startText() const;
    /** 입력: 없어요. 출력: 시작 단추를 누를 수 있으면(막힘이 없고 할 일이 있으면) 참이에요. 실패: 기체가 없으면 거짓이에요. */
    bool canStart() const { return startState().block == MissionBlock::None && startAction() != int(MissionAction::None); }
    /** 입력: 없어요. 출력: 시작 단추가 흐린 이유 풍선 글이에요. 실패: 누를 수 있으면 빈 글, 기체가 없으면 "기체 없음"이에요. */
    QString startHint() const;
    /** 입력: 없어요. 출력: 누르면 할 일(MissionAction 값; 누를 때 기억해요)이에요. 실패: 기체가 없거나 숨으면 None(0)이에요. */
    int startAction() const { return int(startState().action); }
    /** 입력: 없어요. 출력: 기체가 있고 초안 줄을 골랐고 종류가 시작을 지원하면 참("길게 눌러 여기부터"가 보여요)이에요. 실패: 없어요. */
    bool goFromShown() const { return !goFromState().hidden; }
    /** 입력: 없어요. 출력: 여기부터를 누를 수 있으면 참이에요. 실패: 보이지 않으면 거짓이에요. */
    bool canGoFrom() const { return goFromShown() && goFromState().block == MissionBlock::None; }
    /** 입력: 없어요. 출력: 여기부터가 흐린 이유 글이에요. 실패: 누를 수 있거나 보이지 않으면 빈 글이에요. */
    QString goFromHint() const;
    /** 입력: 없어요. 출력: 묶인 기체 목록의 판 번호(내용이 바뀔 때만 바뀌어요; 누를 때 기억해요)예요. 실패: 기체가 없으면 −1이에요. */
    int listRevision() const { return service_ ? service_->listRevision() : -1; }
    /** 입력: 없어요. 출력: 시동이고 0 < 현재 줄 ≤ 전체면 "WP n / 전체", 아니면 "WP —"예요. 실패: 없어요. */
    QString progressText() const;
    /** 입력: 없어요. 출력: 도는 전송의 Job(진행 상자)이에요. 실패: 없으면 nullptr이에요. */
    QObject* job() const { return service_ ? service_->job() : nullptr; }
    /** 입력: 없어요. 출력: 사용자가 시킨 전송이 돌고 있으면 참이에요(띠에서 보내기 대신 진행 글). 실패: 없어요. */
    bool transferring() const { return service_ && service_->job() && !service_->automaticTransfer(); }
    /** 입력: 없어요. 출력: 활성 기체에 사용자가 시킨 마지막 전송의 결과 글(기능 스펙 §6.6-7)이에요. 실패: 없으면 빈 글이에요. */
    QString resultText() const;
    /** 입력: 없어요. 출력: 결과 줄의 색 "danger"(실패) 또는 "normal"이에요. 실패: 결과가 없으면 빈 글이에요. */
    QString resultLevel() const;

    /** 초안을 활성 기체로 보내요(띠·탭의 "보내기"와 보낼지 물음에서 불러요).
     * 입력: 누른 단추의 기체 sysid예요.
     * 출력: 보내기를 시작했거나 빈 초안이라 지우기 물음을 청했으면(clearWanted) 참이에요.
     * 실패: 그 기체가 지금 활성이 아니면 아무것도 안 하고 거짓이에요. 서비스가 거부하면 "미션 보내기 실패. <이유>" 토스트이고 거짓이에요.
     * 흐름:
     *   1. 빈 초안이면 clearWanted를 내요(지울지 물음을 열게 해요).
     *   2. MissionService::send(MissionEditor::plan()) — 검사하고 보내기를 시작해요.
     *   3. 거부면 toast(o6 + 이유, 줄은 refusedRow)예요.
     */
    Q_INVOKABLE bool send(int sysid);                 // 빈 초안이면 clearWanted를 내요
    /** 기체 미션을 받아요(메뉴 "기체에서 받기", 탭 "다시 받기").
     * 입력: 누른 단추의 기체 sysid와 받은 목록을 초안으로 가져올지 take(메뉴)예요.
     * 출력: 목록을 가져왔거나 받기를 시작했으면 참이에요.
     * 실패: 그 기체가 지금 활성이 아니면 아무것도 안 하고 거짓이에요. 받지 못하면 "미션 받기 실패. <이유>" 토스트예요.
     * 흐름:
     *   1. take이고 목록을 알면 MissionEditor::takeVehicleList로 바로 초안으로 하고 보기를 옮겨요(viewWanted).
     *   2. MissionService::read — 기체에서 다시 받아요. 1에서 초안이 되었는데 바쁨이면 말없이 끝나요.
     *   3. take인데 목록을 몰랐으면 그 받기의 끝(Download, Done)에 초안으로 해요(끄는 중이면 끌기가 끝난 뒤).
     */
    Q_INVOKABLE bool read(int sysid, bool take);      // take = 메뉴의 "기체에서 받기"
    /** 기체 미션을 지워요(지울지 물음의 "지우기").
     * 입력: 물음을 연 때의 기체 sysid예요.
     * 출력: 지우기를 시작했으면 참이에요.
     * 실패: 그 기체가 지금 활성이 아니면 아무것도 안 하고 거짓이에요. 거부면 "미션 지우기 실패. <이유>" 토스트예요.
     * 흐름:
     *   1. MissionService::clear — 검사하고 MISSION_CLEAR_ALL을 보내요.
     *   2. 거부면 toast(o6c + 이유)예요.
     */
    Q_INVOKABLE bool clear(int sysid);
    /** 시작 단추의 할 일(시작·공중 시작·이어가기)을 해요(상단바 시작 단추를 길게 누르면 불러요).
     * 입력: 누르기 시작한 때의 기체 sysid, 시동 armed, 할 일 action(MissionAction 값), 기체 목록 판 revision이에요.
     * 출력: 단계를 보내기 시작했으면 참이에요. 실패는 끝난 뒤 토스트로 와요(늦은 기체 글은 같은 토스트에 한 줄 더 붙여요).
     * 실패: 넷 가운데 하나라도 지금과 다르면 아무것도 보내지 않고 거짓이에요. 서비스가 거부하면 "<동작> 실패. <이유>" 토스트예요.
     * 흐름:
     *   1. 기체·시동·할 일·목록 판이 누른 때와 같은지 봐요.
     *   2. MissionService::start(관계) — 판정을 다시 보고 단계를 Vehicle::steps()로 보내요.
     *   3. 거부면 toast(x1·x2 + 이유)예요. 실행이 실패로 끝나면 actionFinished에서 토스트, actionReason에서 기체 글을 덧붙여요.
     */
    Q_INVOKABLE bool start(int sysid, bool armed, int action, int revision);
    /** 고른 줄부터 날게 해요(미션 탭 "길게 눌러 여기부터").
     * 입력: 누르기 시작한 때의 기체 sysid, 시동 armed, 고른 줄 id rowId, 기체 목록 판 revision이에요.
     * 출력: 단계를 보내기 시작했으면 참이에요. 실패는 끝난 뒤 토스트로 와요.
     * 실패: 넷 가운데 하나라도 지금과 다르거나 rowId가 초안 줄이 아니면 아무것도 보내지 않고 거짓이에요. 거부면 "여기부터 비행 실패. <이유>"예요.
     * 흐름:
     *   1. 기체·시동·고른 줄·목록 판이 누른 때와 같은지 봐요.
     *   2. MissionService::goFrom(그 줄의 번호, 관계) — 판정을 다시 보고 공중 시작 단계를 Vehicle::steps()로 보내요.
     *   3. 거부면 toast(x3 + 이유)예요.
     */
    Q_INVOKABLE bool goFrom(int sysid, bool armed, int rowId, int revision);
    /** 도는 전송을 취소해요(진행 상자·띠의 "취소").
     * 입력: 없어요. 출력: 취소할 수 있는 Job이면 cancel()을 불러요. 실패: 없으면 아무것도 안 해요.
     * 흐름:
     *   1. Job::cancel — 서비스가 취소 절차를 밟아요(보내기 취소는 "보내기 취소 중").
     */
    Q_INVOKABLE void cancel();
signals:
    // 아래 넷은 그 신호에 묶인 프로퍼티들을 다시 읽게 해요.
    void vehicleChanged();
    void stateChanged();
    void jobChanged();
    void resultChanged();
    /** 입력: 없어요. 출력: 빈 초안의 보내기라 지울지 물음을 열게 해요. 실패: 없어요. */
    void clearWanted();
    /** 입력: 보일 글 text예요. 출력: 미션 토스트를 띄우게 해요. 실패: 없어요. */
    void toast(const QString& text);
private:
    void rebind();
    void rebindJob();
    void refreshState();
    QVariantList stateSnapshot() const;
    bool isActive(int sysid) const;
    void finishTransfer(const kgc::mission::TransferOutcome& outcome);
    void vehicleGone(kgc::vehicle::registry::Vehicle* vehicle);
    void takeList();
    MissionReadiness startState() const;
    MissionReadiness goFromState() const;
    QString restartParam() const;
    void showFailure(MissionAction action, const kgc::app::errors::Result<void>& result, const QString& reason);
    void appendReason(MissionAction action, const QString& reason);
    inline static QPointer<MissionController> instance_;   // 지워지면 저절로 비어요(FlyController와 같은 방식)
    MissionEditor& editor_;
    kgc::ui::TopbarSlot& topbar_;                       // 시작 단추를 숨기는 상단바 슬롯이에요
    QPointer<MissionService> service_;
    QPointer<kgc::app::job::Job> job_;
    QList<QMetaObject::Connection> serviceLinks_;
    QList<QMetaObject::Connection> jobLinks_;
    QVariantList state_;
    MissionTransferKind runningKind_ = MissionTransferKind::Download;   // 도는 전송의 종류예요(transferStarted에서 받아요)
    std::optional<MissionTransferKind> goneKind_;       // 사용자의 전송 중에 기체가 사라졌으면 그 전송 종류를 둬 결과 줄에 써요
    bool takeWaiting_ = false;                          // 참이면 사용자 받기가 끝날 때 목록을 초안으로 가져와요
    bool takeAfterDrag_ = false;                        // 참이면 끌기가 끝날 때 목록을 초안으로 가져와요
    std::optional<MissionAction> appendable_;           // 기체 글을 덧붙일 수 있는 실패 토스트의 동작이에요
    QString appendableText_;                            // 그 토스트의 글이에요
};
}
