// [0.7.0 5.9] specs/features/0.7.0-mission-code.md
// [0.7.0 6.3-6 6.3-9] specs/features/0.7.0-mission.md
#include "MissionRun.h"
#include "Constants.h"
#include <kgc/app/scheduler/Timeout.h>
#include <kgc/mission/Errors.h>
#include <kgc/vehicle/command/StepRunner.h>
#include <kgc/vehicle/registry/Vehicle.h>
#include <kgc/vehicle/states/VehicleStates.h>
namespace kgc::mission {
MissionRun::MissionRun(kgc::vehicle::registry::Vehicle& vehicle, QObject* parent)
    : QObject(parent), states_(*vehicle.states()), steps_(*vehicle.steps()),
      confirmTimeout_(new kgc::app::scheduler::Timeout(QStringLiteral("missionSeqConfirm"), this))
{
    // seq를 기다리는 동안 기체가 미션 모드를 떠나면(일시정지·RTL 등) 사용자가 다른 일을 시킨 것이라 조용히 성공으로 끝내요.
    connect(&states_, &kgc::vehicle::states::VehicleStates::armingChanged, this, [this] {
        if (!waiting_ || lastModes_.isEmpty()) return;
        const qint64 mode = states_.arming().modeId;
        if (mode < 0 || !lastModes_.contains(std::uint32_t(mode))) endWait();
    });
    // 다른 명령이 단계 실행기를 쓰기 시작해도 마찬가지예요. 끝날 때의 바뀜(바쁘지 않게 되는 것)은 보지 않아요.
    connect(&steps_, &kgc::vehicle::command::StepRunner::busyChanged, this, [this] {
        if (waiting_ && steps_.busy()) endWait();
    });
    connect(confirmTimeout_, &kgc::app::scheduler::Timeout::expired, this, [this] {
        if (!waiting_) return;
        waiting_ = false;
        emit finished(action_, std::unexpected(make(MissionError::SeqNotChanged)), QString());
    });
}
void MissionRun::start(MissionAction action, QList<kgc::vehicle::firmware::CommandStep> steps, std::optional<SeqRange> confirm)
{
    if (waiting_) endWait();
    const int run = ++run_;
    action_ = action;
    confirm_ = confirm;
    lastModes_ = steps.isEmpty() ? QList<std::uint32_t>() : steps.last().confirmModes;
    seen_ = false;
    running_ = true;
    steps_.start(std::move(steps), false, this,
        [this, run, action](kgc::app::errors::Result<void> result, const QString& reason) { stepsDone(run, action, result, reason); },
        [this, action](const QString& reason) { emit reasonArrived(action, reason); });
}
void MissionRun::receiveSeq(int seq)
{
    lastSeq_ = seq;
    // 떠 있는 자리의 항목은 곧바로 끝나 seq가 벌써 다음일 수 있어, 실행이 시작된 때부터 범위 안의 seq를 기억해요.
    if (!(running_ || waiting_) || !inRange(seq)) return;
    seen_ = true;
    if (waiting_) endWait();
}
void MissionRun::stepsDone(int run, MissionAction action, const kgc::app::errors::Result<void>& result, const QString& reason)
{
    // 앞 실행이 끼어들기로 끝난 것이면 그 동작의 끝만 알려요(지금 실행의 상태는 건드리지 않아요).
    if (run != run_) {
        emit finished(action, result, reason);
        return;
    }
    running_ = false;
    if (!result || !confirm_ || seen_ || (lastSeq_ && inRange(*lastSeq_))) {
        emit finished(action, result, reason);
        return;
    }
    waiting_ = true;
    confirmTimeout_->start(kSeqConfirmTimeout);
}
void MissionRun::endWait()
{
    waiting_ = false;
    confirmTimeout_->stop();
    emit finished(action_, {}, QString());
}
bool MissionRun::inRange(int seq) const { return confirm_ && seq >= confirm_->from && seq <= confirm_->to; }
}
