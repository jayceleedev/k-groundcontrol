// [0.8.0 5.4 5.12] specs/features/0.8.0-addon-code.md
#include "PluginCommandsPrivate.h"
#include "Constants.h"
#include "Events.h"
#include "ModeGate.h"
#include <kgc/addon/ModuleId.h>
#include <kgc/app/log/Log.h>
#include <kgc/vehicle/command/StepRunner.h>
#include <kgc/vehicle/outbound/Errors.h>
#include <kgc/vehicle/outbound/VehicleSender.h>
#include <kgc/vehicle/safety/VehicleScope.h>
#include <kgc/vehicle/states/AppMessages.h>
#include <QCoreApplication>
#include <QEvent>
namespace kgc::addon {
namespace {
using kgc::vehicle::command::CommandFailure;
using kgc::vehicle::command::CommandInt;
using kgc::vehicle::command::CommandLong;
using kgc::vehicle::command::CommandOptions;
using kgc::vehicle::command::CommandQueue;
using kgc::vehicle::command::CommandResult;
using kgc::vehicle::registry::Vehicle;
using Done = std::function<void(const QVariantMap&)>;

// 받은 명령 객체를 큐가 보내는 꼴로 옮겨요. COMMAND_INT는 param1~4와 frame·x·y·z만 써요.
CommandLong commandLongOf(const CommandRequest& request)
{
    const auto& p = request.params;
    return {std::uint16_t(request.command), p[0], p[1], p[2], p[3], p[4], p[5], p[6], std::uint8_t(request.targetCompid)};
}

CommandInt commandIntOf(const CommandRequest& request)
{
    const auto& p = request.params;
    return {std::uint16_t(request.command), request.frame, p[0], p[1], p[2], p[3], request.x, request.y, request.z,
            std::uint8_t(request.targetCompid)};
}

void sendRequest(CommandQueue& queue, const CommandRequest& request, CommandOptions options, std::function<void(CommandResult)> done,
                 QObject* context)
{
    if (request.intForm) queue.send(commandIntOf(request), options, std::move(done), context);
    else queue.send(commandLongOf(request), options, std::move(done), context);
}
}

PluginCommands::PluginCommands(kgc::vehicle::safety::ArmedPolicy& policy, const ModeGate& modes, ProblemFn problem, QObject* parent)
    : QObject(parent), d_(std::make_unique<Private>(*this, policy, modes, std::move(problem)))
{
}

PluginCommands::~PluginCommands()
{
    // AddonHost와 함께 지워지는 때가 앱 끝이에요(플러그인은 모두 멈췄어요). 앞서 멈춘 플러그인의 되돌림이 기체의 큐에 남았으면 곧바로 보내요(5.4-16).
    // 이벤트 고리가 멈춰 아직 넘겨받지 못한 기체의 큐의 끝(문맥이 이 객체)을 먼저 받아, 답이 이미 온 되돌림은 다시 보내지 않아요.
    QCoreApplication::sendPostedEvents(this, QEvent::MetaCall);
    for (Private::Craft& craft : d_->crafts) d_->restoreNow(craft);
    for (const Private::Craft& craft : std::as_const(d_->crafts)) {
        for (const QMetaObject::Connection& connection : craft.connections) disconnect(connection);
    }
}

void PluginCommands::send(const QString& plugin, Vehicle& vehicle, const QVariantMap& command, QObject* context, Done done)
{
    // 흐름(5.4-6): 1. parseCommand 2. sendRefusal(판정·컴포넌트·시동·움직임·기다림·스트림) 3. 바이트 몫 4. 큐에 넣기.
    const auto refuse = [this, &plugin, context, &done](const QString& number, const QString& reason) {
        const QVariantMap status{{QStringLiteral("status"), QStringLiteral("refused")}, {QStringLiteral("result"), -1},
                                 {QStringLiteral("reason"), reason}};
        QMetaObject::invokeMethod(context, [done, status] { done(status); }, Qt::QueuedConnection);
        d_->problem(plugin, QStringLiteral("Command refused: %1 (%2)").arg(number, reason));
        KGC_LOG_WARN(kCategory, AddonEvent::PluginCommandRefused, "Plugin command refused: %1, command %2, %3", plugin, number, reason);
    };
    const auto request = parseCommand(command);
    if (!request) {
        refuse(QStringLiteral("?"), request.error());
        return;
    }
    const QString number = QString::number(request->command);
    Private::Craft& craft = d_->craftOf(vehicle);
    const QList<std::uint32_t>& appIds = kgc::vehicle::states::appReadMessageIds();
    SendCheck check;
    check.request = *request;
    check.components = vehicle.states()->components().compids;
    check.decision = d_->policy.check(kgc::app::job::OperationKind::AddonCommand, kgc::vehicle::safety::VehicleScope::One(&vehicle));
    check.runnerBusy = vehicle.steps()->busy();
    check.waitingOwn = craft.queues.value(plugin).waiting.size();
    check.waitingApp = craft.waitingApp;
    const QList<Private::Stream> streams = craft.streams.value(plugin);
    check.streams = int(streams.size());
    const bool interval = request->command == MAV_CMD_SET_MESSAGE_INTERVAL && commandVerdict(*request, appIds) == CommandVerdict::Allow;
    if (interval) check.streamKnown = streams.contains(Private::Stream{request->targetCompid, std::uint32_t(request->params[0])});
    check.appModeHeld = d_->modes.appModeHeld(vehicle);
    if (const QString reason = sendRefusal(check, appIds); !reason.isEmpty()) {
        refuse(number, reason);
        return;
    }
    // 재전송은 세지 않아요(한 명령은 많아야 두 번 나가요).
    if (!d_->admitBytes(plugin, commandFrameBytes(*request))) {
        refuse(number, QStringLiteral("rate limit"));
        return;
    }
    KGC_LOG_INFO(kCategory, AddonEvent::PluginCommand, "Plugin command: %1, sysid %2, command %3, compid %4", plugin, vehicle.sysid(),
                 request->command, request->targetCompid);
    if (commandRoute(request->command, request->targetCompid) == CommandRoute::AppQueue) d_->sendApp(plugin, vehicle, *request, context, done);
    else d_->sendOwn(plugin, vehicle, *request, context, done);
}

void PluginCommands::stop(const QString& plugin, bool exiting)
{
    // 멈춤 표시를 먼저 켜요: 붙잡은 엔진에서 늦게 오는 결과도 감싸개가 버려요(5.4-13).
    if (const std::shared_ptr<bool> flag = d_->stopFlags.take(plugin)) *flag = true;
    for (Private::Craft& craft : d_->crafts) {
        const Private::PluginQueue queue = craft.queues.take(plugin);
        if (queue.queue) {
            queue.queue->stop();
            queue.queue->deleteLater();
        }
        craft.rtcm.remove(plugin);
    }
    d_->budgets.erase(plugin);
    d_->restore(plugin, exiting);
}

void PluginCommands::forget(Vehicle& vehicle)
{
    // 남은 명령은 Gone(failed, vehicle gone)으로 이벤트 고리에서 끝나요. 기체의 큐에 넣은 511·512는 Vehicle::stop이 끝내요.
    const Private::Craft craft = d_->crafts.take(&vehicle);
    for (const QMetaObject::Connection& connection : craft.connections) disconnect(connection);
    for (const Private::PluginQueue& queue : craft.queues) {
        queue.queue->stop();
        queue.queue->deleteLater();
    }
}

PluginCommands::Private::Craft& PluginCommands::Private::craftOf(Vehicle& vehicle)
{
    Craft& craft = crafts[&vehicle];
    craft.vehicle = &vehicle;
    return craft;
}

std::shared_ptr<bool> PluginCommands::Private::stopFlag(const QString& plugin)
{
    std::shared_ptr<bool>& flag = stopFlags[plugin];
    if (!flag) flag = std::make_shared<bool>(false);
    return flag;
}

bool PluginCommands::Private::admitBytes(const QString& plugin, int bytes)
{
    const qint64 now = clock.elapsed();
    ByteBudget& own = budgets.try_emplace(plugin, kRawBytesPerSecond).first->second;
    if (!own.fits(bytes, now) || !shared.fits(bytes, now)) return false;
    own.admit(bytes, now);
    shared.admit(bytes, now);
    return true;
}

void PluginCommands::Private::listen(Craft& craft, Vehicle& vehicle)
{
    if (!craft.connections.isEmpty()) return;
    // ACK는 자동조종기(messageReceived)와 다른 컴포넌트(componentMessageReceived) 모두에서 와요. 앱의 실행이 시작되면 큐를 멈춰요.
    Vehicle* key = &vehicle;
    craft.connections << QObject::connect(&vehicle, &Vehicle::messageReceived, &owner,
                                          [this, key](const __mavlink_message& message) { takeAck(key, message); })
                      << QObject::connect(&vehicle, &Vehicle::componentMessageReceived, &owner,
                                          [this, key](const __mavlink_message& message) { takeAck(key, message); })
                      << QObject::connect(vehicle.steps(), &kgc::vehicle::command::StepRunner::busyChanged, &owner,
                                          [this, key] { stopForApp(key); });
}

void PluginCommands::Private::takeAck(Vehicle* vehicle, const __mavlink_message& message)
{
    if (message.msgid != MAVLINK_MSG_ID_COMMAND_ACK) return;
    const auto craft = crafts.find(vehicle);
    if (craft == crafts.end()) return;
    mavlink_command_ack_t ack{};
    mavlink_msg_command_ack_decode(&message, &ack);
    // 큐는 끼어들기를 쓰지 않아 넣은 차례로 끝나므로 머리가 지금 기다리는 명령이에요(5.4-10).
    for (PluginQueue& queue : craft->queues) {
        if (queue.waiting.isEmpty() || !ackMatches(queue.waiting.first().head, ack.command, message.compid)) continue;
        queue.queue->receiveAck(ack.command, static_cast<MAV_RESULT>(ack.result));
    }
}

void PluginCommands::Private::stopForApp(Vehicle* vehicle)
{
    // 앱의 비행·미션 실행이 시작됐어요(양보 실행은 알리지 않아요). 줄 선 플러그인 명령은 나가지 않고 cancelled/app action이에요.
    const auto craft = crafts.find(vehicle);
    if (craft == crafts.end() || !vehicle->steps()->busy()) return;
    for (PluginQueue& queue : craft->queues) {
        *queue.appAction = true;
        queue.queue->stop();
        queue.queue->deleteLater();
    }
    craft->queues.clear();
}

void PluginCommands::Private::sendOwn(const QString& plugin, Vehicle& vehicle, const CommandRequest& request, QObject* context, Done done)
{
    Craft& craft = craftOf(vehicle);
    PluginQueue& queue = craft.queues[plugin];
    if (!queue.queue) {
        // 답 없는 컴포넌트로 보낸 명령이 앱의 비행 명령을 붙잡지 않게 플러그인·기체마다 큐를 따로 둬요.
        const auto sendFn = [v = QPointer<Vehicle>(&vehicle)](kgc::vehicle::outbound::OutboundKind kind,
                                                              kgc::vehicle::outbound::VehicleSender::PackFn pack)
            -> kgc::app::errors::Result<void> {
            if (v && v->sender()) return v->sender()->send(kind, std::move(pack));
            return std::unexpected(kgc::vehicle::outbound::make(kgc::vehicle::outbound::OutboundError::NoLink));
        };
        queue.queue = new CommandQueue(sendFn, vehicle.sysid(), &owner);
        listen(craft, vehicle);
    }
    const quint64 id = ++nextId;
    queue.waiting.append(Waiting{id, {request.command, request.targetCompid}});
    const auto settled = [this, guard = QPointer<PluginCommands>(&owner), key = &vehicle, plugin, id] {
        if (!guard) return;
        const auto found = crafts.find(key);
        if (found == crafts.end()) return;
        auto queue = found->queues.find(plugin);
        if (queue != found->queues.end()) queue->waiting.removeIf([id](const Waiting& waiting) { return waiting.id == id; });
    };
    const QString number = QString::number(request.command);
    auto finished = [settled, plugin, number, flag = stopFlag(plugin), appAction = queue.appAction, done](CommandResult result) {
        settled();
        if (*flag) return;
        if (result.failure == CommandFailure::Gone && *appAction) result.failure = CommandFailure::Preempted;
        const QVariantMap status = commandStatus(result);
        KGC_LOG_DEBUG(kCategory, AddonEvent::PluginCommandFinished, "Plugin command finished: %1, command %2, %3", plugin, number,
                      status.value(QStringLiteral("status")).toString());
        done(status);
    };
    const CommandOptions options{kPluginCommandTimeout, kPluginCommandRetries, commandKind(request.command), false};
    sendRequest(*queue.queue, request, options, std::move(finished), context);
}

void PluginCommands::Private::sendApp(const QString& plugin, Vehicle& vehicle, const CommandRequest& request, QObject* context, Done done)
{
    // 앱의 큐는 ACK를 번호로만 맞추므로 플러그인 쪽 511·512는 기체마다 하나만 넣어요. 문맥은 PluginCommands라 플러그인이 멈춰도 자리가 풀려요.
    Craft& craft = craftOf(vehicle);
    ++craft.waitingApp;
    if (request.command == MAV_CMD_SET_MESSAGE_INTERVAL) {
        QList<Stream>& streams = craft.streams[plugin];
        const Stream stream{request.targetCompid, std::uint32_t(request.params[0])};
        if (!streams.contains(stream)) streams.append(stream);
    }
    const QString number = QString::number(request.command);
    auto finished = [this, guard = QPointer<PluginCommands>(&owner), key = &vehicle, plugin, number, flag = stopFlag(plugin),
                     answer = QPointer<QObject>(context), done](CommandResult result) {
        if (!guard) return;
        appSlotFreed(key);
        const bool delivered = answer && !*flag;
        const QString word = delivered ? commandStatus(result).value(QStringLiteral("status")).toString() : QStringLiteral("discarded");
        KGC_LOG_DEBUG(kCategory, AddonEvent::PluginCommandFinished, "Plugin command finished: %1, command %2, %3", plugin, number, word);
        if (delivered) done(commandStatus(result));
    };
    const CommandOptions options{kPluginCommandTimeout, kPluginCommandRetries, kgc::vehicle::outbound::OutboundKind::Command, false};
    sendRequest(*vehicle.commands(), request, options, std::move(finished), &owner);
}

void PluginCommands::Private::appSlotFreed(Vehicle* vehicle)
{
    const auto craft = crafts.find(vehicle);
    if (craft == crafts.end()) return;
    craft->waitingApp = std::max(0, craft->waitingApp - 1);
    pumpRestores(vehicle);
}
}
