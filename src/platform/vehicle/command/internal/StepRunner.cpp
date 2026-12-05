// [0.8.0 2.12] specs/features/0.8.0-addon-code.md
// [0.7.0 2.4 T1] specs/features/0.7.0-mission-code.md
// [0.6.0 5.11.5] specs/features/0.6.0-fly.md
#include <kgc/vehicle/command/StepRunner.h>
#include "Constants.h"
#include "StepPacking.h"
#include <kgc/app/scheduler/Timeout.h>
#include <kgc/vehicle/states/VehicleStates.h>
#include <QPointer>
#include <optional>
#include <utility>
namespace kgc::vehicle::command {
using kgc::app::errors::Result;
using kgc::app::scheduler::Timeout;
using kgc::vehicle::firmware::CommandStep;
using kgc::vehicle::states::VehicleStates;
namespace {
// 확인할 모드가 없거나, 지금 모드가 그 목록에 있으면 참이에요.
bool modeMatches(const CommandStep& step, qint64 modeId)
{
    return step.confirmModes.isEmpty() || (modeId >= 0 && step.confirmModes.contains(static_cast<std::uint32_t>(modeId)));
}
}
struct StepRunner::Private {
    StepRunner* owner;
    CommandQueue& queue;
    VehicleStates& states;
    Timeout* confirmTimer;
    Timeout* graceTimer;
    int run = 0;
    bool active = false;
    // 플러그인의 모드 바꾸기처럼 앱의 실행에 지는 실행이에요. busy를 켜지 않아요.
    bool yielding = false;
    // busyChanged로 마지막에 알린 값이에요.
    bool announced = false;
    QList<CommandStep> steps = {};
    qsizetype index = 0;
    bool preempt = false;
    QPointer<QObject> context = {};
    Done done = {};
    Late late = {};
    bool waiting = false;
    std::optional<StepError> waitError = {};
    QString reason = {};
    // 이유 없이 실패한 뒤 늦은 이유를 듣는 중인지예요.
    bool listening = false;

