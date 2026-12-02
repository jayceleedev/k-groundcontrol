// [0.7.0 5.3 5.9 T36 T37] specs/features/0.7.0-mission-code.md
// [0.7.0 5.3 5.11 5.12] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/mission/MissionService.h>
#include "MissionCodec.h"
#include "MissionReadiness.h"
#include "MissionRun.h"
#include "MissionTransfer.h"
#include "MissionWatch.h"
#include <kgc/app/job/OperationKind.h>
#include <kgc/vehicle/states/VehicleMessage.h>
#include <QPointer>
#include <optional>
namespace kgc::app::scheduler { class Timeout; }
namespace kgc::params { class Params; }
namespace kgc::vehicle::states { class VehicleStates; }
namespace kgc::mission {
// 서비스의 속이에요. MissionService.cpp는 검사와 시작, MissionServiceEnds.cpp는 전송의 끝, MissionServiceReads.cpp는 자동 받기와 감시,
// MissionServiceRun.cpp는 시작·이어가기·여기부터예요.
struct MissionService::Private {
    // 받기의 까닭이에요(§5.12). User는 사용자의 받기이고 자동 받기의 까닭으로는 쓰지 않아요.
    enum class ReadCause { Connect, Regained, Reboot, Changed, ReadBack, User };
    Private(MissionService& self, kgc::vehicle::registry::Vehicle& vehicle, kgc::vehicle::safety::ArmedPolicy& policy);
    // 아래는 MissionService.cpp에 있어요
    static const char* causeName(ReadCause cause);
    bool linkOk() const;
    bool inMissionMode() const;
    bool homeKnown() const;
    bool listKnown() const;
    TransferInput transferInput(kgc::app::job::OperationKind operation) const;
    void begin(MissionTransferKind kind, bool automaticTransfer, kgc::app::job::OperationKind operation, const char* step,
               bool cancellable, MissionListState next, MissionWriteStep nextStep);
    void startRead(ReadCause cause, bool automaticTransfer);
    void cancelUpload();
    // 아래는 MissionServiceEnds.cpp에 있어요
    void transferEnded(const TransferResult& result);
    void uploadEnded(const TransferResult& result);
    void confirm(bool fromUnknown);
    void confirmEnded(const TransferResult& result);
    void readEnded(const TransferResult& result);
    void clearEnded(const TransferResult& result);
    void writeFailed(const TransferResult& result, int row, bool forgetWatch);
    bool replaceList(QList<MissionEntry> entries, bool keepTexts);
    void finish(TransferOutcome outcome, std::optional<QList<MissionReadBack>> rows, bool listChanged);
    void jobEnded(kgc::app::job::Job* ended);
    // 아래는 MissionServiceReads.cpp에 있어요
    void connectSignals();
    bool refill(bool force = false);
    void maybeRead();
    bool updateKind();
    void receive(const __mavlink_message& message);
    void linkUpdated();
    void armingUpdated();
    void kindUpdated();
    void positionUpdated();
    void textArrived(const kgc::vehicle::states::VehicleMessage& message);
    void progressed(int doneWire, int totalWire);
    void paramsUpdated();
    std::optional<double> paramValue(const QString& name) const;
    // 아래는 MissionServiceRun.cpp에 있어요
    ReadinessInput readinessInput(DraftRelation relation) const;
    int nextNavigationRow(int row) const;
    kgc::app::errors::Result<void> runAction(MissionReadiness readiness);
    void runFinished(MissionAction action, const kgc::app::errors::Result<void>& result, const QString& reason);
    void runReason(MissionAction action, const QString& reason);

    MissionService& q;
    kgc::vehicle::registry::Vehicle& vehicle;
    kgc::vehicle::safety::ArmedPolicy& policy;
    kgc::vehicle::states::VehicleStates& states;
    const kgc::vehicle::firmware::MissionRules& rules;   // 플러그인과 수명이 같아 소멸자에서는 읽지 않아요
    MissionTransfer* transfer;
    MissionRun* run;                            // 시작·이어가기·여기부터 하나를 실행해요
    kgc::app::scheduler::Timeout* reject;       // 이름이 missionReject이고, 보낸 뒤 거부 글을 받는 3초를 재요
    QPointer<kgc::params::Params> params;
    MissionWatch watch;
    MissionSyncBundle sync;
    MissionListState state = MissionListState::Unknown;
    QList<MissionEntry> list;
    PlanPlace listHome;
    int listRevision = 0;
    bool classKnown = false;
    kgc::vehicle::firmware::VehicleClass vehicleClass = kgc::vehicle::firmware::VehicleClass::Unknown;
    kgc::app::job::Job* job = nullptr;
    QMetaObject::Connection jobFinished;
    MissionTransferKind transferKind = MissionTransferKind::Download;
    bool automatic = false;
    int done = 0, total = 0;                    // 진행 수예요(줄 수)
    MissionWriteStep writeStep = MissionWriteStep::None;
    std::optional<TransferOutcome> lastOutcome;
    std::optional<double> landing;
    std::optional<ReadCause> pendingRead = ReadCause::Connect;
    MissionPlan plan;                           // 도는 보내기의 초안이에요
    bool lastItemOut = false;                   // 도는 보내기의 마지막 항목이 나갔으면 참이에요
    bool checking = false;                      // 보낸 뒤 확인하는 받기면 참이에요
    bool fromUnknown = false;                   // 끝을 몰라 시작한 확인이면 참이에요
    MissionListState readFrom = MissionListState::Unknown;   // 받기를 시작할 때의 상태예요
    ReadCause readCause = ReadCause::User;
    bool rejectRunning = false;
    bool wasLinkOk = false;
    bool wasHomeKnown = false;
    bool statusUp = false;                      // system_status가 3 이상인 것을 봤으면 참이에요
    bool statusDropped = false;                 // 그 뒤 0~2로 떨어졌으면 참이에요(재부팅 중)
    bool deniedRejects = false;                 // 마지막 시작 실패가 거부된 미션일 수 있는 Denied였으면 참이에요(늦은 글도 거부 글로 봐요)
};
}
