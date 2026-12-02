// [0.7.0 5.5 T9] specs/features/0.7.0-mission-code.md
#include "MissionProtocol.h"
#include <kgc/app/constants/mission.h>
#include <kgc/comm/mavlink/Mavlink.h>
#include <kgc/mission/Errors.h>
namespace kgc::mission {
namespace {
using kgc::app::constants::kMissionAnswerTimeout;
using kgc::app::constants::kMissionFinalTimeout;
using kgc::app::constants::kMissionIdleTimeout;
using kgc::app::constants::kMissionRetries;
using kgc::vehicle::firmware::UploadCancel;
ProtocolStep stepOf(ProtocolAction action, int seq = 0)
{
    ProtocolStep step;
    step.action = action;
    step.seq = seq;
    return step;
}
ProtocolStep waitFor(std::chrono::milliseconds duration)
{
    ProtocolStep step = stepOf(ProtocolAction::Wait);
    step.wait = duration;
    return step;
}
ProtocolStep progressOf(int done, int total)
{
    ProtocolStep step = stepOf(ProtocolAction::Progress, done);
    step.total = total;
    return step;
}
ProtocolStep ackOf(int result)
{
    ProtocolStep step = stepOf(ProtocolAction::SendAck);
    step.ack = result;
    return step;
}
// ACK 값의 오류(§5.5 아래 표)예요. 0과 13은 오류로 쓰이지 않아요.
MissionError ackError(int result)
{
    switch (result) {
    case MAV_MISSION_UNSUPPORTED_FRAME: case MAV_MISSION_UNSUPPORTED: return MissionError::Unsupported;
    case MAV_MISSION_NO_SPACE: return MissionError::NoSpace;
    case MAV_MISSION_DENIED: return MissionError::VehicleDenied;
    case MAV_MISSION_OPERATION_CANCELLED: return MissionError::VehicleCancelled;
    default: break;
    }
    if (result >= MAV_MISSION_INVALID && result <= MAV_MISSION_INVALID_PARAM7) return MissionError::BadItem;
    return MissionError::VehicleError;
}
}
MissionProtocol MissionProtocol::upload(QList<MissionWire> items, UploadCancel cancel)
{
    MissionProtocol protocol(Kind::Upload);
    protocol.total_ = int(items.size());
    protocol.items_ = std::move(items);
    protocol.cancel_ = cancel;
    return protocol;
}
MissionProtocol MissionProtocol::download() { return MissionProtocol(Kind::Download); }
MissionProtocol MissionProtocol::clearing() { return MissionProtocol(Kind::Clear); }
const QList<MissionWire>& MissionProtocol::items() const { return items_; }
int MissionProtocol::lastSeq() const { return lastSeq_; }
QList<ProtocolStep> MissionProtocol::begin()
{
    if (stage_ != Stage::Idle) return {};
    switch (kind_) {
    case Kind::Upload:
        stage_ = Stage::WaitFirst;
        return {stepOf(ProtocolAction::SendCount, total_), waitFor(kMissionAnswerTimeout)};
    case Kind::Download:
        stage_ = Stage::WaitCount;
        return {stepOf(ProtocolAction::SendRequestList), waitFor(kMissionAnswerTimeout)};
    case Kind::Clear:
        stage_ = Stage::WaitClear;
        return {stepOf(ProtocolAction::SendClearAll), waitFor(kMissionAnswerTimeout)};
    }
    return {};
}
QList<ProtocolStep> MissionProtocol::request(int seq)
{
    if (kind_ != Kind::Upload || seq < 0 || seq >= total_) return {};
    switch (stage_) {
    case Stage::WaitFirst:
        // 0이 아닌 번호는 앞 보내기의 요청이에요. 답하면 그쪽을 먹이고 COUNT 되풀이가 멈춰요.
        if (seq != 0) return {};
        stage_ = Stage::Items;
        return sendItem(seq);
    case Stage::Items: case Stage::LastSent:
        return sendItem(seq);
    default:
        return {};
    }
}
QList<ProtocolStep> MissionProtocol::sendItem(int seq)
{
    QList<ProtocolStep> steps{stepOf(ProtocolAction::SendItem, seq)};
    lastSeq_ = seq;
    if (seq > highest_) {
        highest_ = seq;
        steps << progressOf(seq + 1, total_);
    }
    const bool last = seq == total_ - 1;
    steps << waitFor(last ? kMissionFinalTimeout : kMissionIdleTimeout);
    // 모든 항목이 한 번은 나간 뒤에는 다시 온 요청에도 단계가 그대로예요.
    if (last) stage_ = Stage::LastSent;
    return steps;
}
QList<ProtocolStep> MissionProtocol::count(int count, quint32 missionId)
{
    if (kind_ != Kind::Download || stage_ != Stage::WaitCount) return {};
    if (count <= 0) return QList<ProtocolStep>{ackOf(MAV_MISSION_ACCEPTED)} + finish(ProtocolEnd::Done, std::nullopt, missionId);
    total_ = count;
    countId_ = missionId;
    stage_ = Stage::WaitItem;
    retries_ = 0;
    lastSeq_ = 0;
    return {stepOf(ProtocolAction::SendRequestItem, 0), waitFor(kMissionAnswerTimeout)};
}
QList<ProtocolStep> MissionProtocol::item(const MissionWire& item)
{
    if (kind_ != Kind::Download || stage_ != Stage::WaitItem || item.seq != items_.size()) return {};
    items_ << item;
    const int done = int(items_.size());
    QList<ProtocolStep> steps{progressOf(done, total_)};
    if (done < total_) {
        retries_ = 0;
        lastSeq_ = done;
        return steps << stepOf(ProtocolAction::SendRequestItem, done) << waitFor(kMissionAnswerTimeout);
    }
    return steps << ackOf(MAV_MISSION_ACCEPTED) << finish(ProtocolEnd::Done, std::nullopt, countId_);
}
QList<ProtocolStep> MissionProtocol::ack(int result, quint32 missionId)
{
    switch (kind_) {
    case Kind::Upload: return uploadAck(result, missionId);
    case Kind::Download: return downloadAck(result);
    case Kind::Clear: return clearAck(result, missionId);
    }
    return {};
}
QList<ProtocolStep> MissionProtocol::uploadAck(int result, quint32 missionId)
{
    switch (stage_) {
    case Stage::WaitFirst:
        // 그 밖의 ACK는 앞 보내기의 늦은 답이에요.
        if (result == MAV_MISSION_UNSUPPORTED || result == MAV_MISSION_NO_SPACE || result == MAV_MISSION_INVALID
            || result == MAV_MISSION_DENIED)
            return fail(result);
        return ignore(result);
    case Stage::Items:
        if (result == MAV_MISSION_ACCEPTED || result == MAV_MISSION_INVALID_SEQUENCE) return ignore(result);
        return fail(result);
    case Stage::LastSent:
        if (result == MAV_MISSION_ACCEPTED) return finish(ProtocolEnd::Done, std::nullopt, missionId);
        if (result == MAV_MISSION_INVALID_SEQUENCE) return ignore(result);
        if (result == MAV_MISSION_ERROR || result == MAV_MISSION_OPERATION_CANCELLED) return finish(ProtocolEnd::Unknown);
        return fail(result);
    case Stage::Cancelling:
        if (result == MAV_MISSION_ACCEPTED || result == MAV_MISSION_ERROR) return finish(ProtocolEnd::Cancelled);
        return ignore(result);
    default:
        return {};
    }
}
QList<ProtocolStep> MissionProtocol::downloadAck(int result)
{
    switch (stage_) {
    case Stage::WaitCount:
        // ArduPilot은 다른 보내기가 열려 있는 동안 14로 답해요. 시간이 다 될 때까지 기다려 봐요.
        if (result == MAV_MISSION_DENIED) {
            sawDenied_ = true;
            return ignore(result);
        }
        if (result == MAV_MISSION_UNSUPPORTED || result == MAV_MISSION_NO_SPACE || result == MAV_MISSION_INVALID) return fail(result);
        return ignore(result);
    case Stage::WaitItem:
        if (result == MAV_MISSION_ACCEPTED || result == MAV_MISSION_INVALID_SEQUENCE || result == MAV_MISSION_OPERATION_CANCELLED)
            return ignore(result);
        return fail(result);
    default:
        return {};
    }
}
QList<ProtocolStep> MissionProtocol::clearAck(int result, quint32 missionId)
{
    if (stage_ != Stage::WaitClear) return {};
    if (result == MAV_MISSION_ACCEPTED) return finish(ProtocolEnd::Done, std::nullopt, missionId);
    if (result == MAV_MISSION_INVALID_SEQUENCE || result == MAV_MISSION_OPERATION_CANCELLED) return ignore(result);
    return fail(result);
}
QList<ProtocolStep> MissionProtocol::expired()
{
    const bool again = retries_ < kMissionRetries;
    switch (stage_) {
    case Stage::WaitFirst:
        if (again) return resend(stepOf(ProtocolAction::SendCount, total_));
        return finish(ProtocolEnd::Failed, make(MissionError::NoAnswer));
    case Stage::Items:
        return finish(ProtocolEnd::Failed, make(MissionError::Stalled));
    case Stage::LastSent:
        return finish(ProtocolEnd::Unknown);
    case Stage::WaitCount:
        if (again) return resend(stepOf(ProtocolAction::SendRequestList));
        return finish(ProtocolEnd::Failed, make(sawDenied_ ? MissionError::VehicleDenied : MissionError::NoAnswer));
    case Stage::WaitItem:
        if (again) return resend(stepOf(ProtocolAction::SendRequestItem, lastSeq_));
        return finish(ProtocolEnd::Failed, make(MissionError::NoAnswer));
    case Stage::WaitClear:
        if (again) return resend(stepOf(ProtocolAction::SendClearAll));
        return finish(ProtocolEnd::Failed, make(MissionError::NoAnswer));
    case Stage::Cancelling:
        if (again) return resend(stepOf(ProtocolAction::SendClearAll));
        return finish(ProtocolEnd::Cancelled);
    default:
        return {};
    }
}
QList<ProtocolStep> MissionProtocol::cancel()
{
    switch (stage_) {
    case Stage::WaitFirst: case Stage::Items: case Stage::LastSent:
        if (cancel_ == UploadCancel::ClearAll) {
            stage_ = Stage::Cancelling;
            retries_ = 0;
            return {stepOf(ProtocolAction::SendClearAll), waitFor(kMissionAnswerTimeout)};
        }
        return QList<ProtocolStep>{ackOf(MAV_MISSION_OPERATION_CANCELLED)} + finish(ProtocolEnd::Cancelled);
    case Stage::WaitCount: case Stage::WaitItem:
        return QList<ProtocolStep>{ackOf(MAV_MISSION_OPERATION_CANCELLED)} + finish(ProtocolEnd::Cancelled);
    default:
        return {};
    }
}
QList<ProtocolStep> MissionProtocol::resend(ProtocolStep step)
{
    ++retries_;
    return {step, waitFor(kMissionAnswerTimeout)};
}
QList<ProtocolStep> MissionProtocol::finish(ProtocolEnd end, std::optional<kgc::app::errors::ErrorCode> error, quint32 missionId)
{
    stage_ = Stage::Ended;
    ProtocolStep step = stepOf(ProtocolAction::Finish);
    step.end = end;
    step.error = error;
    step.missionId = missionId;
    return {step};
}
QList<ProtocolStep> MissionProtocol::fail(int result)
{
    return finish(ProtocolEnd::Failed, make(ackError(result)));
}
QList<ProtocolStep> MissionProtocol::ignore(int result) const
{
    return {stepOf(ProtocolAction::Ignored, result)};
}
}
