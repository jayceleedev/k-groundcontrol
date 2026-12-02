// [0.7.0 6.7] specs/features/0.7.0-mission-code.md
// [0.7.0 6.2 6.6] specs/features/0.7.0-mission.md
#include "MissionController.h"
#include "MissionEditController.h"
#include "MissionText.h"
#include <kgc/mission/Errors.h>
#include <kgc/vehicle/registry/VehicleRegistry.h>
#include <kgc/vehicle/states/VehicleStates.h>
#include <QCoreApplication>
namespace kgc::mission {
namespace {
QString missionText(const char* key) { return QCoreApplication::translate("Mission", key); }
// 결과 줄·토스트의 머리 글이에요(o6·o6b·o6c).
QString failedText(MissionTransferKind kind)
{
    switch (kind) {
    case MissionTransferKind::Upload: return missionText(QT_TRANSLATE_NOOP("Mission", "미션 보내기 실패"));
    case MissionTransferKind::Download: return missionText(QT_TRANSLATE_NOOP("Mission", "미션 받기 실패"));
    case MissionTransferKind::Clear: return missionText(QT_TRANSLATE_NOOP("Mission", "미션 지우기 실패"));
    }
    return {};
}
// 기체 목록의 줄 수 글이에요(o7·o7b).
QString countText(int count)
{
    return count == 0 ? missionText(QT_TRANSLATE_NOOP("Mission", "기체 미션 비어 있음"))
                      : missionText(QT_TRANSLATE_NOOP("Mission", "기체에 항목 %1개")).arg(count);
}
// 받은 적 없이 서비스에 묶일 때 도는 전송의 종류를 상태에서 읽어요.
MissionTransferKind transferKindOf(const MissionService& service)
{
    if (service.sync().state == int(MissionListState::Reading)) return MissionTransferKind::Download;
    return service.writeStep() == MissionWriteStep::Clearing ? MissionTransferKind::Clear : MissionTransferKind::Upload;
}
}
MissionController::MissionController(MissionEditor& editor, kgc::ui::TopbarSlot& topbar)
    : QObject(&editor), editor_(editor), topbar_(topbar)
{
    Q_ASSERT(!instance_);
    instance_ = this;
    connect(&editor_, &MissionEditor::serviceChanged, this, &MissionController::rebind);
    for (auto signal : {&MissionEditor::relationChanged, &MissionEditor::draftChanged, &MissionEditor::placesChanged,
                        &MissionEditor::selectedChanged, &MissionEditor::kindChanged})
        connect(&editor_, signal, this, &MissionController::refreshState);
    // 끌기가 끝난 다음 차례에 기다리던 "기체에서 받기"를 해요(그 신호를 낸 편집기 함수가 끝난 뒤).
    connect(&editor_, &MissionEditor::dragChanged, this, [this] {
        if (editor_.dragId() != 0 || !takeAfterDrag_) return;
        takeAfterDrag_ = false;
        takeList();
    }, Qt::QueuedConnection);
    connect(&editor_.vehicles(), &kgc::vehicle::registry::VehicleRegistry::vehicleRemoved, this, &MissionController::vehicleGone);
    rebind();
}
MissionController* MissionController::create(QQmlEngine* engine, QJSEngine*)
{
    Q_ASSERT(instance_ && instance_->thread() == engine->thread());
    QQmlEngine::setObjectOwnership(instance_, QQmlEngine::CppOwnership);
    return instance_;
}
void MissionController::rebind()
{
    for (const auto& link : std::as_const(serviceLinks_)) disconnect(link);
    serviceLinks_.clear();
    service_ = editor_.service();
    if (service_) goneKind_.reset();
    takeWaiting_ = false;
    takeAfterDrag_ = false;
    if (service_) {
        if (service_->job()) runningKind_ = transferKindOf(*service_);
        for (auto signal : {&MissionService::listChanged, &MissionService::kindChanged, &MissionService::readinessChanged})
            serviceLinks_.append(connect(service_, signal, this, &MissionController::refreshState));
        serviceLinks_.append(connect(service_, &MissionService::syncChanged, this, [this] {
            refreshState();
            emit resultChanged();
        }));
        serviceLinks_.append(connect(service_->vehicle().states(), &kgc::vehicle::states::VehicleStates::armingChanged, this,
                                     &MissionController::refreshState));
        serviceLinks_.append(connect(service_, &MissionService::jobChanged, this, &MissionController::rebindJob));
        serviceLinks_.append(connect(service_, &MissionService::transferStarted, this, [this](MissionTransferKind kind, bool automatic) {
            runningKind_ = kind;
            if (!automatic) goneKind_.reset();
            emit resultChanged();
        }));
        serviceLinks_.append(connect(service_, &MissionService::transferFinished, this, &MissionController::finishTransfer));
    }
    emit vehicleChanged();
    rebindJob();
    emit resultChanged();
}
void MissionController::rebindJob()
{
    for (const auto& link : std::as_const(jobLinks_)) disconnect(link);
    jobLinks_.clear();
    job_ = service_ ? service_->job() : nullptr;
    // 서비스가 지워질 때 Job이 실패로 끝나며 cancellableChanged를 내요. 그때는 서비스의 속이 사라지는 중이라 다음 차례에 다시 봐요.
    if (job_) jobLinks_.append(connect(job_, &kgc::app::job::Job::cancellableChanged, this, &MissionController::refreshState,
                                       Qt::QueuedConnection));
    emit jobChanged();
    refreshState();
}
QVariantList MissionController::stateSnapshot() const
{
    return {syncText(), syncLevel(), transferText(), canCancel(), canSend(), sendHint(), canRead(), canClear(), readAgain()};
}
void MissionController::refreshState()
{
    // 편집기·서비스·HEARTBEAT마다 오는 알림을 그대로 넘기지 않고, 보이는 값의 모음이 바뀐 때만 알려요.
    auto now = stateSnapshot();
    if (now == state_) return;
    state_ = std::move(now);
    emit stateChanged();
}
bool MissionController::isActive(int sysid) const
{
    return service_ && service_->vehicle().sysid() == sysid && editor_.vehicles().active() == &service_->vehicle();
}
bool MissionController::hasVehicle() const { return service_; }
int MissionController::sysid() const { return service_ ? service_->vehicle().sysid() : -1; }
QString MissionController::syncText() const
{
    if (!service_) return {};
    const auto sync = service_->sync();
    const int done = service_->transferDone();
    const int total = service_->transferTotal();
    switch (MissionListState(sync.state)) {
    case MissionListState::Unknown: return missionText(QT_TRANSLATE_NOOP("Mission", "기체 미션 아직 모름"));
    case MissionListState::Reading:
        return total > 0 ? missionText(QT_TRANSLATE_NOOP("Mission", "기체 미션 받는 중 %1 / %2")).arg(done).arg(total)
                         : missionText(QT_TRANSLATE_NOOP("Mission", "기체 미션 받는 중"));
    case MissionListState::Writing:
        switch (service_->writeStep()) {
        case MissionWriteStep::Cancelling: return missionText(QT_TRANSLATE_NOOP("Mission", "보내기 취소 중"));
        case MissionWriteStep::Checking: return missionText(QT_TRANSLATE_NOOP("Mission", "기체 미션 확인 중"));
        case MissionWriteStep::Clearing: return missionText(QT_TRANSLATE_NOOP("Mission", "기체 미션 지우는 중"));
        case MissionWriteStep::None:
        case MissionWriteStep::Sending: break;
        }
        return total > 0 ? missionText(QT_TRANSLATE_NOOP("Mission", "기체로 보내는 중 %1 / %2")).arg(done).arg(total)
                         : missionText(QT_TRANSLATE_NOOP("Mission", "기체로 보내는 중"));
    case MissionListState::Mixed: return missionText(QT_TRANSLATE_NOOP("Mission", "기체에 일부만 저장됐을 수 있음"));
    case MissionListState::Failed: return missionText(QT_TRANSLATE_NOOP("Mission", "기체 미션 받기 실패"));
    case MissionListState::Known: break;
    }
    if (sync.rejected || !sync.rejectText.isEmpty()) {
        return sync.rejectText.isEmpty() ? missionText(QT_TRANSLATE_NOOP("Mission", "기체가 미션 거부"))
                                         : missionText(QT_TRANSLATE_NOOP("Mission", "기체가 미션 거부: %1")).arg(sync.rejectText);
    }
    const bool vehicleEmpty = service_->list().isEmpty();
    if (editor_.relation() == DraftRelation::Same)
        return vehicleEmpty ? missionText(QT_TRANSLATE_NOOP("Mission", "기체에 미션 없음")) : missionText(QT_TRANSLATE_NOOP("Mission", "기체와 같음"));
    return vehicleEmpty ? missionText(QT_TRANSLATE_NOOP("Mission", "이 미션은 기체에 없음"))
                        : missionText(QT_TRANSLATE_NOOP("Mission", "보내지 않은 변경 있음"));
}
QString MissionController::syncLevel() const
{
    if (!service_) return {};
    const auto sync = service_->sync();
    switch (MissionListState(sync.state)) {
    case MissionListState::Unknown:
    case MissionListState::Reading:
    case MissionListState::Writing: return QStringLiteral("idle");
    case MissionListState::Mixed: return QStringLiteral("warn");
    case MissionListState::Failed: return QStringLiteral("danger");
    case MissionListState::Known: break;
    }
    if (sync.rejected || !sync.rejectText.isEmpty()) return QStringLiteral("danger");
    if (editor_.relation() == DraftRelation::Same) return service_->list().isEmpty() ? QStringLiteral("idle") : QStringLiteral("ok");
    return QStringLiteral("warn");
}
QString MissionController::transferText() const
{
    if (!service_ || !service_->job() || service_->transferTotal() <= 0) return {};
    return missionText(QT_TRANSLATE_NOOP("Mission", "%1 / %2")).arg(service_->transferDone()).arg(service_->transferTotal());
}
bool MissionController::canCancel() const
{
    return service_ && service_->job() && !service_->automaticTransfer() && service_->job()->cancellable();
}
bool MissionController::canSend() const { return sendHint().isEmpty(); }
QString MissionController::sendHint() const
{
    if (!service_) return missionText(QT_TRANSLATE_NOOP("Mission", "기체 없음"));
    const MissionPlan plan = editor_.plan();
    if (const auto check = service_->checkSend(plan); !check) {
        if (check.error() == make(MissionError::InMission))
            return missionText(QT_TRANSLATE_NOOP("Mission", "미션 진행 중. 일시정지 또는 시동 끄기 후 보내기 가능"));
        return failureText(check.error(), service_->refusedRow(plan));
    }
    if (editor_.relation() == DraftRelation::Same)
        return service_->list().isEmpty() ? missionText(QT_TRANSLATE_NOOP("Mission", "기체에 미션 없음"))
                                          : missionText(QT_TRANSLATE_NOOP("Mission", "기체와 같음"));
    if (plan.entries.isEmpty() && !service_->listKnown()) return missionText(QT_TRANSLATE_NOOP("Mission", "기체 미션 아직 모름"));
    return {};
}
bool MissionController::canRead() const
{
    if (!service_) return false;
    const auto check = service_->checkRead();
    return check || (service_->listKnown() && check.error() == make(MissionError::Busy));
}
bool MissionController::canClear() const { return service_ && service_->checkClear(); }
bool MissionController::readAgain() const
{
    if (!service_ || service_->job()) return false;
    const int state = service_->sync().state;
    return state == int(MissionListState::Failed) || state == int(MissionListState::Mixed);
}
QObject* MissionController::job() const { return service_ ? service_->job() : nullptr; }
bool MissionController::transferring() const { return service_ && service_->job() && !service_->automaticTransfer(); }
QString MissionController::resultText() const
{
    if (goneKind_) return failedText(*goneKind_) + QStringLiteral(". ") + errorText(make(MissionError::Gone));
    if (!service_) return {};
    const auto outcome = service_->lastOutcome();
    if (!outcome) return {};
    const bool known = service_->listKnown();
    const int count = int(service_->list().size());
    switch (outcome->end) {
    case TransferEnd::Done:
        switch (outcome->kind) {
        case MissionTransferKind::Upload: return missionText(QT_TRANSLATE_NOOP("Mission", "보내기 완료"));
        case MissionTransferKind::Download: return missionText(QT_TRANSLATE_NOOP("Mission", "받기 완료"));
        case MissionTransferKind::Clear: return missionText(QT_TRANSLATE_NOOP("Mission", "지우기 완료"));
        }
        return {};
    case TransferEnd::Failed: {
        QString text = failedText(outcome->kind);
        if (outcome->error) text += QStringLiteral(". ") + failureText(*outcome->error, outcome->row);
        // 보내기·지우기가 실패하면 조용히 다시 받으므로, 다 받은 뒤 기체에 남은 줄 수를 다음 줄에 붙여요.
        if (outcome->kind != MissionTransferKind::Download && known) text += QStringLiteral("\n") + countText(count);
        return text;
    }
    case TransferEnd::Cancelled:
        if (outcome->kind == MissionTransferKind::Download) return missionText(QT_TRANSLATE_NOOP("Mission", "받기 취소 완료"));
        if (outcome->kind != MissionTransferKind::Upload) return {};
        if (!known) return missionText(QT_TRANSLATE_NOOP("Mission", "보내기 취소 완료. 기체 미션 아직 모름"));
        return count == 0 ? missionText(QT_TRANSLATE_NOOP("Mission", "보내기 취소 완료. 기체 미션 비어 있음"))
                          : missionText(QT_TRANSLATE_NOOP("Mission", "보내기 취소 완료. 기체에 항목 %1개")).arg(count);
    }
    return {};
}
QString MissionController::resultLevel() const
{
    if (goneKind_) return QStringLiteral("danger");
    if (!service_) return {};
    const auto outcome = service_->lastOutcome();
    if (!outcome) return {};
    return outcome->end == TransferEnd::Failed ? QStringLiteral("danger") : QStringLiteral("normal");
}
bool MissionController::send(int sysid)
{
    if (!isActive(sysid)) return false;
    if (editor_.draft().entries.isEmpty()) {
        emit clearWanted();
        return true;
    }
    const MissionPlan plan = editor_.plan();
    if (const auto sent = service_->send(plan); !sent) {
        emit toast(failedText(MissionTransferKind::Upload) + QStringLiteral(". ") + failureText(sent.error(), service_->refusedRow(plan)));
        return false;
    }
    return true;
}
bool MissionController::read(int sysid, bool take)
{
    if (!isActive(sysid)) return false;
    const bool known = service_->listKnown();
    bool took = false;
    if (take && known && editor_.takeVehicleList()) {
        took = true;
        if (auto* edit = MissionEditController::instance()) emit edit->viewWanted();
    }
    const auto started = service_->read();
    if (!started) {
        // 이미 초안이 된 목록을 도는 받기가 다시 받아 오므로, 그 때문에 막힌 받기는 알리지 않아요.
        if (took && started.error() == make(MissionError::Busy)) return true;
        emit toast(failedText(MissionTransferKind::Download) + QStringLiteral(". ") + failureText(started.error(), 0));
        return took;
    }
    if (take && !known) takeWaiting_ = true;
    return true;
}
bool MissionController::clear(int sysid)
{
    if (!isActive(sysid)) return false;
    if (const auto cleared = service_->clear(); !cleared) {
        emit toast(failedText(MissionTransferKind::Clear) + QStringLiteral(". ") + failureText(cleared.error(), 0));
        return false;
    }
    return true;
}
void MissionController::cancel()
{
    if (auto* running = service_ ? service_->job() : nullptr; running && running->cancellable()) running->cancel();
}
void MissionController::finishTransfer(const TransferOutcome& outcome)
{
    if (takeWaiting_ && outcome.kind == MissionTransferKind::Download && !outcome.automatic) {
        takeWaiting_ = false;
        if (outcome.end == TransferEnd::Done) {
            if (editor_.dragId() != 0) takeAfterDrag_ = true;
            else takeList();
        }
    }
    if (outcome.end == TransferEnd::Failed && !outcome.automatic) {
        QString text = failedText(outcome.kind);
        if (outcome.error) text += QStringLiteral(". ") + failureText(*outcome.error, outcome.row);
        emit toast(text);
    }
    emit resultChanged();
}
void MissionController::takeList()
{
    // 손대지 않은 초안이 이미 그 목록을 따라갔으면 단계를 더하지 않고 보기만 옮겨요(6.2-16).
    const bool followed = editor_.relation() == DraftRelation::Same && editor_.draft().document.origin == MissionOrigin::Vehicle;
    if (!followed && !editor_.takeVehicleList()) return;
    if (auto* edit = MissionEditController::instance()) emit edit->viewWanted();
}
void MissionController::vehicleGone(kgc::vehicle::registry::Vehicle* vehicle)
{
    if (!service_ || &service_->vehicle() != vehicle || !service_->job() || service_->automaticTransfer()) return;
    goneKind_ = runningKind_;
    emit toast(failedText(runningKind_) + QStringLiteral(". ") + errorText(make(MissionError::Gone)));
    emit resultChanged();
}
}
