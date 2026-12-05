// [0.8.0 10.10] specs/features/0.8.0-addon-code.md
// [0.8.0 T10] specs/features/0.8.0-addon-code.md
#include "RawGate.h"
#include <kgc/app/crc/Crc.h>
#include <QtTest>
#include <cmath>
#include <cstddef>
#include <cstring>
#include <limits>
using namespace kgc::addon;
using kgc::comm::mavlink::EncodeFailure;
using kgc::comm::mavlink::EncodeFault;
using kgc::comm::mavlink::Payload;
using kgc::comm::mavlink::messageInfo;
namespace {
const QByteArray kRtcm1005 = QByteArray::fromHex("d300133ed7d30202980edeef34b4bd62ac0941986f33360b98");
const QByteArray kUbxReset = QByteArray::fromHex("b56206040400ffff02000e61");
constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();

// RTCM3 프레임으로 감싸요: d3, 10비트 길이(큰 끝 두 바이트), 내용, 앞 전부의 CRC-24Q(큰 끝 세 바이트).
QByteArray rtcmFrame(int length, int step, int offset)
{
    QByteArray frame;
    frame.append(char(0xD3)).append(char((length >> 8) & 0x03)).append(char(length & 0xFF));
    for (int i = 0; i < length; ++i) frame.append(char((i * step + offset) & 0xFF));
    const std::uint32_t crc = kgc::app::crc::crc24q(frame);
    return frame.append(char(crc >> 16)).append(char(crc >> 8)).append(char(crc));
}
const QByteArray kF174 = rtcmFrame(174, 7, 1);
const QByteArray kF294 = rtcmFrame(294, 3, 5);
const QByteArray kF1000 = rtcmFrame(994, 5, 3);
const QByteArray kF1029 = rtcmFrame(1023, 11, 7);
const QByteArray kF721 = rtcmFrame(715, 13, 2);
const QByteArray kF720 = rtcmFrame(714, 17, 9);
const QByteArray kF900 = rtcmFrame(894, 19, 4);

// GPS_RTCM_DATA의 페이로드예요(flags, len, data).
Payload rtcm(int flags, QByteArrayView data, int length = -1)
{
    Payload payload;
    payload.bytes[offsetof(mavlink_gps_rtcm_data_t, flags)] = std::uint8_t(flags);
    payload.bytes[offsetof(mavlink_gps_rtcm_data_t, len)] = std::uint8_t(length < 0 ? data.size() : length);
    std::memcpy(payload.bytes.data() + offsetof(mavlink_gps_rtcm_data_t, data), data.data(), size_t(std::min<qsizetype>(data.size(), 180)));
    return payload;
}
int fragmentFlags(int number, int sequence) { return 1 | (number << 1) | (sequence << 3); }
QByteArray lastChanged(QByteArray frame)
{
    frame[frame.size() - 1] = char(frame.at(frame.size() - 1) ^ 0x01);
    return frame;
}
// 1번 바이트의 예비 비트(0x04)를 켜고 CRC를 다시 셈해요: CRC는 맞으므로 예비 비트 검사만 이 프레임을 거절해요.
QByteArray reservedSet(QByteArray frame)
{
    frame[1] = char(frame.at(1) | 0x04);
    frame.chop(3);
    const std::uint32_t crc = kgc::app::crc::crc24q(frame);
    return frame.append(char(crc >> 16)).append(char(crc >> 8)).append(char(crc));
}

Payload encoded(const char* name, const QVariantMap& fields)
{
    const auto payload = kgc::comm::mavlink::encodePayload(*messageInfo(QByteArrayView(name)), fields);
    return payload ? *payload : Payload();
}

QVariantList byteList(int count, int first)
{
    QVariantList bytes;
    for (int i = 0; i < count; ++i) bytes << ((first + i) & 0xFF);
    return bytes;
}

// 한 사건: 그 플러그인과 모두의 몫이 둘 다 맞을 때만 둘 다 써요(5.6-2 ⑧).
bool admitBoth(ByteBudget& own, ByteBudget& shared, int bytes, qint64 now)
{
    if (!own.fits(bytes, now) || !shared.fits(bytes, now)) return false;
    return own.admit(bytes, now) && shared.admit(bytes, now);
}

// 몫(1/1000 바이트)이 [mB, mB + 1000) 안인지 같은 때의 fits로 봐요(같은 때는 차지 않아요).
void compareCredit(ByteBudget& budget, qint64 creditMilli, qint64 now)
{
    QVERIFY(budget.fits(int(creditMilli / 1000), now));
    QVERIFY(!budget.fits(int(creditMilli / 1000) + 1, now));
}
}
class RawGateTest : public QObject {
    Q_OBJECT
private slots:
    void test_T10_allow_list();
    void test_T10_targets_and_sizes();
    void test_T10_frame_bytes();
    void test_T10_encode_reason();
    void test_T10_budget_rates();
    void test_T10_budget_bursts();
    void test_T10_target_compid();
    void test_T10_tunnel_types();
    void test_T10_rtcm_frames();
    void test_T10_rtcm_assembler();
};
/** T10 R1: 허용 목록 14개는 있고 종류가 Command이며, 앱이 주인인 메시지·소문자·모르는 이름·GPS_INJECT_DATA·MOUNT_CONTROL은 not allowed예요. */
void RawGateTest::test_T10_allow_list()
{
    const QList<QByteArray> allowed{"GPS_RTCM_DATA", "GIMBAL_MANAGER_SET_ATTITUDE", "GIMBAL_MANAGER_SET_PITCHYAW",
        "GIMBAL_MANAGER_SET_MANUAL_CONTROL", "DIGICAM_CONTROL", "NAMED_VALUE_FLOAT", "NAMED_VALUE_INT", "DEBUG", "DEBUG_VECT",
        "DEBUG_FLOAT_ARRAY", "TUNNEL", "PLAY_TUNE", "PLAY_TUNE_V2", "LED_CONTROL"};
    for (const QByteArray& name : allowed) {
        const RawRule* rule = rawRule(name);
        QVERIFY2(rule, name.constData());
        QCOMPARE(rule->kind, kgc::vehicle::outbound::OutboundKind::Command);
    }
    const QList<QByteArray> refused{"COMMAND_LONG", "COMMAND_INT", "COMMAND_ACK", "PARAM_SET", "HEARTBEAT", "SET_MODE",
        "MISSION_ITEM_INT", "MANUAL_CONTROL", "RC_CHANNELS_OVERRIDE", "SET_POSITION_TARGET_GLOBAL_INT", "SETUP_SIGNING", "LOG_ERASE",
        "FILE_TRANSFER_PROTOCOL", "SERIAL_CONTROL", "STATUSTEXT", "play_tune", "NO_SUCH_MESSAGE", "", "GPS_INJECT_DATA", "MOUNT_CONTROL"};
    for (const QByteArray& name : refused) QVERIFY2(!rawRule(name), name.constData());
}
/** T10 R3: 대상 칸은 GPS_RTCM_DATA·이름 값·디버그 여섯에 없고 나머지 여덟에 둘 다 있으며, 최대 프레임(12 + 최대 페이로드)이 표와 같아요. */
void RawGateTest::test_T10_targets_and_sizes()
{
    const QList<std::tuple<const char*, bool, int>> rows{{"GPS_RTCM_DATA", false, 194}, {"GIMBAL_MANAGER_SET_ATTITUDE", true, 47},
        {"GIMBAL_MANAGER_SET_PITCHYAW", true, 35}, {"GIMBAL_MANAGER_SET_MANUAL_CONTROL", true, 35}, {"DIGICAM_CONTROL", true, 25},
        {"NAMED_VALUE_FLOAT", false, 30}, {"NAMED_VALUE_INT", false, 30}, {"DEBUG", false, 21}, {"DEBUG_VECT", false, 42},
        {"DEBUG_FLOAT_ARRAY", false, 264}, {"TUNNEL", true, 145}, {"PLAY_TUNE", true, 244}, {"PLAY_TUNE_V2", true, 266},
        {"LED_CONTROL", true, 41}};
    for (const auto& [name, targets, frame] : rows) {
        const auto* info = messageInfo(QByteArrayView(name));
        QVERIFY2(info, name);
        QCOMPARE(info->targetSystemOffset >= 0, targets);
        QCOMPARE(info->targetComponentOffset >= 0, targets);
        QCOMPARE(12 + info->maxLength, frame);
    }
}
/** T10 R4: rawFrameBytes가 끝의 0을 뗀 길이 + 12로 진짜 pack 함수의 프레임 길이와 같은지 봐요(11개와 모두 0인 페이로드). */
void RawGateTest::test_T10_frame_bytes()
{
    const QString tune = QStringLiteral("MFT200L16<cdefgab>");
    const auto frameOf = [](const char* name, const QVariantMap& fields) { return rawFrameBytes(*messageInfo(QByteArrayView(name)), encoded(name, fields)); };
    QCOMPARE(frameOf("PLAY_TUNE", {{"target_system", 1}, {"target_component", 1}, {"tune", tune}}), 32);
    QCOMPARE(frameOf("PLAY_TUNE_V2", {{"target_system", 1}, {"target_component", 1}, {"format", 1}, {"tune", tune}}), 36);
    QCOMPARE(frameOf("GIMBAL_MANAGER_SET_PITCHYAW", {{"target_system", 1}, {"target_component", 1}, {"flags", 16}, {"gimbal_device_id", 0},
                                                     {"pitch", -0.5}, {"yaw", 0.25}, {"pitch_rate", kNaN}, {"yaw_rate", kNaN}}), 34);
    QCOMPARE(frameOf("GIMBAL_MANAGER_SET_PITCHYAW", {{"target_system", 1}, {"target_component", 1}}), 34);
    QCOMPARE(frameOf("NAMED_VALUE_FLOAT", {{"time_boot_ms", 1000}, {"name", "rpm"}, {"value", 1234.5}}), 23);
    QCOMPARE(frameOf("GPS_RTCM_DATA", {{"flags", 0}, {"len", 180}, {"data", byteList(180, 0xD3)}}), 194);
    QCOMPARE(frameOf("GPS_RTCM_DATA", {{"flags", 0}, {"len", 10}, {"data", byteList(10, 1)}}), 24);
    QCOMPARE(frameOf("TUNNEL", {{"target_system", 1}, {"target_component", 1}, {"payload_type", 32768}, {"payload_length", 3},
                                {"payload", QVariantList{1, 2, 3}}}), 20);
    QCOMPARE(frameOf("LED_CONTROL", {{"target_system", 1}, {"target_component", 1}, {"instance", 0}, {"pattern", 0}, {"custom_len", 3},
                                     {"custom_bytes", QVariantList{255, 0, 0}}}), 18);
    QCOMPARE(frameOf("DIGICAM_CONTROL", {{"target_system", 1}, {"target_component", 100}, {"shot", 1}}), 23);
    QVariantList example;
    for (char byte : kRtcm1005) example << int(std::uint8_t(byte));
    QCOMPARE(frameOf("GPS_RTCM_DATA", {{"flags", 0}, {"len", 25}, {"data", example}}), 39);
    const auto* pitchyaw = messageInfo(QByteArrayView("GIMBAL_MANAGER_SET_PITCHYAW"));
    QCOMPARE(pitchyaw->maxLength, 23);
    QCOMPARE(rawFrameBytes(*pitchyaw, Payload()), 13);
}
/** T10 R5: encodeReason이 싸기 실패를 "field <이름>: <말>"로 옮겨요. */
void RawGateTest::test_T10_encode_reason()
{
    QCOMPARE(encodeReason({EncodeFault::UnknownField, "param9"}), QStringLiteral("field param9: unknown field"));
    QCOMPARE(encodeReason({EncodeFault::NotANumber, "pitch"}), QStringLiteral("field pitch: not a number"));
    QCOMPARE(encodeReason({EncodeFault::NotInteger, "flags"}), QStringLiteral("field flags: not an integer"));
    QCOMPARE(encodeReason({EncodeFault::OutOfRange, "target_component"}), QStringLiteral("field target_component: out of range"));
    QCOMPARE(encodeReason({EncodeFault::TooLong, "tune"}), QStringLiteral("field tune: too long"));
    QCOMPARE(encodeReason({EncodeFault::TooManyItems, "data"}), QStringLiteral("field data: too many items"));
}
/** T10 R2 B1·B2·B3·B6: 한 플러그인 2048 B/s·모두 3072 B/s 몫이 1초어치로 시작해 ms마다 차고, 넘으면 rate limit이에요(끝 몫 포함). */
void RawGateTest::test_T10_budget_rates()
{
    ByteBudget own(2048), shared(3072);
    for (int t = 0; t <= 120; t += 10) {
        QCOMPARE(admitBoth(own, shared, 267, t), t <= 70);
        if (t == 0) {
            compareCredit(own, 1781000, 0);
            compareCredit(shared, 2805000, 0);
        }
        if (t == 70) compareCredit(own, 55360, 70);
    }
    compareCredit(own, 157760, 120);
    // 80 ms부터는 자기 몫에서 먼저 걸려 모두의 몫은 70 ms 뒤로 차지 않았어요.
    compareCredit(shared, 1151040, 70);
    ByteBudget two(2048), twoShared(3072);
    for (int t = 0; t <= 1500; t += 50) QVERIFY(admitBoth(two, twoShared, 100, t));
    compareCredit(two, 1948000, 1500);
    compareCredit(twoShared, 2972000, 1500);
    ByteBudget a(2048), b(2048), both(3072);
    for (int t = 0; t <= 500; t += 50) QVERIFY(admitBoth(a, both, 200, t) && admitBoth(b, both, 200, t));
    compareCredit(a, 872000, 500);
    compareCredit(b, 872000, 500);
    compareCredit(both, 208000, 500);
    ByteBudget six(2048), sixShared(3072);
    for (int t = 0; t <= 190; t += 10) {
        QCOMPARE(admitBoth(six, sixShared, 266, t), t <= 70 || t == 170);
        if (t == 70) compareCredit(six, 63360, 70);
        if (t == 170) compareCredit(six, 2160, 170);
    }
}
/** T10 R2 B4·B5·B7·V8: 0 ms에 몰아 보내기, 세 플러그인이 나눠 쓰는 몫(먼저 온 것이 가져감), 명령 45 B를 46번, 194 B 프레임 10개·모두 15개예요. */
void RawGateTest::test_T10_budget_bursts()
{
    ByteBudget own(2048), shared(3072);
    for (int i = 0; i < 8; ++i) QCOMPARE(admitBoth(own, shared, 267, 0), i < 7);
    compareCredit(own, 179000, 0);
    QVERIFY(admitBoth(own, shared, 267, 100));
    compareCredit(own, 116800, 100);
    QVERIFY(!admitBoth(own, shared, 267, 131));
    compareCredit(own, 180288, 131);
    QVERIFY(admitBoth(own, shared, 267, 1000));
    compareCredit(own, 1693000, 1000);
    compareCredit(shared, 2805000, 1000);
    ByteBudget a(2048), b(2048), c(2048), all(3072);
    const QList<std::pair<int, QString>> expected{{0, "abc"}, {50, "abc"}, {100, "abc"}, {150, "abc"}, {200, "a"}, {250, "a"}, {300, ""},
                                                  {350, "a"}, {400, "a"}};
    for (const auto& [t, sent] : expected) {
        QString actual;
        if (admitBoth(a, all, 267, t)) actual += u'a';
        if (admitBoth(b, all, 267, t)) actual += u'b';
        if (admitBoth(c, all, 267, t)) actual += u'c';
        QCOMPARE(actual, sent);
    }
    compareCredit(a, 731200, 400);
    compareCredit(b, 1799200, 400);
    compareCredit(c, 1799200, 400);
    compareCredit(all, 28800, 400);
    ByteBudget command(2048), commandShared(3072);
    for (int i = 0; i < 46; ++i) QCOMPARE(admitBoth(command, commandShared, 45, 0), i < 45);
    compareCredit(command, 23000, 0);
    QVERIFY(admitBoth(command, commandShared, 45, 22));
    compareCredit(command, 23056, 22);
    QVERIFY(!admitBoth(command, commandShared, 45, 23));
    compareCredit(command, 25104, 23);
    compareCredit(commandShared, 1069584, 22);
    // V8: 194 B(180 B RTCM3 프레임 하나의 GPS_RTCM_DATA, R4)를 0 ms에 몰아 보내면 한 플러그인은 10개, 둘째 플러그인을 더해도 모두 15개예요.
    ByteBudget first(2048), second(2048), rtcmShared(3072);
    for (int i = 0; i < 11; ++i) QCOMPARE(admitBoth(first, rtcmShared, 194, 0), i < 10);
    for (int i = 0; i < 6; ++i) QCOMPARE(admitBoth(second, rtcmShared, 194, 0), i < 5);
}
/** T10 R6: targetCompid는 0~255의 정수만이고 sendCommand와 같은 말로 거절해요. */
void RawGateTest::test_T10_target_compid()
{
    QCOMPARE(rawTarget(154).value(), 154);
    QCOMPARE(rawTarget(0).value(), 0);
    QCOMPARE(rawTarget(255).value(), 255);
    QCOMPARE(rawTarget(2.0).value(), 2);
    const QList<std::pair<QVariant, QString>> refused{{QVariant(), "not a number"}, {1.5, "not an integer"}, {256, "out of range"},
        {-1, "out of range"}, {QStringLiteral("1"), "not a number"}, {true, "not a number"}, {kNaN, "not a number"},
        {std::numeric_limits<double>::infinity(), "out of range"}};
    for (const auto& [value, word] : refused) QCOMPARE(rawTarget(value).error(), QStringLiteral("field targetCompid: ") + word);
}
/** T10 R7: TUNNEL payload_type은 0(모름)과 32768 이상만, 1~32767(등록된 장치의 통로)은 out of range예요. */
void RawGateTest::test_T10_tunnel_types()
{
    for (const auto& [type, refused] : QList<std::pair<int, bool>>{{0, false}, {1, true}, {200, true}, {211, true}, {32767, true},
                                                                    {32768, false}, {65535, false}}) {
        Payload payload;
        payload.bytes[0] = std::uint8_t(type & 0xFF);
        payload.bytes[1] = std::uint8_t(type >> 8);
        QCOMPARE(tunnelRefusal(payload), refused ? QStringLiteral("field payload_type: out of range") : QString());
    }
}
/** T10 R8: 온전한 RTCM3 프레임의 이음만 참이고(공개된 1005 예, 긴 프레임 머리·CRC 포함), crc24q("123456789") = cde703이에요.
 * 예비 비트가 켜진 1005는 CRC를 다시 셈해 맞춰도 거짓이에요(머리의 위 6비트는 0, 5.6-8). */
