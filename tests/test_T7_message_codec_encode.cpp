// [0.8.0 T7] specs/features/0.8.0-addon-code.md
#include <kgc/comm/mavlink/MessageCodec.h>
#include <QtTest>
#include <algorithm>
#include <array>
#include <cstring>
#include <limits>
#include <optional>
#include <utility>
using kgc::comm::mavlink::EncodeFault;
using kgc::comm::mavlink::messageInfo;
namespace {
constexpr std::uint8_t kChannel = 3;
constexpr std::uint8_t kSystem = 255;
constexpr std::uint8_t kComponent = 190;
// 생성 함수는 char·바이트 배열을 칸 수만큼 그대로 복사하므로 칸 수만큼의 버퍼를 넘겨요.
template<std::size_t N> std::array<char, N> chars(const char* text)
{
    std::array<char, N> buffer{};
    std::memcpy(buffer.data(), text, std::min(N, std::strlen(text)));
    return buffer;
}
template<std::size_t N> std::array<std::uint8_t, N> octets(const QByteArray& bytes)
{
    std::array<std::uint8_t, N> buffer{};
    std::memcpy(buffer.data(), bytes.constData(), std::min<std::size_t>(N, std::size_t(bytes.size())));
    return buffer;
}
// 1부터 count까지 센 배열 값이에요(경계 줄의 칸 수를 맞춰요).
QVariantList counting(int count)
{
    QVariantList items;
    for (int index = 1; index <= count; ++index) items.append(index);
    return items;
}
using Generate = void (*)(mavlink_message_t& out);
// §10.7.4 E 표 한 줄: 입력, setTargets, 순번, len, 페이로드 앞부분(나머지는 0으로 maxLength까지), 프레임, 같은 순번의 생성 함수.
struct EncodeRow {
    const char* id;
    const char* message;
    QVariantMap input;
    std::optional<std::pair<std::uint8_t, std::uint8_t>> targets;
    std::uint8_t sequence;
    int length;
    const char* payload;
    const char* frame;
    Generate generated;
};
constexpr std::pair<std::uint8_t, std::uint8_t> kOne{1, 1};
// E1~E7이에요(표가 길어 둘로 나눠요).
QList<EncodeRow> firstEncodeRows()
{
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const auto one = kOne;
    return {
        {"E1", "COMMAND_LONG", {{"command", 176}, {"param1", 1}, {"param2", 4}}, one, 40, 32,
         "0000803f000080400000000000000000000000000000000000000000b0000101",
         "fd20000028ffbe4c00000000803f000080400000000000000000000000000000000000000000b000010105c1",
         [](mavlink_message_t& out) { mavlink_msg_command_long_pack_chan(kSystem, kComponent, kChannel, &out, 1, 1, 176, 0, 1, 4, 0, 0, 0, 0, 0); }},
        {"E2", "GIMBAL_MANAGER_SET_PITCHYAW", {{"flags", 16}, {"gimbal_device_id", 0}, {"pitch", -0.5}, {"yaw", 0.25},
         {"pitch_rate", nan}, {"yaw_rate", nan}}, one, 41, 22, "10000000000000bf0000803e0000c07f0000c07f0101",
         "fd16000029ffbe1f010010000000000000bf0000803e0000c07f0000c07f0101bf7e",
         [](mavlink_message_t& out) {
             const float nanf = std::numeric_limits<float>::quiet_NaN();
             mavlink_msg_gimbal_manager_set_pitchyaw_pack_chan(kSystem, kComponent, kChannel, &out, 1, 1, 16, 0, -0.5F, 0.25F, nanf, nanf);
         }},
        {"E3", "PLAY_TUNE", {{"tune", QStringLiteral("MFT200L8G")}}, one, 42, 11, "01014d46543230304c3847",
         "fd0b00002affbe02010001014d46543230304c3847d67e",
         [](mavlink_message_t& out) {
             mavlink_msg_play_tune_pack_chan(kSystem, kComponent, kChannel, &out, 1, 1, chars<30>("MFT200L8G").data(), chars<200>("").data());
         }},
        {"E4", "GPS_RTCM_DATA", {{"flags", 0}, {"len", 10}, {"data", QByteArray::fromHex("d300133ed000038a5c01")}}, one, 43, 12,
         "000ad300133ed000038a5c01", "fd0c00002bffbee90000000ad300133ed000038a5c015bdc",
         [](mavlink_message_t& out) {
             mavlink_msg_gps_rtcm_data_pack_chan(kSystem, kComponent, kChannel, &out, 0, 10,
                                                 octets<180>(QByteArray::fromHex("d300133ed000038a5c01")).data());
         }},
        {"E5", "NAMED_VALUE_FLOAT", {{"time_boot_ms", 1000}, {"name", QStringLiteral("batt2")}, {"value", 12.6}}, one, 44, 13,
         "e80300009a9949416261747432", "fd0d00002cffbefb0000e80300009a9949416261747432db6e",
         [](mavlink_message_t& out) { mavlink_msg_named_value_float_pack_chan(kSystem, kComponent, kChannel, &out, 1000, chars<10>("batt2").data(), 12.6F); }},
        {"E6", "TUNNEL", {{"payload_type", 32768}, {"payload_length", 4}, {"payload", QVariantList{1, 2, 3, 4}}}, one, 45, 9,
         "008001010401020304", "fd0900002dffbe810100008001010401020304a77c",
         [](mavlink_message_t& out) {
             mavlink_msg_tunnel_pack_chan(kSystem, kComponent, kChannel, &out, 1, 1, 32768, 4, octets<128>(QByteArray::fromHex("01020304")).data());
         }},
        {"E7", "DEBUG_VECT", {{"name", QStringLiteral("acc")}, {"time_usec", QStringLiteral("18446744073709551615")}, {"x", 1}, {"y", 2},
         {"z", 3}}, one, 46, 23, "ffffffffffffffff0000803f0000004000004040616363",
         "fd1700002effbefa0000ffffffffffffffff0000803f0000004000004040616363bb77",
         [](mavlink_message_t& out) {
             mavlink_msg_debug_vect_pack_chan(kSystem, kComponent, kChannel, &out, chars<10>("acc").data(),
                                              std::numeric_limits<std::uint64_t>::max(), 1, 2, 3);
         }},
    };
}
// E8~E14예요.
QList<EncodeRow> lastEncodeRows()
{
    const double inf = std::numeric_limits<double>::infinity();
    const auto one = kOne;
    return {
        {"E8", "SYSTEM_TIME", {{"time_unix_usec", 1764748800123456.0}, {"time_boot_ms", 1000}}, one, 47, 10, "4062599907450600e803",
         "fd0a00002fffbe0200004062599907450600e8034197",
         [](mavlink_message_t& out) { mavlink_msg_system_time_pack_chan(kSystem, kComponent, kChannel, &out, 1764748800123456ULL, 1000); }},
        {"E9", "STATUSTEXT", {{"severity", 6}, {"text", QStringLiteral("hello")}}, one, 48, 6, "0668656c6c6f",
         "fd06000030ffbefd00000668656c6c6f46ad",
         [](mavlink_message_t& out) { mavlink_msg_statustext_pack_chan(kSystem, kComponent, kChannel, &out, 6, chars<50>("hello").data(), 0, 0); }},
        {"E10", "SET_MODE", {{"base_mode", 1}, {"custom_mode", 4}}, std::pair<std::uint8_t, std::uint8_t>{7, 154}, 49, 6, "040000000701",
         "fd06000031ffbe0b0000040000000701c2a9",
         [](mavlink_message_t& out) { mavlink_msg_set_mode_pack_chan(kSystem, kComponent, kChannel, &out, 7, 1, 4); }},
        {"E11", "HEARTBEAT", {}, std::nullopt, 50, 1, "", "fd01000032ffbe00000000b924", nullptr},
        {"E12", "TIMESYNC", {{"tc1", QStringLiteral("-9223372036854775808")}, {"ts1", qlonglong(9223372036854775807LL)}}, one, 51, 18,
         "0000000000000080ffffffffffffff7f0101", "fd12000033ffbe6f00000000000000000080ffffffffffffff7f0101a90c",
         [](mavlink_message_t& out) {
             mavlink_msg_timesync_pack_chan(kSystem, kComponent, kChannel, &out, std::numeric_limits<std::int64_t>::min(),
                                            std::numeric_limits<std::int64_t>::max(), 1, 1);
         }},
        {"E13", "DEBUG_VECT", {{"time_usec", qulonglong(18446744073709551615ULL)}}, std::nullopt, 52, 8, "ffffffffffffffff",
         "fd08000034ffbefa0000ffffffffffffffffb906",
         [](mavlink_message_t& out) {
             mavlink_msg_debug_vect_pack_chan(kSystem, kComponent, kChannel, &out, chars<10>("").data(), std::numeric_limits<std::uint64_t>::max(), 0, 0, 0);
         }},
        {"E14", "NAMED_VALUE_FLOAT", {{"name", QStringLiteral("x")}, {"value", inf}}, std::nullopt, 53, 9, "000000000000807f78",
         "fd09000035ffbefb0000000000000000807f78bda7",
         [](mavlink_message_t& out) {
             mavlink_msg_named_value_float_pack_chan(kSystem, kComponent, kChannel, &out, 0, chars<10>("x").data(), std::numeric_limits<float>::infinity());
         }},
    };
}
const QList<EncodeRow>& encodeRows()
{
    static const QList<EncodeRow> rows = firstEncodeRows() + lastEncodeRows();
    return rows;
}
// §10.7.4 F 표 한 줄: 실패하는 입력과 기대한 까닭·필드예요.
struct FaultRow {
    const char* id;
    const char* message;
    QVariantMap input;
    EncodeFault fault;
    const char* field;
};
const QList<FaultRow>& faultRows()
{
    QVariantList many;
    for (int index = 0; index < 181; ++index) many.append(1);
    static const QList<FaultRow> rows{
        {"F1", "COMMAND_LONG", {{"param9", 1}}, EncodeFault::UnknownField, "param9"},
        {"F2", "GIMBAL_MANAGER_SET_PITCHYAW", {{"pitch", QStringLiteral("abc")}}, EncodeFault::NotANumber, "pitch"},
        {"F3", "COMMAND_LONG", {{"command", 1.5}}, EncodeFault::NotInteger, "command"},
        {"F4", "COMMAND_LONG", {{"target_component", 300}}, EncodeFault::OutOfRange, "target_component"},
        {"F5", "STATUSTEXT", {{"text", QString(51, u'a')}}, EncodeFault::TooLong, "text"},
        {"F6", "STATUSTEXT", {{"text", QString(17, QChar(0xAC00))}}, EncodeFault::TooLong, "text"},
        {"F8", "GPS_RTCM_DATA", {{"data", many}}, EncodeFault::TooManyItems, "data"},
        {"F9", "GPS_RTCM_DATA", {{"data", QVariantList{1, 2, 256}}}, EncodeFault::OutOfRange, "data[2]"},
        {"F10", "SYSTEM_TIME", {{"time_unix_usec", 9007199254740994.0}}, EncodeFault::OutOfRange, "time_unix_usec"},
        {"F11", "SYSTEM_TIME", {{"time_unix_usec", QStringLiteral("18446744073709551616")}}, EncodeFault::OutOfRange, "time_unix_usec"},
        {"F12", "SYSTEM_TIME", {{"time_unix_usec", QStringLiteral("-1")}}, EncodeFault::OutOfRange, "time_unix_usec"},
        {"F13", "SYSTEM_TIME", {{"time_unix_usec", QStringLiteral("1.5")}}, EncodeFault::NotInteger, "time_unix_usec"},
        {"F14", "SYSTEM_TIME", {{"time_unix_usec", QStringLiteral("abc")}}, EncodeFault::NotANumber, "time_unix_usec"},
        {"F15", "NAMED_VALUE_FLOAT", {{"value", 1e39}}, EncodeFault::OutOfRange, "value"},
        {"F16", "GPS_RTCM_DATA", {{"data", 5}}, EncodeFault::NotANumber, "data"},
        {"F17", "COMMAND_LONG", {{"confirmation", -1}}, EncodeFault::OutOfRange, "confirmation"},
        {"F18", "COMMAND_LONG", {{"zzz", 1}, {"aaa", 2}}, EncodeFault::UnknownField, "aaa"},
        {"F19", "MEMORY_VECT", {{"value", QVariantList{-128, 127, -129}}}, EncodeFault::OutOfRange, "value[2]"},
        {"F20", "TIMESYNC", {{"tc1", QStringLiteral("-9223372036854775809")}}, EncodeFault::OutOfRange, "tc1"},
        {"F21", "COMMAND_LONG", {{"command", QVariant()}}, EncodeFault::NotANumber, "command"},
        {"F22", "COMMAND_LONG", {{"command", std::numeric_limits<double>::quiet_NaN()}}, EncodeFault::NotInteger, "command"},
        {"F24", "GPS_RTCM_DATA", {{"data", QVariantList{1, 2.5}}}, EncodeFault::NotInteger, "data[1]"},
        {"B2", "STATUSTEXT", {{"text", QString(49, u'a') + QChar(0xE9)}}, EncodeFault::TooLong, "text"},
        {"B4", "DATA16", {{"len", 16}, {"data", counting(17)}}, EncodeFault::TooManyItems, "data"},
        {"B6", "DATA16", {{"len", 16}, {"data", QByteArray(17, '\x01')}}, EncodeFault::TooManyItems, "data"},
    };
    return rows;
}
// §10.7.4 F 표에서 성공하는 두 줄(F7·F23)과 경계 줄 B1·B3·B5: 입력, setTargets, 순번, len, 프레임이에요.
// 경계 줄의 프레임은 같은 순번의 생성 함수(statustext·data16 pack_chan)로 만든 것이에요.
struct AcceptedRow {
    const char* id;
    const char* message;
    QVariantMap input;
    std::optional<std::pair<std::uint8_t, std::uint8_t>> targets;
    std::uint8_t sequence;
    int length;
    const char* frame;
};
const QList<AcceptedRow>& acceptedRows()
{
    static const QList<AcceptedRow> rows{
        {"F7", "STATUSTEXT", {{"text", QString(16, QChar(0xAC00))}}, std::nullopt, 60, 49,
         "fd3100003cffbefd000000eab080eab080eab080eab080eab080eab080eab080eab080eab080eab080eab080eab080eab080eab080eab080eab08089e6"},
        {"F23", "COMMAND_LONG", {{"command", QStringLiteral("176")}}, kOne, 61, 32,
         "fd2000003dffbe4c000000000000000000000000000000000000000000000000000000000000b00001014bdf"},
        {"B1", "STATUSTEXT", {{"text", QString(50, u'a')}}, std::nullopt, 62, 51,
         "fd3300003effbefd0000006161616161616161616161616161616161616161616161616161616161616161616161616161616161616161616161616161fbc4"},
        {"B3", "DATA16", {{"len", 16}, {"data", counting(16)}}, std::nullopt, 63, 18,
         "fd1200003fffbea9000000100102030405060708090a0b0c0d0e0f1048ea"},
        {"B5", "DATA16", {{"len", 16}, {"data", QByteArray::fromHex("f0f1f2f3f4f5f6f7f8f9fafbfcfdfeff")}}, std::nullopt, 64, 18,
         "fd12000040ffbea900000010f0f1f2f3f4f5f6f7f8f9fafbfcfdfeff7bd6"},
    };
    return rows;
}
QByteArray frameBytes(const mavlink_message_t& message)
{
    std::array<std::uint8_t, MAVLINK_MAX_PACKET_LEN> buffer{};
    const auto size = mavlink_msg_to_send_buffer(buffer.data(), &message);
    return QByteArray(reinterpret_cast<const char*>(buffer.data()), size);
}
// 싸기 → (있으면) 대상 → 채널 순번 → 마무리의 한 벌이에요(§10.7.1 보내기).
mavlink_message_t encoded(const char* name, const QVariantMap& input, std::optional<std::pair<std::uint8_t, std::uint8_t>> targets,
                          std::uint8_t sequence, QByteArray* payload = nullptr)
{
    const auto* info = messageInfo(QByteArrayView(name));
    auto packed = kgc::comm::mavlink::encodePayload(*info, input);
    if (!packed) qFatal("Encode failed: %s", name);
    if (targets) kgc::comm::mavlink::setTargets(*info, *packed, targets->first, targets->second);
    if (payload) *payload = QByteArray(reinterpret_cast<const char*>(packed->bytes.data()), info->maxLength);
    mavlink_get_channel_status(kChannel)->current_tx_seq = sequence;
    mavlink_message_t out{};
    kgc::comm::mavlink::finalizeMessage(*info, *packed, kSystem, kComponent, kChannel, out);
    return out;
}
}
class MessageEncodeTest : public QObject {
    Q_OBJECT
private slots:
    void test_T7_encode_data()
    {
        QTest::addColumn<int>("row");
        for (int index = 0; index < encodeRows().size(); ++index) QTest::newRow(encodeRows()[index].id) << index;
    }
    /** T7(0.8.1 싸기): 표 §10.7.4 E1~E14 — 모두 0에서 받은 필드만 쓴 페이로드(빠진 필드·확장은 0), 있는 대상 칸만 채움,
     *  끝의 0을 자른 len과 채널 순번·CRC가 든 프레임이 표 그대로이고, 같은 순번의 생성 함수 프레임과 바이트까지 같아요(E11 빼고). */
    void test_T7_encode()
    {
        QFETCH(int, row);
        const auto& expected = encodeRows()[row];
        const auto* info = messageInfo(QByteArrayView(expected.message));
        QVERIFY(info);
        QByteArray payload;
        const auto out = encoded(expected.message, expected.input, expected.targets, expected.sequence, &payload);
        auto wanted = QByteArray::fromHex(expected.payload);
        wanted.append(QByteArray(info->maxLength - wanted.size(), '\0'));
        QCOMPARE(payload.toHex(), wanted.toHex());
        QCOMPARE(int(out.len), expected.length);
        QCOMPARE(frameBytes(out).toHex(), QByteArray(expected.frame));
        if (!expected.generated) return;
        mavlink_get_channel_status(kChannel)->current_tx_seq = expected.sequence;
        mavlink_message_t generated{};
        expected.generated(generated);
        QCOMPARE(frameBytes(out).toHex(), frameBytes(generated).toHex());
    }
    void test_T7_encode_faults_data()
    {
        QTest::addColumn<int>("row");
        for (int index = 0; index < faultRows().size(); ++index) QTest::newRow(faultRows()[index].id) << index;
    }
    /** T7(0.8.1 싸기 오류 여섯): 표 §10.7.4 F — 열쇠의 사전 순 첫 실패를 까닭과 필드 이름(배열 칸이면 "이름[칸]")으로 돌려줘요.
     *  모르는 필드, 수가 아님(빈 값·글·배열 자리의 수), 정수 칸의 소수·NaN, 형 범위·2^53·FLT_MAX 넘음, char 배열보다 긴 UTF-8, 칸보다 많은 배열이에요.
     *  경계 줄 B2·B4·B6: 칸 수보다 1 많으면 실패해요 — char[50]에 51바이트(글자는 50개), uint8[16]에 17개 목록과 17바이트 바이트 배열이에요. */
    void test_T7_encode_faults()
    {
        QFETCH(int, row);
        const auto& expected = faultRows()[row];
        const auto* info = messageInfo(QByteArrayView(expected.message));
        QVERIFY(info);
        const auto result = kgc::comm::mavlink::encodePayload(*info, expected.input);
        QVERIFY(!result);
        QCOMPARE(int(result.error().fault), int(expected.fault));
        QCOMPARE(result.error().field, QByteArray(expected.field));
    }
    void test_T7_encode_accepted_data()
    {
        QTest::addColumn<int>("row");
        for (int index = 0; index < acceptedRows().size(); ++index) QTest::newRow(acceptedRows()[index].id) << index;
    }
    /** T7(0.8.1 싸기) 표 §10.7.4 F7·F23: 48바이트 UTF-8 글은 50칸에 들어가고, 숫자 글 "176"은 정수 칸에 받아들여
     *  실패 없이 표의 len과 프레임이 돼요.
     *  경계 줄 B1·B3·B5: 칸 수와 꼭 같은 길이는 받아들여요 — char[50]에 50바이트(끝 NUL 없이 50칸이 다 글), uint8[16]에 16개 목록과
     *  16바이트 바이트 배열이에요. */
    void test_T7_encode_accepted()
    {
        QFETCH(int, row);
        const auto& expected = acceptedRows()[row];
        const auto* info = messageInfo(QByteArrayView(expected.message));
        QVERIFY(info);
        QVERIFY(kgc::comm::mavlink::encodePayload(*info, expected.input));
        const auto out = encoded(expected.message, expected.input, expected.targets, expected.sequence);
        QCOMPARE(int(out.len), expected.length);
        QCOMPARE(frameBytes(out).toHex(), QByteArray(expected.frame));
    }
};
QTEST_APPLESS_MAIN(MessageEncodeTest)
#include "test_T7_message_codec_encode.moc"
