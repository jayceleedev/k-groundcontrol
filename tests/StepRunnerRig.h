// [0.7.0 7.1.1 T1] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/app/scheduler/Scheduler.h>
#include <kgc/comm/mavlink/Mavlink.h>
#include <kgc/vehicle/command/CommandQueue.h>
#include <kgc/vehicle/command/Errors.h>
#include <kgc/vehicle/command/StepRunner.h>
#include <kgc/vehicle/firmware/FirmwarePluginFactory.h>
#include <kgc/vehicle/outbound/Errors.h>
#include <kgc/vehicle/states/VehicleStateOwner.h>
#include <kgc/vehicle/states/VehicleStates.h>
#include <QCoreApplication>
#include <QElapsedTimer>
#include <QStringList>
#include <algorithm>
#include <memory>
/** 큐가 보낸 명령을 기록하는 가짜 송신 함수예요. 링크가 내려가 있으면 오류만 돌려주고 적지 않아요. */
class FakeSender {
public:
    QList<std::uint16_t> commands;
    QList<kgc::vehicle::outbound::OutboundKind> kinds;
    QList<mavlink_message_t> frames;
    bool linkUp = true;
    kgc::vehicle::command::CommandQueue::SendFn fn()
    {
        return [this](kgc::vehicle::outbound::OutboundKind kind,
                      kgc::vehicle::outbound::VehicleSender::PackFn pack) -> kgc::app::errors::Result<void> {
            if (!linkUp) return std::unexpected(kgc::vehicle::outbound::make(kgc::vehicle::outbound::OutboundError::NoLink));
            mavlink_message_t message{};
            pack(255, 190, 0, message);
            kinds << kind;
            frames << message;
            commands << (message.msgid == MAVLINK_MSG_ID_COMMAND_INT ? mavlink_msg_command_int_get_command(&message)
                                                                     : mavlink_msg_command_long_get_command(&message));
            return {};
        };
    }
};
/** 단계 오류의 열거 이름을 만들어요(기록 비교용). */
inline QString stepErrorName(kgc::app::errors::ErrorCode error)
{
    using kgc::vehicle::command::StepError;
    if (error.module != kgc::vehicle::command::kModuleId) return QStringLiteral("?");
    switch (static_cast<StepError>(error.code)) {
    case StepError::NoLink: return QStringLiteral("NoLink");
    case StepError::NoAck: return QStringLiteral("NoAck");
    case StepError::Denied: return QStringLiteral("Denied");
    case StepError::Unsupported: return QStringLiteral("Unsupported");
    case StepError::TemporarilyRejected: return QStringLiteral("TemporarilyRejected");
    case StepError::Failed: return QStringLiteral("Failed");
    case StepError::ModeNotChanged: return QStringLiteral("ModeNotChanged");
    case StepError::ArmNotChanged: return QStringLiteral("ArmNotChanged");
    case StepError::Preempted: return QStringLiteral("Preempted");
    case StepError::Gone: return QStringLiteral("Gone");
    }
    return QStringLiteral("?");
}
/** 큐의 송신과 응답 전달이 이벤트 루프를 거치므로 다섯 번 돌려요. */
inline void settle()
{
    for (int round = 0; round < 5; ++round) QCoreApplication::processEvents();
}
// 벡터가 쓰는 단계 다섯이에요. 나머지 칸은 기본값이에요.
inline kgc::vehicle::firmware::CommandStep mode4()
{
    kgc::vehicle::firmware::CommandStep step;
    step.command = MAV_CMD_DO_SET_MODE;
    step.param1 = 1;
    step.param2 = 4;
    step.confirmModes = {4};
    return step;
}
inline kgc::vehicle::firmware::CommandStep arm()
{
    kgc::vehicle::firmware::CommandStep step;
    step.command = MAV_CMD_COMPONENT_ARM_DISARM;
    step.param1 = 1;
    step.confirmArmed = true;
    return step;
}
inline kgc::vehicle::firmware::CommandStep disarm()
{
    kgc::vehicle::firmware::CommandStep step;
    step.command = MAV_CMD_COMPONENT_ARM_DISARM;
    step.confirmArmed = false;
    return step;
}
inline kgc::vehicle::firmware::CommandStep takeoff()
{
    kgc::vehicle::firmware::CommandStep step;
    step.command = MAV_CMD_NAV_TAKEOFF;
    step.param7 = 20;
    return step;
}
inline kgc::vehicle::firmware::CommandStep start300()
{
    kgc::vehicle::firmware::CommandStep step;
    step.command = MAV_CMD_MISSION_START;
    step.confirmModes = {3, 27};
    step.confirmArmed = true;
    return step;
}
/** 실제 큐·상태·플러그인에 물린 실행기 한 벌이에요. 끝과 늦은 이유를 log에 차례로 적어요. */
struct Rig {
    FakeSender sender;
    kgc::vehicle::command::CommandQueue queue{sender.fn(), 7};
    kgc::vehicle::states::VehicleStates states;
    std::unique_ptr<kgc::vehicle::firmware::FirmwarePlugin> plugin =
        kgc::vehicle::firmware::FirmwarePluginFactory::create(MAV_AUTOPILOT_ARDUPILOTMEGA);
    kgc::app::scheduler::Scheduler scheduler;
    kgc::vehicle::states::VehicleStateOwner owner{states, *plugin, scheduler, 7};
    kgc::vehicle::command::StepRunner runner{queue, states, nullptr};
    QObject a;
    QObject b;
    QObject other;
    QStringList log;
    // 다른 문맥의 명령(512)이 끝난 결과예요.
    QStringList otherResults;
    // done이 불린 시각(ms)이에요. clock을 시작한 벡터만 봐요.
    QElapsedTimer clock;
    QList<qint64> doneAt;