void RawGateTest::test_T10_rtcm_frames()
{
    QCOMPARE(kgc::app::crc::crc24q("123456789"), 0xCDE703U);
    QVERIFY(rtcmFramesOk(kRtcm1005));
    QVERIFY(rtcmFramesOk(kRtcm1005 + kRtcm1005));
    QVERIFY(rtcmFramesOk(kF174));
    QCOMPARE(kF174.size(), 180);
    QCOMPARE(kF174.first(3).toHex(), QByteArray("d300ae"));
    const QList<std::tuple<QByteArray, const char*, const char*>> heads{{kF294, "d30126", "4c749d"}, {kF1000, "d303e2", "37a469"},
        {kF1029, "d303ff", "130ca6"}, {kF721, "d302cb", "8f0d77"}, {kF720, "d302ca", "c0abd8"}, {kF900, "d3037e", "ea487d"}};
    for (const auto& [frame, head, crc] : heads) {
        QCOMPARE(frame.first(3).toHex(), QByteArray(head));
        QCOMPARE(frame.last(3).toHex(), QByteArray(crc));
        QVERIFY(rtcmFramesOk(frame));
    }
    QByteArray flipped = kRtcm1005;
    flipped[10] = char(flipped.at(10) ^ 0x01);
    QByteArray reserved = kRtcm1005;
    reserved[1] = char(reserved.at(1) | 0x04);
    for (const QByteArray& bad : {QByteArray(), flipped, reserved, kRtcm1005.first(24), kRtcm1005 + QByteArray(1, '\0'), kUbxReset,
                                  kRtcm1005 + kUbxReset, reservedSet(kRtcm1005), kRtcm1005 + reservedSet(kRtcm1005)})
        QVERIFY2(!rtcmFramesOk(bad), bad.toHex().constData());
}
/** T10 R9: RtcmAssembler가 조각 모으기·720 B보다 긴 프레임의 180 B 덩이·차례와 순번·CRC·새 메시지의 시작이 버린 것(lastDropped)을
 * §5.6-8대로 다루는지 한 모음기로 차례대로 봐요. 긴 프레임을 모으는 중에 온 번호 1의 조각(버림과 거절 둘 다) 다음 끝 두 줄은
 * 예비 비트를 켜고 CRC를 다시 셈해 맞춘 1005와 F1000의 첫 덩이예요: 온전한 프레임도, 긴 프레임의 시작(0xD3, 위 6비트 0)도 아니라
 * field data: out of range예요. */
