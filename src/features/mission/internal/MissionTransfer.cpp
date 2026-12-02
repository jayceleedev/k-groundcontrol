// [0.7.0 5.6] specs/features/0.7.0-mission-code.md
#include "MissionTransfer.h"
#include "Events.h"
#include <kgc/app/constants/mavlink.h>
#include <kgc/app/log/Log.h>
#include <kgc/app/scheduler/Timeout.h>
#include <kgc/comm/mavlink/Mavlink.h>
#include <kgc/mission/Errors.h>
#include <kgc/vehicle/outbound/VehicleSender.h>
namespace kgc::mission {
namespace {
using kgc::app::job::Job;
using kgc::vehicle::outbound::OutboundKind;
using PackFn = kgc::vehicle::outbound::VehicleSender::PackFn;
// 우리(255, 190)나 모두(0, 0)에게 온 미션 목록의 메시지만 받아요. 펜스·랠리는 다루지 않아요.
bool forUs(std::uint8_t targetSystem, std::uint8_t targetComponent, std::uint8_t missionType)
{
    const bool us = targetSystem == kgc::app::constants::kGcsSysid && targetComponent == kgc::app::constants::kGcsCompid;
    const bool everyone = targetSystem == 0 && targetComponent == 0;
    return missionType == MAV_MISSION_TYPE_MISSION && (us || everyone);
}
MissionWire wireOfMessage(const mavlink_mission_item_int_t& message)
{
    MissionWire wire;
    wire.seq = message.seq;
    wire.command = message.command;
    wire.frame = message.frame;
    wire.current = message.current;
    wire.autocontinue = message.autocontinue;
    wire.param1 = message.param1;
    wire.param2 = message.param2;
    wire.param3 = message.param3;
    wire.param4 = message.param4;
    wire.x = message.x;
    wire.y = message.y;
    wire.z = message.z;
    return wire;
}
// 걸음 하나를 MAVLink 메시지로 싸는 함수를 만들어요. 목표는 기체의 자동조종기(compid 1)이고 opaque_id는 0이에요.
PackFn packOf(const ProtocolStep& step, const QList<MissionWire>& items, std::uint8_t target)
{
    constexpr auto autopilot = MAV_COMP_ID_AUTOPILOT1;
    constexpr auto mission = MAV_MISSION_TYPE_MISSION;
    switch (step.action) {
    case ProtocolAction::SendCount:
        return [count = std::uint16_t(step.seq), target](std::uint8_t sysid, std::uint8_t compid, std::uint8_t channel, mavlink_message_t& message) {
            mavlink_msg_mission_count_pack_chan(sysid, compid, channel, &message, target, autopilot, count, mission, 0);
        };
    case ProtocolAction::SendItem:
        return [wire = items.at(step.seq), target](std::uint8_t sysid, std::uint8_t compid, std::uint8_t channel, mavlink_message_t& message) {
            mavlink_msg_mission_item_int_pack_chan(sysid, compid, channel, &message, target, autopilot, wire.seq, wire.frame, wire.command,
                wire.current, wire.autocontinue, wire.param1, wire.param2, wire.param3, wire.param4, wire.x, wire.y, wire.z, mission);
        };
    case ProtocolAction::SendRequestList:
        return [target](std::uint8_t sysid, std::uint8_t compid, std::uint8_t channel, mavlink_message_t& message) {
            mavlink_msg_mission_request_list_pack_chan(sysid, compid, channel, &message, target, autopilot, mission);
        };
    case ProtocolAction::SendRequestItem:
        return [seq = std::uint16_t(step.seq), target](std::uint8_t sysid, std::uint8_t compid, std::uint8_t channel, mavlink_message_t& message) {
            mavlink_msg_mission_request_int_pack_chan(sysid, compid, channel, &message, target, autopilot, seq, mission);
        };
    case ProtocolAction::SendClearAll:
        return [target](std::uint8_t sysid, std::uint8_t compid, std::uint8_t channel, mavlink_message_t& message) {
            mavlink_msg_mission_clear_all_pack_chan(sysid, compid, channel, &message, target, autopilot, mission);
        };
    case ProtocolAction::SendAck:
        return [result = std::uint8_t(step.ack), target](std::uint8_t sysid, std::uint8_t compid, std::uint8_t channel, mavlink_message_t& message) {
            mavlink_msg_mission_ack_pack_chan(sysid, compid, channel, &message, target, autopilot, result, mission, 0);
        };
    default:
        return {};
    }
}
}
MissionTransfer::MissionTransfer(kgc::vehicle::registry::Vehicle& vehicle, QObject* parent)
    : QObject(parent), vehicle_(vehicle), timeout_(new kgc::app::scheduler::Timeout(QStringLiteral("missionTransfer"), this))
{
    connect(timeout_, &kgc::app::scheduler::Timeout::expired, this, [this] {
        if (protocol_) run(protocol_->expired());
    });
}
bool MissionTransfer::busy() const { return protocol_.has_value(); }
void MissionTransfer::start(MissionProtocol protocol, MissionTransferKind kind, Job* job)
{
    protocol_ = std::move(protocol);
    kind_ = kind;
    job_ = job;
    // 취소는 한 번만 기계에 넣어요. 부르는 쪽의 취소 슬롯이 먼저 이어져 있어 단계 글이 먼저 바뀌어요.
    if (job && job->cancellable()) {
        cancelled_ = connect(job, &Job::cancelRequested, this, [this] {
            disconnect(cancelled_);
            if (protocol_) run(protocol_->cancel());
        });
    }
    run(protocol_->begin());
}
void MissionTransfer::receive(const mavlink_message_t& message)
{
    if (!protocol_) return;
    switch (message.msgid) {
    case MAVLINK_MSG_ID_MISSION_REQUEST: {
        mavlink_mission_request_t request;
        mavlink_msg_mission_request_decode(&message, &request);
        if (forUs(request.target_system, request.target_component, request.mission_type)) run(protocol_->request(request.seq));
        break;
    }
    case MAVLINK_MSG_ID_MISSION_REQUEST_INT: {
        mavlink_mission_request_int_t request;
        mavlink_msg_mission_request_int_decode(&message, &request);
        if (forUs(request.target_system, request.target_component, request.mission_type)) run(protocol_->request(request.seq));
        break;
    }
    case MAVLINK_MSG_ID_MISSION_COUNT: {
        mavlink_mission_count_t count;
        mavlink_msg_mission_count_decode(&message, &count);
        if (forUs(count.target_system, count.target_component, count.mission_type)) run(protocol_->count(count.count, count.opaque_id));
        break;
    }
    case MAVLINK_MSG_ID_MISSION_ITEM_INT: {
        mavlink_mission_item_int_t item;
        mavlink_msg_mission_item_int_decode(&message, &item);
        if (forUs(item.target_system, item.target_component, item.mission_type)) run(protocol_->item(wireOfMessage(item)));
        break;
    }
    case MAVLINK_MSG_ID_MISSION_ACK: {
        mavlink_mission_ack_t ack;
        mavlink_msg_mission_ack_decode(&message, &ack);
        if (forUs(ack.target_system, ack.target_component, ack.mission_type)) run(protocol_->ack(ack.type, ack.opaque_id));
        break;
    }
    default:
        break;
    }
}
void MissionTransfer::run(const QList<ProtocolStep>& steps)
{
    for (const ProtocolStep& step : steps) {
        switch (step.action) {
        case ProtocolAction::Wait:
            timeout_->start(step.wait);
            break;
        case ProtocolAction::Progress:
            if (job_ && step.total > 0) job_->setProgress(double(step.seq) / step.total);
            emit progressed(step.seq, step.total);
            break;
        case ProtocolAction::Ignored:
            KGC_LOG_DEBUG(kCategory, MissionEvent::AckIgnored, "Mission ack ignored: %1", step.seq);
            break;
        case ProtocolAction::Finish:
            end(step);
            return;
        default:
            if (!send(step)) {
                ProtocolStep gone;
                gone.action = ProtocolAction::Finish;
                gone.end = ProtocolEnd::Failed;
                gone.error = make(MissionError::Gone);
                end(gone);
                return;
            }
            break;
        }
    }
}
bool MissionTransfer::send(const ProtocolStep& step)
{
    auto* sender = vehicle_.sender();
    if (!sender) return false;
    // 송신 실패는 답 없음과 같아서, 시간이 다 되면 기계가 다시 보내요.
    sender->send(OutboundKind::Mission, packOf(step, protocol_->items(), std::uint8_t(vehicle_.sysid())));
    return true;
}
void MissionTransfer::end(const ProtocolStep& step)
{
    timeout_->stop();
    disconnect(cancelled_);
    TransferResult result{kind_, step.end, step.error, protocol_->items(), step.missionId, protocol_->lastSeq()};
    protocol_.reset();
    job_.clear();
    // 받는 쪽이 이 안에서 새 전송을 시작해도 되도록 기계를 비운 뒤에 알려요.
    emit finished(result);
}
}