    void announce()
    {
        const bool now = active && !yielding;
        if (now == announced) return;
        announced = now;
        emit owner->busyChanged();
    }
    void sendStep()
    {
        const auto& step = steps[index];
        CommandOptions options;
        options.kind = outboundKindOf(step);
        options.preempt = preempt && index == 0;
        // 밀린 양보 단계가 앱의 첫 단계를 붙잡는 시간을 한 번의 ACK 대기(1.2초)로 줄여요.
        if (yielding) options.retries = 0;
        // 끝난 실행의 늦은 응답은 실행 번호가 달라 버려요.
        auto answered = [this, current = run](CommandResult result) { if (current == run && active) receive(result); };
        // 문맥은 늘 이 실행기예요. 끼어들기는 같은 문맥으로 줄 선 명령만 지워요(0.6.0 §5.3).
        if (step.form == kgc::vehicle::firmware::CommandForm::Long)
            queue.send(toCommandLong(step), options, std::move(answered), owner);
        else
            queue.send(toCommandInt(step), options, std::move(answered), owner);
    }
    void receive(const CommandResult& result)
    {
        // 시동 끄기·비상 정지 단계는 ACK가 끼어든 명령의 늦은 응답일 수 있어 HEARTBEAT 시동 상태로 정해요.
        const bool disarming = steps[index].confirmArmed == false;
        if (result.failure) {
            if (disarming && *result.failure == CommandFailure::Timeout && confirmed()) { next(); return; }
            end(std::unexpected(make(errorOf(*result.failure))));
            return;
        }
        const auto ack = result.result.value_or(MAV_RESULT_FAILED);
        if (ack != MAV_RESULT_ACCEPTED && !disarming) {
            // 거부된 시동 뒤 조종기로 시동이 걸려도 다음 단계(NAV_TAKEOFF)를 보내지 않게 곧바로 끝내요.
            end(std::unexpected(make(errorOf(ack))));
            return;
        }
        if (confirmed()) { next(); return; }
        waitError = ack == MAV_RESULT_ACCEPTED ? std::nullopt : std::optional<StepError>(errorOf(ack));
        waiting = true;
        confirmTimer->start(kConfirmTimeout);
    }
    bool confirmed() const
    {
        const auto arming = states.arming();
        const auto& step = steps[index];
        return modeMatches(step, arming.modeId) && (!step.confirmArmed || arming.armed == *step.confirmArmed);
    }
    void armingReceived()
    {
        if (!waiting || !confirmed()) return;
        waiting = false;
        confirmTimer->stop();
        next();
    }
    void confirmExpired()
    {
        if (!waiting) return;
        waiting = false;
        if (waitError) { end(std::unexpected(make(*waitError))); return; }
        const bool modeOk = modeMatches(steps[index], states.arming().modeId);
        end(std::unexpected(make(modeOk ? StepError::ArmNotChanged : StepError::ModeNotChanged)));
    }
    void messageReceived(const kgc::vehicle::states::VehicleMessage& message)
    {
        if (!kgc::vehicle::states::isReason(message)) return;
        if (active) { reason = message.text; return; }
        // 실패가 끝난 뒤 1초 안에 온 첫 이유는 늦게 온 까닭으로 한 번만 알려요.
        if (!listening) return;
        listening = false;
        graceTimer->stop();
        // 부르는 동안 새 실행이 시작되면 late가 바뀌므로 먼저 꺼내요.
        const auto call = std::exchange(late, {});
        if (context && call) call(message.text);
    }
    void next()
    {
        ++index;
        if (index >= steps.size()) end({});
        else sendStep();
    }
    void end(Result<void> result)
    {
        finish(std::move(result));
        announce();
    }
    void finish(Result<void> result)
    {
        waiting = false;
        confirmTimer->stop();
        active = false;
        const bool quiet = result.has_value() || result.error() == make(StepError::Preempted);
        const QString text = quiet ? QString{} : reason;
        steps.clear();
        reason.clear();
        // ArduPilot은 시동 거부 이유를 ACK 뒤에 보내므로, 이유 없이 실패했으면 1초 더 들어요.
        listening = !quiet && text.isEmpty();
        if (listening) graceTimer->start(kReasonGrace);
        else graceTimer->stop();
        // done이 새 실행을 시작하면 이 값들이 바뀌므로 듣기를 먼저 정하고 함수를 꺼내서 불러요.
        const auto call = std::exchange(done, {});
        if (context && call) call(std::move(result), text);
    }
};
StepRunner::StepRunner(CommandQueue& queue, VehicleStates& states, QObject* parent)
    : QObject(parent),
      d_(new Private{this, queue, states, new Timeout(QStringLiteral("stepConfirm"), this),
                     new Timeout(QStringLiteral("stepReasonGrace"), this)})
{
    connect(&states, &VehicleStates::vehicleMessage, this, [this](const auto& message) { d_->messageReceived(message); });
    connect(&states, &VehicleStates::armingChanged, this, [this] { d_->armingReceived(); });
    connect(d_->confirmTimer, &Timeout::expired, this, [this] { d_->confirmExpired(); });
    connect(d_->graceTimer, &Timeout::expired, this, [this] { d_->listening = false; });
}
StepRunner::~StepRunner() = default;
bool StepRunner::busy() const { return d_->active && !d_->yielding; }
bool StepRunner::running() const { return d_->active; }
void StepRunner::start(QList<CommandStep> steps, bool preempt, QObject* context, Done done, Late late, bool yielding)
{
    const bool wasYielding = d_->active && d_->yielding;
    // 남은 실행은 밀린 것으로 먼저 끝내요(시동 끄기·비상 정지가 이렇게 불러요).
    if (d_->active) d_->end(std::unexpected(make(StepError::Preempted)));
    // 밀린 양보 실행의 단계가 아직 줄에 있으면 빼요. 앱의 동작이 시작된 뒤에 플러그인의 모드 명령이 나가지 않게요.
    if (wasYielding) d_->queue.withdraw(this);
    d_->yielding = yielding;
    d_->listening = false;
    d_->graceTimer->stop();
    ++d_->run;
    d_->active = true;
    d_->steps = std::move(steps);
    d_->index = 0;
    d_->preempt = preempt;
    d_->context = context;
    d_->done = std::move(done);
    d_->late = std::move(late);
    // 보낼 것이 없으면 바쁨이 바뀌지 않은 것으로 봐서 알리지 않아요.
    if (d_->steps.isEmpty()) { d_->finish({}); return; }
    d_->sendStep();
    d_->announce();
}
}
