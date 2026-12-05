// [0.8.0 5.4.6] specs/features/0.8.0-addon-code.md
#include "PluginCommandsPrivate.h"
#include "Constants.h"
#include "Events.h"
#include <kgc/addon/ModuleId.h>
#include <kgc/app/log/Log.h>
#include <algorithm>
#include <utility>
namespace kgc::addon {
namespace {
using kgc::vehicle::command::CommandLong;
using kgc::vehicle::command::CommandResult;

// 간격 0은 그 기체의 기본 간격이에요.
CommandLong streamDefault(int target, std::uint32_t id)
{
    CommandLong command;
    command.command = MAV_CMD_SET_MESSAGE_INTERVAL;
    command.param1 = static_cast<float>(id);
    command.targetCompid = std::uint8_t(target);
    return command;
}
}

void PluginCommands::Private::restore(const QString& plugin, bool exiting)
{
    // 멈춘 플러그인이 자동조종기에 바꾼 스트림을 기본 간격으로 되돌려요(5.4-15). 아직 도는 다른 플러그인도 같은 id를 바꿔 두었으면
    // 그 플러그인 가운데 마지막으로 멈추는 것이 되돌려요(대상 0·1은 같은 자동조종기예요).
    for (auto it = crafts.begin(); it != crafts.end(); ++it) {
        const QList<Stream> mine = it->streams.take(plugin);
        for (const Stream& stream : mine) {
            const bool shared = std::ranges::any_of(it->streams, [&stream](const QList<Stream>& other) {
                return std::ranges::any_of(other, [&stream](const Stream& one) { return one.id == stream.id; });
            });
            if (!shared) it->restores.append({plugin, stream});
        }
        if (exiting) restoreNow(*it);
        else pumpRestores(it.key());
    }
}

void PluginCommands::Private::pumpRestores(kgc::vehicle::registry::Vehicle* vehicle)
{
    // 되돌림도 기체의 큐의 플러그인 쪽 511·512 자리를 차지하므로 그 자리가 빌 때마다 하나씩 넣어요.
    const auto craft = crafts.find(vehicle);
    if (craft == crafts.end() || !craft->vehicle || !craft->vehicle->commands()) return;
    while (craft->waitingApp < kAppQueueWaiting && !craft->restores.isEmpty()) {
        const Restore next = craft->restores.takeFirst();
        craft->restoring.append(next);
        ++craft->waitingApp;
        const int sysid = craft->vehicle->sysid();
        auto finished = [this, guard = QPointer<PluginCommands>(&owner), vehicle, sysid, next](CommandResult result) {
            if (!guard) return;
            const bool sentAtExit = std::exchange(*next.settled, true);
            if (const auto found = crafts.find(vehicle); found != crafts.end())
                found->restoring.removeIf([&next](const Restore& one) { return one.settled == next.settled; });
            appSlotFreed(vehicle);
            // 앱 끝에 곧바로 다시 보낸 되돌림은 그때 적은 줄로 끝났어요(5.4-16).
            if (sentAtExit) return;
            KGC_LOG_INFO(kCategory, AddonEvent::PluginStreamRestored, "Plugin stream restored: %1, sysid %2, message %3, %4", next.plugin,
                         sysid, next.stream.id, commandStatus(result).value(QStringLiteral("status")).toString());
        };
        const kgc::vehicle::command::CommandOptions options{kPluginCommandTimeout, kPluginCommandRetries,
                                                            kgc::vehicle::outbound::OutboundKind::Command, false};
        craft->vehicle->commands()->send(streamDefault(next.stream.target, next.stream.id), options, std::move(finished), &owner);
    }
}

void PluginCommands::Private::restoreNow(Craft& craft)
{
    // 앱이 끝날 때는 이벤트 고리가 멈춰 기체의 큐가 보내지도 답을 받지도 못해요. 그래서 큐에서 답을 기다리던 되돌림(앞서 멈춘 플러그인의 것
    // 포함)과 자리를 기다리던 되돌림을 곧바로 한 번씩 보내고 답을 기다리지 않아요(5.4-16). 답을 받은 되돌림은 restoring에서 빠져 다시 보내지 않아요.
    QList<Restore> waiting = std::exchange(craft.restoring, {});
    waiting += std::exchange(craft.restores, {});
    kgc::vehicle::command::CommandQueue* queue = craft.vehicle ? craft.vehicle->commands() : nullptr;
    const int sysid = craft.vehicle ? craft.vehicle->sysid() : 0;
    for (const Restore& next : std::as_const(waiting)) {
        *next.settled = true;
        const bool sent = queue && queue->sendNow(streamDefault(next.stream.target, next.stream.id),
                                                  kgc::vehicle::outbound::OutboundKind::Command).has_value();
        KGC_LOG_INFO(kCategory, AddonEvent::PluginStreamRestored, "Plugin stream restored: %1, sysid %2, message %3, %4", next.plugin, sysid,
                     next.stream.id, sent ? QStringLiteral("sent") : QStringLiteral("no link"));
    }
}
}
