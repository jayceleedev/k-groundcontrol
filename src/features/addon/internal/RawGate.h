// [0.8.0 5.6] specs/features/0.8.0-addon-code.md
#pragma once
#include <kgc/comm/mavlink/MessageCodec.h>
#include <kgc/vehicle/outbound/OutboundKind.h>
#include <QByteArray>
#include <QByteArrayView>
#include <QList>
#include <QString>
#include <QVariant>
#include <QtGlobal>
#include <expected>
namespace kgc::addon {
// 플러그인이 보낼 수 있는 원시 메시지 하나예요(허용 목록 14개, 모두 Command).
struct RawRule { const char* name; kgc::vehicle::outbound::OutboundKind kind; };
const RawRule* rawRule(QByteArrayView name);                                      // nullptr = not allowed
std::expected<int, QString> rawTarget(const QVariant& value);                     // targetCompid 정수 0~255, 아니면 "field targetCompid: <말>"
QString tunnelRefusal(const kgc::comm::mavlink::Payload& payload);                // TUNNEL payload_type 0·32768 이상만, 아니면 "field payload_type: out of range"
bool rtcmFramesOk(QByteArrayView bytes);                                          // 비지 않고 온전한 RTCM3 프레임만 이어짐
// GPS_RTCM_DATA의 조각과 720 B보다 긴 프레임을 모아 온전한 RTCM3인지 본 뒤 함께 내줘요(플러그인·기체마다 하나).
class RtcmAssembler {
public:
    std::expected<QList<kgc::comm::mavlink::Payload>, QString> offer(const kgc::comm::mavlink::Payload& payload);   // 지금 보낼 것(빈 목록 = 들고 있음) 또는 거절 글
    bool lastDropped() const;               // 바로 앞 offer에서 새 메시지의 시작이 들던 것을 버림(5.6-8)
    void clear();
private:
    std::expected<QList<kgc::comm::mavlink::Payload>, QString> fragment(const kgc::comm::mavlink::Payload& payload, int flags, QByteArrayView data);
    std::expected<QList<kgc::comm::mavlink::Payload>, QString> whole(const kgc::comm::mavlink::Payload& payload, QByteArrayView data);
    std::expected<QList<kgc::comm::mavlink::Payload>, QString> finish();   // 모은 바이트가 온전하면 들던 것을 모두, 아니면 거절
    int sequence_ = -1;                     // 모으는 조각의 순번, −1 = 없음
    int next_ = 0;                          // 다음 조각 번호
    int longTotal_ = 0;                     // 모으는 긴 프레임(720 B 넘음)의 길이 L + 6, 0 = 없음
    bool dropped_ = false;                  // lastDropped의 값
    QByteArray bytes_;                      // 모은 data
    QList<kgc::comm::mavlink::Payload> held_;   // 들고 있는 메시지(조각이나 긴 프레임의 덩이)
};
int rawFrameBytes(const kgc::comm::mavlink::MessageInfo& info, const kgc::comm::mavlink::Payload& payload);   // 12 + 끝 0을 뺀 길이
QString encodeReason(const kgc::comm::mavlink::EncodeFailure& failure);           // "field <이름>: <말>"
// 프레임 바이트의 1초 몫이에요(1/1000 바이트 정수 셈, 처음은 가득, 시간만큼 차고 가득을 넘지 않음).
class ByteBudget {
public:
    explicit ByteBudget(int bytesPerSecond);
    bool fits(int frameBytes, qint64 nowMs);                // 채우기만 하고 쓰지 않음
    bool admit(int frameBytes, qint64 nowMs);               // 맞으면 씀
private:
    void refill(qint64 nowMs);
    qint64 rate_;
    qint64 credit_ = -1;                                    // 1/1000 바이트 단위, −1 = 아직 안 씀
    qint64 at_ = 0;
};
}
