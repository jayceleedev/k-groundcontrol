// [0.8.0 5.6] specs/features/0.8.0-addon-code.md
#include "RawGate.h"
#include "CommandGate.h"
#include "Constants.h"
#include <kgc/app/crc/Crc.h>
#include <algorithm>
#include <array>
#include <cstddef>
namespace kgc::addon {
namespace {
using kgc::comm::mavlink::Payload;
using kgc::vehicle::outbound::OutboundKind;
using Sends = QList<Payload>;
// 앱에 주인이 없고 기체를 직접 움직이지 않는 메시지예요(RTK 보정·짐벌·카메라·이름 값·디버그·터널·소리·불빛).
constexpr std::array<RawRule, 14> kRawRules{{
    {"GPS_RTCM_DATA", OutboundKind::Command}, {"GIMBAL_MANAGER_SET_ATTITUDE", OutboundKind::Command},
    {"GIMBAL_MANAGER_SET_PITCHYAW", OutboundKind::Command}, {"GIMBAL_MANAGER_SET_MANUAL_CONTROL", OutboundKind::Command},
    {"DIGICAM_CONTROL", OutboundKind::Command}, {"NAMED_VALUE_FLOAT", OutboundKind::Command}, {"NAMED_VALUE_INT", OutboundKind::Command},
    {"DEBUG", OutboundKind::Command}, {"DEBUG_VECT", OutboundKind::Command}, {"DEBUG_FLOAT_ARRAY", OutboundKind::Command},
    {"TUNNEL", OutboundKind::Command}, {"PLAY_TUNE", OutboundKind::Command}, {"PLAY_TUNE_V2", OutboundKind::Command},
    {"LED_CONTROL", OutboundKind::Command}}};
// GPS_RTCM_DATA 한 메시지가 나르는 바이트(180)와, 조각 넷이 나르는 가장 긴 메시지(720)예요.
constexpr int kRtcmChunk = MAVLINK_MSG_GPS_RTCM_DATA_FIELD_DATA_LEN;
constexpr int kRtcmFragments = 4;
// RTCM3 프레임의 머리(0xD3, 예비 6비트, 길이 10비트)와 꼬리 CRC-24Q의 바이트 수예요.
constexpr int kRtcmHead = 3;
constexpr int kRtcmCrc = 3;
constexpr std::uint8_t kRtcmPreamble = 0xD3;

std::uint8_t rawByte(QByteArrayView bytes, qsizetype at)
{
    return static_cast<std::uint8_t>(bytes[at]);
}

// 머리 셋 바이트가 RTCM3 머리면 내용 길이 L, 아니면 −1이에요.
int rtcmBodyLength(QByteArrayView bytes)
{
    if (bytes.size() < kRtcmHead || rawByte(bytes, 0) != kRtcmPreamble || (rawByte(bytes, 1) & 0xFC) != 0) return -1;
    return ((rawByte(bytes, 1) & 0x03) << 8) | rawByte(bytes, 2);
}
}

const RawRule* rawRule(QByteArrayView name)
{
    const auto found = std::ranges::find_if(kRawRules, [name](const RawRule& rule) { return name == QByteArrayView(rule.name); });
    return found == kRawRules.end() ? nullptr : &*found;
}

std::expected<int, QString> rawTarget(const QVariant& value)
{
    // sendCommand의 targetCompid와 같은 말이 되도록 명령 객체 읽기에 그 칸만 넘겨요(command 0은 늘 맞아요).
    const auto request = parseCommand({{QStringLiteral("command"), 0}, {QStringLiteral("targetCompid"), value}});
    if (!request) return std::unexpected(request.error());
    return request->targetCompid;
}

QString tunnelRefusal(const Payload& payload)
{
    // 1~32767은 등록된 장치의 통로(ESC 따위)라 플러그인이 쓰지 못해요.
    constexpr std::size_t at = offsetof(mavlink_tunnel_t, payload_type);
    const int type = payload.bytes[at] | (payload.bytes[at + 1] << 8);
    if (type == 0 || type >= kTunnelLocalTypeMin) return {};
    return QStringLiteral("field payload_type: out of range");
}

bool rtcmFramesOk(QByteArrayView bytes)
{
    // GPS 수신기는 이 바이트를 그대로 받으므로 처음부터 끝까지 CRC가 맞는 RTCM3 프레임만 이어져야 해요.
    if (bytes.isEmpty()) return false;
    qsizetype at = 0;
    while (at < bytes.size()) {
        const QByteArrayView rest = bytes.sliced(at);
        const int length = rtcmBodyLength(rest);
        if (length < 0 || rest.size() < kRtcmHead + length + kRtcmCrc) return false;
        const std::uint32_t sent = (std::uint32_t(rawByte(rest, kRtcmHead + length)) << 16)
            | (std::uint32_t(rawByte(rest, kRtcmHead + length + 1)) << 8) | rawByte(rest, kRtcmHead + length + 2);
        if (kgc::app::crc::crc24q(rest.first(kRtcmHead + length)) != sent) return false;
        at += kRtcmHead + length + kRtcmCrc;
    }
    return true;
}

std::expected<Sends, QString> RtcmAssembler::offer(const Payload& payload)
{
    dropped_ = false;
    const int flags = payload.bytes[offsetof(mavlink_gps_rtcm_data_t, flags)];
    const int length = payload.bytes[offsetof(mavlink_gps_rtcm_data_t, len)];
    if (length > kRtcmChunk) {
        clear();
        return std::unexpected(QStringLiteral("field len: out of range"));
    }
    const QByteArrayView data(reinterpret_cast<const char*>(payload.bytes.data()) + offsetof(mavlink_gps_rtcm_data_t, data), length);
    return (flags & 1) ? fragment(payload, flags, data) : whole(payload, data);
}

std::expected<Sends, QString> RtcmAssembler::fragment(const Payload& payload, int flags, QByteArrayView data)
{
    const int number = (flags >> 1) & 0x03;
    const int sequence = (flags >> 3) & 0x1F;
    if (longTotal_ > 0) {
        // 긴 프레임을 모으는 중에 온 조각은 번호와 상관없이 새 메시지의 시작이라 그 프레임을 버려요(덩이의 부름들은 이미 {ok: true}를 받았어요).
        dropped_ = true;
        clear();
    }
    if (number == 0) {
        // 새 메시지의 시작이 들던 조각을 버려요(그 부름들은 이미 {ok: true}를 받았어요).
        if (!held_.isEmpty()) dropped_ = true;
        clear();
        sequence_ = sequence;
        next_ = 1;
    } else if (sequence_ < 0 || sequence != sequence_ || number != next_) {
        // PX4는 조각을 받은 차례대로 수신기에 쓰므로 차례가 바뀌면 안 돼요.
        clear();
        return std::unexpected(QStringLiteral("field flags: out of range"));
    } else {
        ++next_;
    }
    bytes_.append(data);
    held_.append(payload);
    // 꽉 찬 조각은 다음 조각을 기다려요. 짧은 조각이나 넷째 조각이 메시지의 끝이에요.
    if (data.size() == kRtcmChunk && number < kRtcmFragments - 1) return Sends();
    return finish();
}

std::expected<Sends, QString> RtcmAssembler::whole(const Payload& payload, QByteArrayView data)
{
    if (longTotal_ > 0) {
        // 긴 프레임의 나머지예요. 모으는 동안 온 온전한 프레임도 나머지로 봐요(그래서 거절돼요).
        bytes_.append(data);
        held_.append(payload);
        if (bytes_.size() < longTotal_ && data.size() == kRtcmChunk) return Sends();
        if (bytes_.size() != longTotal_) {
            clear();
            return std::unexpected(QStringLiteral("field data: out of range"));
        }
        return finish();
    }
    if (!held_.isEmpty()) dropped_ = true;
    clear();
    if (rtcmFramesOk(data)) return Sends{payload};
    // 조각 넷에 들지 않는 긴 프레임(1029 B까지)은 조각 아닌 180 B씩 이어 와요(QGroundControl과 같은 꼴).
    const int body = rtcmBodyLength(data);
    if (data.size() == kRtcmChunk && body >= 0 && body + kRtcmHead + kRtcmCrc > kRtcmChunk * kRtcmFragments) {
        longTotal_ = body + kRtcmHead + kRtcmCrc;
        bytes_ = data.toByteArray();
        held_.append(payload);
        return Sends();
    }
    return std::unexpected(QStringLiteral("field data: out of range"));
}

std::expected<Sends, QString> RtcmAssembler::finish()
{
    const bool ok = rtcmFramesOk(bytes_);
    const Sends out = held_;
    clear();
    if (!ok) return std::unexpected(QStringLiteral("field data: out of range"));
    return out;
}

bool RtcmAssembler::lastDropped() const { return dropped_; }

void RtcmAssembler::clear()
{
    // 버림 표시는 offer마다 새로 정하므로 여기서는 두어요.
    sequence_ = -1;
    next_ = 0;
    longTotal_ = 0;
    bytes_.clear();
    held_.clear();
}

int rawFrameBytes(const kgc::comm::mavlink::MessageInfo& info, const Payload& payload)
{
    // finalizeMessage의 _mav_trim_payload처럼 끝의 0을 떼고(적어도 1바이트) 머리 10 + CRC 2를 더해요.
    int length = info.maxLength;
    while (length > 1 && payload.bytes[length - 1] == 0) --length;
    return MAVLINK_NUM_NON_PAYLOAD_BYTES + length;
}

QString encodeReason(const kgc::comm::mavlink::EncodeFailure& failure)
{
    using kgc::comm::mavlink::EncodeFault;
    QString word;
    switch (failure.fault) {
    case EncodeFault::UnknownField: word = QStringLiteral("unknown field"); break;
    case EncodeFault::NotANumber: word = QStringLiteral("not a number"); break;
    case EncodeFault::NotInteger: word = QStringLiteral("not an integer"); break;
    case EncodeFault::OutOfRange: word = QStringLiteral("out of range"); break;
    case EncodeFault::TooLong: word = QStringLiteral("too long"); break;
    case EncodeFault::TooManyItems: word = QStringLiteral("too many items"); break;
    }
    return QStringLiteral("field %1: %2").arg(QString::fromUtf8(failure.field), word);
}

ByteBudget::ByteBudget(int bytesPerSecond) : rate_(bytesPerSecond) {}

void ByteBudget::refill(qint64 nowMs)
{
    // 처음은 1초어치 가득이고, 그 뒤 지난 ms만큼 차요. 시간이 거꾸로 가면 차지 않고 앞 때를 그대로 둬요.
    const qint64 full = rate_ * 1000;
    if (credit_ < 0) {
        credit_ = full;
        at_ = nowMs;
    } else if (nowMs > at_) {
        credit_ = std::min(full, credit_ + (nowMs - at_) * rate_);
        at_ = nowMs;
    }
}

bool ByteBudget::fits(int frameBytes, qint64 nowMs)
{
    refill(nowMs);
    return credit_ >= qint64(frameBytes) * 1000;
}

bool ByteBudget::admit(int frameBytes, qint64 nowMs)
{
    if (!fits(frameBytes, nowMs)) return false;
    credit_ -= qint64(frameBytes) * 1000;
    return true;
}
}