    kgc::vehicle::command::StepRunner::Done doneLog()
    {
        return [this](kgc::app::errors::Result<void> result, const QString& reason) {
            log << QStringLiteral("done %1|%2").arg(result ? QStringLiteral("ok") : stepErrorName(result.error()), reason);
            doneAt << (clock.isValid() ? clock.elapsed() : -1);
        };
    }
    kgc::vehicle::command::StepRunner::Late lateLog()
    {
        return [this](const QString& reason) { log << QStringLiteral("late %1").arg(reason); };
    }
    void start(QList<kgc::vehicle::firmware::CommandStep> steps, bool preempt, QObject* context)
    {
        runner.start(std::move(steps), preempt, context, doneLog(), lateLog());
    }
    void start(QList<kgc::vehicle::firmware::CommandStep> steps, bool preempt = false) { start(std::move(steps), preempt, &a); }
    void heartbeat(bool armed, std::uint32_t mode)
    {
        mavlink_message_t message{};
        mavlink_msg_heartbeat_pack(7, 1, &message, MAV_TYPE_QUADROTOR, MAV_AUTOPILOT_ARDUPILOTMEGA,
                                   armed ? MAV_MODE_FLAG_SAFETY_ARMED : 0, mode, MAV_STATE_ACTIVE);
        owner.consume(message);
    }
    void text(int severity, const QByteArray& words)
    {
        mavlink_statustext_t status{};
        status.severity = static_cast<std::uint8_t>(severity);
        std::copy_n(words.constData(), std::min<qsizetype>(words.size(), sizeof(status.text)), status.text);
        mavlink_message_t message{};
        mavlink_msg_statustext_encode(7, 1, &message, &status);
        owner.consume(message);
    }
    void ack(std::uint16_t command, MAV_RESULT result) { queue.receiveAck(command, result); }
    /** 다른 문맥의 명령 512(REQUEST_MESSAGE)를 넣고 결과를 otherResults에 적어요. */
    void sendOther()
    {
        kgc::vehicle::command::CommandLong request;
        request.command = MAV_CMD_REQUEST_MESSAGE;
        queue.send(request, {}, [this](kgc::vehicle::command::CommandResult result) {
            using kgc::vehicle::command::CommandFailure;
            if (result.result == MAV_RESULT_ACCEPTED) otherResults << QStringLiteral("ACCEPTED");
            else if (result.failure == CommandFailure::Preempted) otherResults << QStringLiteral("Preempted");
            else otherResults << QStringLiteral("?");
        }, &other);
    }
};
using Commands = QList<std::uint16_t>;
