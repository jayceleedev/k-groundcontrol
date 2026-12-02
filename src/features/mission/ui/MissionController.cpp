// [0.7.0 6.7 T35 T36 T37 T38] specs/features/0.7.0-mission-code.md
// [0.7.0 6.3 6.6-4 6.6-5 6.6-8] specs/features/0.7.0-mission.md
// [0.7.0 6.7] specs/features/0.7.0-mission-code.md
// [0.7.0 6.2 6.6] specs/features/0.7.0-mission.md
#include "MissionController.h"
#include "MissionEditController.h"
#include "MissionEdits.h"
#include "MissionText.h"
#include <kgc/mission/Errors.h>
#include <kgc/vehicle/command/Errors.h>
#include <kgc/vehicle/firmware/MissionRules.h>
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
// 실패 토스트의 마지막 줄, 기체가 보낸 글이에요(v1).
QString vehicleLine(const QString& reason) { return QStringLiteral("\n") + missionText(QT_TRANSLATE_NOOP("Mission", "기체: %1")).arg(reason); }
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
    appendable_.reset();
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
        serviceLinks_.append(connect(service_, &MissionService::actionFinished, this, &MissionController::showFailure));
        serviceLinks_.append(connect(service_, &MissionService::actionReason, this, &MissionController::appendReason));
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
    // 시작·여기부터는 글 대신 글을 정하는 판정 값으로 견줘요(판정을 한 번씩만 셈해요).
    const auto start = startState();
    const auto from = goFromState();
    return {syncText(), syncLevel(), transferText(), canCancel(), canSend(), sendHint(), canRead(), canClear(), readAgain(), armed(),
            start.hidden, int(start.action), int(start.block), from.hidden, int(from.block), listRevision(), progressText()};
}
void MissionController::refreshState()
{
    // 종류를 알고 시작 단계가 없는 기체(그 밖·범용)는 시작 단추를 숨겨요. 기체가 없으면 흐린 채 보여요.
    const auto hidden = topbar_.setHidden(QStringLiteral("mission.start"), service_ && startState().hidden);
    Q_ASSERT(hidden.has_value());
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
bool MissionController::readAgain() const
{
    if (!service_ || service_->job()) return false;
    const int state = service_->sync().state;
    return state == int(MissionListState::Failed) || state == int(MissionListState::Mixed);
}
bool MissionController::armed() const { return service_ && service_->vehicle().states()->arming().armed; }
MissionReadiness MissionController::startState() const
{
    if (!service_) return {false, MissionAction::None, MissionBlock::NoVehicle, 0};
    return service_->readiness(editor_.relation());
}
MissionReadiness MissionController::goFromState() const
{
    // 기체가 없거나 초안 줄(가짜 줄 빼고)을 고르지 않았으면 여기부터는 숨어요.
    const int id = editor_.selectedId();
    if (!service_ || id <= 0) return {true, MissionAction::None, MissionBlock::None, 0};
    return service_->goFromReadiness(indexOfId(editor_.draft().entries, id) + 1, editor_.relation());
}
QString MissionController::restartParam() const { return service_ ? service_->vehicle().plugin().missionRules().restartParam() : QString(); }
QString MissionController::startText() const
{
    const auto start = startState();
    if (start.block == MissionBlock::Running) return missionText(QT_TRANSLATE_NOOP("Mission", "미션 진행 중"));
    // 이어가기를 막는 까닭이 초안·바쁨·재시작 값뿐이면 글은 이어가기 그대로 두고 풍선이 까닭을 말해요(기능 스펙 §6.6-4).
    const bool continuing = start.action == MissionAction::Continue
        && (start.block == MissionBlock::None || start.block == MissionBlock::Unsent || start.block == MissionBlock::Busy
            || start.block == MissionBlock::RestartUnknown || start.block == MissionBlock::RestartOn);
    return continuing ? missionText(QT_TRANSLATE_NOOP("Mission", "이어가기")) : missionText(QT_TRANSLATE_NOOP("Mission", "미션 시작"));
}
QString MissionController::startHint() const { return blockText(startState().block, restartParam()); }
QString MissionController::goFromHint() const { return blockText(goFromState().block, restartParam()); }
QString MissionController::progressText() const
{
    const auto sync = service_ ? service_->sync() : MissionSyncBundle{};
    if (!armed() || sync.currentRow <= 0 || sync.currentRow > sync.total) return missionText(QT_TRANSLATE_NOOP("Mission", "WP —"));
    return missionText(QT_TRANSLATE_NOOP("Mission", "WP %1 / %2")).arg(sync.currentRow).arg(sync.total);
}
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
    const auto outcome = service_ ? service_->lastOutcome() : std::nullopt;
    if (goneKind_ || (outcome && outcome->end == TransferEnd::Failed)) return QStringLiteral("danger");
    return outcome ? QStringLiteral("normal") : QString();
}
bool MissionController::send(int sysid)
{
    if (!isActive(sysid)) return false;
    if (editor_.draft().entries.isEmpty()) {
        emit clearWanted();
        return true;
    }
    const MissionPlan plan = editor_.plan();
    const auto sent = service_->send(plan);
    if (!sent) emit toast(failedText(MissionTransferKind::Upload) + QStringLiteral(". ") + failureText(sent.error(), service_->refusedRow(plan)));
    return sent.has_value();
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
    const auto cleared = service_->clear();
    if (!cleared) emit toast(failedText(MissionTransferKind::Clear) + QStringLiteral(". ") + failureText(cleared.error(), 0));
    return cleared.has_value();
}
bool MissionController::start(int sysid, bool armed, int action, int revision)
{
    // 누른 때와 시동·할 일·목록 판 가운데 하나라도 다르면 사용자가 본 것과 다른 일이 되므로 아무것도 보내지 않아요.
    if (!isActive(sysid) || armed != this->armed() || action != startAction() || revision != service_->listRevision()) return false;
    const auto started = service_->start(editor_.relation());
    if (!started) emit toast(actionFailure(MissionAction(action)) + QStringLiteral(". ") + failureText(started.error(), 0));
    return started.has_value();
}
bool MissionController::goFrom(int sysid, bool armed, int rowId, int revision)
{
    // 시작과 같은 값에 더해, 누르는 동안 다른 줄을 골랐으면 아무것도 보내지 않아요.
    const int index = indexOfId(editor_.draft().entries, rowId);
    if (!isActive(sysid) || armed != this->armed() || revision != service_->listRevision() || rowId != editor_.selectedId() || index < 0)
        return false;
    const auto started = service_->goFrom(index + 1, editor_.relation());
    if (!started) emit toast(actionFailure(MissionAction::GoFrom) + QStringLiteral(". ") + failureText(started.error(), 0));
    return started.has_value();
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
void MissionController::showFailure(MissionAction action, const kgc::app::errors::Result<void>& result, const QString& reason)
{
    // 늦은 기체 글은 바로 앞 실패 토스트에만 붙여요. 다른 결과가 오면 덧붙일 기회는 사라져요.
    appendable_.reset();
    if (result || result.error() == kgc::vehicle::command::make(kgc::vehicle::command::StepError::Preempted)) return;
    QString text = actionFailure(action) + QStringLiteral(". ") + failureText(result.error(), 0);
    if (!reason.isEmpty()) text += vehicleLine(reason);
    else appendable_ = action;
    appendableText_ = text;
    emit toast(text);
}
void MissionController::appendReason(MissionAction action, const QString& reason)
{
    // 늦은 글은 실패 뒤 1초 안에만 오므로 6초 동안 떠 있는 그 토스트는 아직 열려 있어요(토스트는 시간을 다시 세지 않아요).
    if (appendable_ != action) return;
    appendable_.reset();
    emit toast(appendableText_ + vehicleLine(reason));
}
void MissionController::vehicleGone(kgc::vehicle::registry::Vehicle* vehicle)
{
    if (!service_ || &service_->vehicle() != vehicle || !service_->job() || service_->automaticTransfer()) return;
    goneKind_ = runningKind_;
    emit toast(failedText(runningKind_) + QStringLiteral(". ") + errorText(make(MissionError::Gone)));
    emit resultChanged();
}
}