void RawGateTest::test_T10_rtcm_assembler()
{
    RtcmAssembler assembler;
    int step = 0;
    // expected: "hold", "send N", 또는 거절 글이고, 끝의 "+drop"은 그 부름 뒤 lastDropped()가 참이에요.
    const auto offer = [&assembler, &step](const Payload& payload, const QString& expected) {
        ++step;
        const auto result = assembler.offer(payload);
        QString actual = !result ? result.error() : result->isEmpty() ? QStringLiteral("hold") : QStringLiteral("send %1").arg(result->size());
        if (assembler.lastDropped()) actual += QStringLiteral("+drop");
        QVERIFY2(actual == expected, qPrintable(QStringLiteral("step %1: %2 / %3").arg(step).arg(actual, expected)));
    };
    const auto chunks = [&offer](const QByteArray& frame, int count, const QString& last) {
        for (int i = 0; i < count; ++i) offer(rtcm(0, QByteArrayView(frame).sliced(i * 180, std::min<qsizetype>(180, frame.size() - i * 180))),
                                              i + 1 < count ? QStringLiteral("hold") : last);
    };
    const QString data = QStringLiteral("field data: out of range");
    const QString flags = QStringLiteral("field flags: out of range");
    offer(rtcm(0, kRtcm1005), "send 1");
    offer(rtcm(0, kUbxReset), data);
    offer(rtcm(0, kRtcm1005, 181), "field len: out of range");
    offer(rtcm(fragmentFlags(0, 5), kF294.first(180)), "hold");
    offer(rtcm(fragmentFlags(1, 5), kF294.sliced(180)), "send 2");
    offer(rtcm(fragmentFlags(0, 6), kF174), "hold");
    offer(rtcm(fragmentFlags(1, 6), kF174), "hold");
    offer(rtcm(fragmentFlags(2, 6), QByteArray()), "send 3");
    for (int number = 0; number < 4; ++number) offer(rtcm(fragmentFlags(number, 7), kF174), number < 3 ? "hold" : "send 4");
    offer(rtcm(fragmentFlags(1, 8), kF294.sliced(180)), flags);
    offer(rtcm(fragmentFlags(0, 9), kF294.first(180)), "hold");
    offer(rtcm(fragmentFlags(1, 10), kF294.sliced(180)), flags);
    const QByteArray badTail = lastChanged(kF294);
    offer(rtcm(fragmentFlags(0, 11), badTail.first(180)), "hold");
    offer(rtcm(fragmentFlags(1, 11), badTail.sliced(180)), data);
    offer(rtcm(fragmentFlags(0, 12), kF294.first(180)), "hold");
    offer(rtcm(fragmentFlags(0, 13), kF294.first(180)), "hold+drop");
    offer(rtcm(fragmentFlags(1, 13), kF294.sliced(180)), "send 2");
    offer(rtcm(fragmentFlags(0, 14), kF294.first(180)), "hold");
    offer(rtcm(0, kRtcm1005), "send 1+drop");
    offer(rtcm(fragmentFlags(1, 14), kF294.sliced(180)), flags);
    offer(rtcm(fragmentFlags(0, 15), kRtcm1005), "send 1");
    chunks(kF1000, 6, "send 6");
    chunks(lastChanged(kF1000), 6, data);
    chunks(kF1029, 6, "send 6");
    chunks(kF721, 5, "send 5");
    offer(rtcm(0, kF720.first(180)), data);
    chunks(kF1000, 2, "hold");
    offer(rtcm(0, kF1000.sliced(360, 100)), data);
    chunks(kF721, 4, "hold");
    offer(rtcm(0, kF1000.first(180)), data);
    chunks(kF1000, 1, "hold");
    offer(rtcm(0, kRtcm1005), data);
    chunks(kF900, 1, "hold");
    offer(rtcm(fragmentFlags(0, 16), kF294.first(180)), "hold+drop");
    offer(rtcm(fragmentFlags(1, 16), kF294.sliced(180)), "send 2");
    // 긴 프레임을 모으는 중에 온 번호 1의 조각: 먼저 그 프레임을 버리고(버림), 이어 차례가 틀려 거절이에요(5.6-8 offer).
    chunks(kF1000, 1, "hold");
    offer(rtcm(fragmentFlags(1, 17), kF294.sliced(180)), flags + QStringLiteral("+drop"));
    offer(rtcm(0, reservedSet(kRtcm1005)), data);
    chunks(reservedSet(kF1000), 1, data);
}

QTEST_APPLESS_MAIN(RawGateTest)
#include "test_T10_raw_gate.moc"
