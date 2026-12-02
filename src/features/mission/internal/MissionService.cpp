// [0.7.0 5.3 5.9] specs/features/0.7.0-mission-code.md
// [0.7.0 5.3 5.11 5.13] specs/features/0.7.0-mission-code.md
// [0.7.0 6.2] specs/features/0.7.0-mission.md
#include "MissionServicePrivate.h"
#include "Events.h"
#include <kgc/app/geo/Geodesy.h>
#include <kgc/app/log/Log.h>
#include <kgc/app/scheduler/Timeout.h>
#include <kgc/comm/mavlink/Mavlink.h>
#include <kgc/mission/Errors.h>
#include <kgc/params/ParamService.h>
#include <kgc/vehicle/command/StepRunner.h>
#include <kgc/vehicle/firmware/FirmwarePlugin.h>
#include <kgc/vehicle/states/VehicleStates.h>
#include <QCoreApplication>
namespace kgc::mission {
namespace {
using kgc::app::job::Job;
using kgc::app::job::OperationKind;
using kgc::vehicle::safety::Decision;
using kgc::vehicle::safety::VehicleScope;
kgc::app::errors::Result<void> blocked(std::optional<MissionError> block)
{
    if (block) return std::unexpected(make(*block));
    return {};
}
}
MissionService::Private::Private(MissionService& self, kgc::vehicle::registry::Vehicle& vehicle,
                                 kgc::vehicle::safety::ArmedPolicy& policy)
    : q(self), vehicle(vehicle), policy(policy), states(*vehicle.states()), rules(vehicle.plugin().missionRules()),
      transfer(new MissionTransfer(vehicle, &self)), run(new MissionRun(vehicle, &self)),
      reject(new kgc::app::scheduler::Timeout(QStringLiteral("missionReject"), &self)), watch(rules)
{
    if (auto* service = kgc::params::ParamService::of(&vehicle)) params = service->params();
}
// 자동 받기의 까닭을 로그 이름으로 바꿔요(기능 스펙 §7.4).
const char* MissionService::Private::causeName(ReadCause cause)
{
    switch (cause) {
    case ReadCause::Connect: return "connect";
    case ReadCause::Regained: return "reconnect";
    case ReadCause::Reboot: return "reboot";
    case ReadCause::Changed: return "changed";
    case ReadCause::ReadBack: return "readback";
    case ReadCause::User: return "user";
    }
    return "user";
}
bool MissionService::Private::linkOk() const
{
    const auto link = states.link();
    return link.connected && !link.lost;
}
bool MissionService::Private::inMissionMode() const
{
    const qint64 mode = states.arming().modeId;
    return mode >= 0 && rules.missionModes(vehicleClass).contains(std::uint32_t(mode));
}
bool MissionService::Private::homeKnown() const
{
    const auto position = states.position();
    return kgc::app::geo::isKnownPosition(position.homeLatDeg, position.homeLonDeg);
}
bool MissionService::Private::listKnown() const
{
    if (state == MissionListState::Known) return true;
    // 끊겼다 이어진 뒤나 사용자가 다시 받는 동안, 기체의 전체 수가 같으면 앞 목록으로 날던 미션을 이어 가요.
    return state == MissionListState::Reading && readFrom == MissionListState::Known
        && (readCause == ReadCause::Regained || readCause == ReadCause::User) && !watch.differs(int(list.size()));
}
TransferInput MissionService::Private::transferInput(OperationKind operation) const
{
    TransferInput input;
    input.linkOk = linkOk();
    input.classKnown = classKnown;
    input.busy = job != nullptr || vehicle.steps()->busy();
    input.armed = states.arming().armed;
    input.inMissionMode = inMissionMode();
    input.denied = policy.check(operation, VehicleScope::One(&vehicle)) == Decision::Deny;
    return input;
}
void MissionService::Private::begin(MissionTransferKind kind, bool automaticTransfer, OperationKind operation, const char* step,
                                    bool cancellable, MissionListState next, MissionWriteStep nextStep)
{
    if (!automaticTransfer) lastOutcome.reset();
    transferKind = kind;
    automatic = automaticTransfer;
    emit q.transferStarted(kind, automaticTransfer);
    job = new Job(operation, &q);
    jobFinished = QObject::connect(job, &Job::finished, &q, [this, started = job] { jobEnded(started); });
    job->setStep(QString::fromUtf8(step));
    job->setCancellable(cancellable);
    done = 0;
    total = 0;
    state = next;
    writeStep = nextStep;
    refill(true);
    emit q.jobChanged();
}
void MissionService::Private::startRead(ReadCause cause, bool automaticTransfer)
{
    readFrom = state;
    readCause = cause;
    checking = false;
    begin(MissionTransferKind::Download, automaticTransfer, OperationKind::Read, QT_TRANSLATE_NOOP("Job", "미션 받는 중"), true,
          MissionListState::Reading, MissionWriteStep::None);
    KGC_LOG_INFO(kCategory, MissionEvent::DownloadStarted, "Mission download started: %1", QString::fromLatin1(causeName(cause)));
    transfer->start(MissionProtocol::download(), MissionTransferKind::Download, job);
}
void MissionService::Private::cancelUpload()
{
    if (!job || writeStep != MissionWriteStep::Sending) return;
    job->setCancellable(false);
    job->setStep(QString::fromUtf8(QT_TRANSLATE_NOOP("Job", "보내기 취소 중")));
    job->setProgress(-1);
    done = 0;
    total = 0;
    writeStep = MissionWriteStep::Cancelling;
    emit q.syncChanged();
}
MissionService::MissionService(kgc::vehicle::registry::Vehicle& vehicle, kgc::vehicle::safety::ArmedPolicy& policy, QObject* parent)
    : QObject(parent), d_(std::make_unique<Private>(*this, vehicle, policy))
{
    d_->connectSignals();
    d_->updateKind();
    d_->wasLinkOk = d_->linkOk();
    d_->wasHomeKnown = d_->homeKnown();
    d_->statusUp = d_->states.arming().systemStatus >= MAV_STATE_STANDBY;
    d_->landing = d_->paramValue(d_->rules.landingParam());
    d_->refill();
    // 첫 HEARTBEAT는 이미 지나갔으므로 지금 있는 묶음으로 한 번 봐요.
    d_->maybeRead();
}
MissionService::~MissionService()
{
    d_->pendingRead.reset();
    if (!d_->job) return;
    QObject::disconnect(d_->jobFinished);
    auto* job = d_->job;
    d_->job = nullptr;
    job->fail(make(MissionError::Gone), errorText(make(MissionError::Gone)));
}
MissionService* MissionService::of(kgc::vehicle::registry::Vehicle* vehicle)
{
    return vehicle ? vehicle->findChild<MissionService*>(QString(), Qt::FindDirectChildrenOnly) : nullptr;
}
kgc::vehicle::registry::Vehicle& MissionService::vehicle() const { return d_->vehicle; }
bool MissionService::classKnown() const { return d_->classKnown; }
MissionKind MissionService::kind() const { return {std::uint8_t(d_->rules.planFirmwareType()), d_->vehicleClass}; }
MissionSyncBundle MissionService::sync() const { return d_->sync; }
const QList<MissionEntry>& MissionService::list() const { return d_->list; }
bool MissionService::listKnown() const { return d_->listKnown(); }
PlanPlace MissionService::listHome() const { return d_->listHome; }
int MissionService::listRevision() const { return d_->listRevision; }
kgc::app::job::Job* MissionService::job() const { return d_->job; }
int MissionService::transferDone() const { return d_->done; }
int MissionService::transferTotal() const { return d_->total; }
bool MissionService::automaticTransfer() const { return d_->automatic; }
MissionWriteStep MissionService::writeStep() const
{
    return d_->state == MissionListState::Writing ? d_->writeStep : MissionWriteStep::None;
}
std::optional<TransferOutcome> MissionService::lastOutcome() const { return d_->lastOutcome; }
std::optional<double> MissionService::landingValue() const { return d_->landing; }
bool MissionService::same(const MissionPlan& plan) const
{
    return listKnown() && sameMission(d_->rules, d_->vehicleClass, plan, d_->list);
}
kgc::app::errors::Result<void> MissionService::checkSend(const MissionPlan& plan) const
{
    if (const auto block = writeBlock(d_->transferInput(OperationKind::MissionWrite))) return blocked(block);
    const auto wires = encodeMission(d_->rules, plan);
    if (!wires) return std::unexpected(wires.error().error);
    return {};
}
int MissionService::refusedRow(const MissionPlan& plan) const
{
    if (writeBlock(d_->transferInput(OperationKind::MissionWrite))) return 0;
    const auto wires = encodeMission(d_->rules, plan);
    return wires ? 0 : wires.error().row;
}
kgc::app::errors::Result<void> MissionService::send(const MissionPlan& plan)
{
    if (const auto block = writeBlock(d_->transferInput(OperationKind::MissionWrite))) return blocked(block);
    if (plan.entries.isEmpty()) return std::unexpected(make(MissionError::NotReady));
    auto wires = encodeMission(d_->rules, plan);
    if (!wires) return std::unexpected(wires.error().error);
    d_->plan = plan;
    d_->lastItemOut = false;
    d_->checking = false;
    d_->fromUnknown = false;
    d_->begin(MissionTransferKind::Upload, false, OperationKind::MissionWrite, QT_TRANSLATE_NOOP("Job", "미션 보내는 중"), true,
              MissionListState::Writing, MissionWriteStep::Sending);
    // 취소 글이 먼저 바뀌도록 MissionTransfer보다 먼저 이어요.
    connect(d_->job, &Job::cancelRequested, this, [this] { d_->cancelUpload(); });
    KGC_LOG_INFO(kCategory, MissionEvent::UploadStarted, "Mission upload started: %1 items, sysid %2", plan.entries.size(),
                 d_->vehicle.sysid());
    d_->transfer->start(MissionProtocol::upload(std::move(*wires), d_->rules.uploadCancel()), MissionTransferKind::Upload, d_->job);
    return {};
}
kgc::app::errors::Result<void> MissionService::checkRead() const
{
    return blocked(readBlock(d_->transferInput(OperationKind::Read)));
}
kgc::app::errors::Result<void> MissionService::read()
{
    if (const auto block = readBlock(d_->transferInput(OperationKind::Read))) return blocked(block);
    d_->startRead(Private::ReadCause::User, false);
    return {};
}
kgc::app::errors::Result<void> MissionService::checkClear() const
{
    return blocked(writeBlock(d_->transferInput(OperationKind::MissionWrite)));
}
kgc::app::errors::Result<void> MissionService::clear()
{
    if (const auto block = writeBlock(d_->transferInput(OperationKind::MissionWrite))) return blocked(block);
    d_->checking = false;
    d_->begin(MissionTransferKind::Clear, false, OperationKind::MissionWrite, QT_TRANSLATE_NOOP("Job", "미션 지우는 중"), false,
              MissionListState::Writing, MissionWriteStep::Clearing);
    KGC_LOG_INFO(kCategory, MissionEvent::ClearStarted, "Mission clear started, sysid %1", d_->vehicle.sysid());
    d_->transfer->start(MissionProtocol::clearing(), MissionTransferKind::Clear, d_->job);
    return {};
}
}
