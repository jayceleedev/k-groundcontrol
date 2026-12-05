// [0.8.0 5.6] specs/features/0.8.0-addon-code.md
#include "PluginCommandsPrivate.h"
#include "Events.h"
#include <kgc/addon/ModuleId.h>
#include <kgc/app/log/Log.h>
#include <kgc/vehicle/outbound/VehicleSender.h>
#include <kgc/vehicle/safety/VehicleScope.h>
namespace kgc::addon {
namespace {
using kgc::comm::mavlink::MessageInfo;
using kgc::comm::mavlink::Payload;

QVariantMap rawAnswer(bool ok, const QString& reason)
{
    return {{QStringLiteral("ok"), ok}, {QStringLiteral("reason"), reason}};
}
}

QVariantMap PluginCommands::sendRaw(const QString& plugin, kgc::vehicle::registry::Vehicle& vehicle, const QString& name,
                                    const QVariantMap& fields, const QVariant& targetCompid)
{
    // 흐름(5.6-2): 1. 허용 목록 2. targetCompid 3. 싸기 4. 대상 칸 채우기 5. 시동 정책 6. 내용(TUNNEL·RTCM3) 7·8. 바이트 몫 9. 보내기.
    const QByteArray key = name.toUtf8();
    const RawRule* rule = rawRule(key);
    if (!rule) return d_->refuseRaw(plugin, name, QStringLiteral("not allowed"));
    const auto target = rawTarget(targetCompid);
    if (!target) return d_->refuseRaw(plugin, name, target.error());
    const MessageInfo* info = kgc::comm::mavlink::messageInfo(QByteArrayView(key));
    if (!info) return d_->refuseRaw(plugin, name, QStringLiteral("not allowed"));
    auto payload = kgc::comm::mavlink::encodePayload(*info, fields);
    if (!payload) return d_->refuseRaw(plugin, name, encodeReason(payload.error()));
    // 플러그인이 준 대상 칸은 덮어써요: 다른 기체로는 보내지 못해요.
    kgc::comm::mavlink::setTargets(*info, *payload, std::uint8_t(vehicle.sysid()), std::uint8_t(*target));
    using kgc::vehicle::safety::Decision;
    if (d_->policy.check(kgc::app::job::OperationKind::AddonCommand, kgc::vehicle::safety::VehicleScope::One(&vehicle)) != Decision::Allow)
        return d_->refuseRaw(plugin, name, QStringLiteral("armed"));
    QList<Payload> sends{*payload};
    if (info->id == MAVLINK_MSG_ID_TUNNEL) {
        if (const QString reason = tunnelRefusal(*payload); !reason.isEmpty()) return d_->refuseRaw(plugin, name, reason);
    } else if (info->id == MAVLINK_MSG_ID_GPS_RTCM_DATA) {
        RtcmAssembler& assembler = d_->craftOf(vehicle).rtcm[plugin];
        const auto offered = assembler.offer(*payload);
        // 버려진 조각의 부름은 이미 {ok: true}를 받았으므로 그 결과를 다루기 전에 버림을 남겨요.
        if (assembler.lastDropped()) d_->refuseRaw(plugin, name, QStringLiteral("field flags: out of range"));
        if (!offered) return d_->refuseRaw(plugin, name, offered.error());
        if (offered->isEmpty()) return rawAnswer(true, {});
        sends = *offered;
    }
    int bytes = 0;
    for (const Payload& one : std::as_const(sends)) bytes += rawFrameBytes(*info, one);
    if (!d_->admitBytes(plugin, bytes)) return d_->refuseRaw(plugin, name, QStringLiteral("rate limit"));
    kgc::vehicle::outbound::VehicleSender* sender = vehicle.sender();
    if (!sender) return d_->refuseRaw(plugin, name, QStringLiteral("no link"));
    for (const Payload& one : std::as_const(sends)) {
        // 보내는 id는 Sender가 넣는 255/190이고 채널의 순번을 앱과 같이 써요.
        const auto sent = sender->send(rule->kind, [info, one](std::uint8_t system, std::uint8_t component, std::uint8_t channel,
                                                               mavlink_message_t& out) {
            kgc::comm::mavlink::finalizeMessage(*info, one, system, component, channel, out);
        });
        if (!sent) return d_->refuseRaw(plugin, name, QStringLiteral("no link"));
    }
    KGC_LOG_DEBUG(kCategory, AddonEvent::PluginSend, "Plugin message: %1, %2", plugin, name);
    return rawAnswer(true, {});
}

QVariantMap PluginCommands::Private::refuseRaw(const QString& plugin, const QString& name, const QString& reason)
{
    // 함수 값으로 곧바로 돌려줘요. 같은 문제는 ProblemLimiter가 ×n로 합쳐요.
    problem(plugin, QStringLiteral("Message refused: %1 (%2)").arg(name, reason));
    KGC_LOG_WARN(kCategory, AddonEvent::PluginSendRefused, "Plugin message refused: %1, %2, %3", plugin, name, reason);
    return rawAnswer(false, reason);
}
}
