// [0.8.0 T7] specs/features/0.8.0-addon-code.md
#include <kgc/comm/mavlink/MavlinkParser.h>
#include <kgc/comm/mavlink/MessageCodec.h>
#include <QRegularExpression>
#include <QtTest>
#include <cmath>
#include <cstring>
#include <limits>
using kgc::comm::mavlink::FieldInfo;
using kgc::comm::mavlink::FieldType;
using kgc::comm::mavlink::MessageInfo;
using kgc::comm::mavlink::messageInfo;
namespace {
// §10.7.2의 열여덟 메시지: 이름, id, min, max, crcExtra, target_system 자리, target_component 자리, 필드(XML 차례).
struct InfoRow {
    const char* name;
    std::uint32_t id;
    int minLength;
    int maxLength;
    int crcExtra;
    int targetSystem;
    int targetComponent;
    const char* fields;
};
const InfoRow kInfoRows[] = {
    {"HEARTBEAT", 0, 9, 9, 50, -1, -1,
     "type Uint8@4, autopilot Uint8@5, base_mode Uint8@6, custom_mode Uint32@0, system_status Uint8@7, mavlink_version Uint8@8"},
    {"SYS_STATUS", 1, 31, 43, 124, -1, -1,
     "onboard_control_sensors_present Uint32@0, onboard_control_sensors_enabled Uint32@4, onboard_control_sensors_health Uint32@8, load Uint16@12, voltage_battery Uint16@14, current_battery Int16@16, battery_remaining Int8@30, drop_rate_comm Uint16@18, errors_comm Uint16@20, errors_count1 Uint16@22, errors_count2 Uint16@24, errors_count3 Uint16@26, errors_count4 Uint16@28, onboard_control_sensors_present_extended Uint32@31*, onboard_control_sensors_enabled_extended Uint32@35*, onboard_control_sensors_health_extended Uint32@39*"},
    {"STATUSTEXT", 253, 51, 54, 83, -1, -1,
     "severity Uint8@0, text Char[50]@1, id Uint16@51*, chunk_seq Uint8@53*"},
    {"GPS_RTCM_DATA", 233, 182, 182, 35, -1, -1,
     "flags Uint8@0, len Uint8@1, data Uint8[180]@2"},
    {"GIMBAL_DEVICE_ATTITUDE_STATUS", 285, 40, 49, 137, 38, 39,
     "target_system Uint8@38, target_component Uint8@39, time_boot_ms Uint32@0, flags Uint16@36, q Float[4]@4, angular_velocity_x Float@20, angular_velocity_y Float@24, angular_velocity_z Float@28, failure_flags Uint32@32, delta_yaw Float@40*, delta_yaw_velocity Float@44*, gimbal_device_id Uint8@48*"},
    {"SYSTEM_TIME", 2, 12, 12, 137, -1, -1,
     "time_unix_usec Uint64@0, time_boot_ms Uint32@8"},
    {"TIMESYNC", 111, 16, 18, 34, 16, 17,
     "tc1 Int64@0, ts1 Int64@8, target_system Uint8@16*, target_component Uint8@17*"},
    {"DEBUG_FLOAT_ARRAY", 350, 20, 252, 232, -1, -1,
     "time_usec Uint64@0, name Char[10]@10, array_id Uint16@8, data Float[58]@20*"},
    {"WHEEL_DISTANCE", 9000, 137, 137, 113, -1, -1,
     "time_usec Uint64@0, count Uint8@136, distance Double[16]@8"},
    {"VFR_HUD", 74, 20, 20, 20, -1, -1,
     "airspeed Float@0, groundspeed Float@4, heading Int16@16, throttle Uint16@18, alt Float@8, climb Float@12"},
    {"MEMORY_VECT", 249, 36, 36, 204, -1, -1,
     "address Uint16@0, ver Uint8@2, type Uint8@3, value Int8[32]@4"},
    {"COMMAND_LONG", 76, 33, 33, 152, 30, 31,
     "target_system Uint8@30, target_component Uint8@31, command Uint16@28, confirmation Uint8@32, param1 Float@0, param2 Float@4, param3 Float@8, param4 Float@12, param5 Float@16, param6 Float@20, param7 Float@24"},
    {"GIMBAL_MANAGER_SET_PITCHYAW", 287, 23, 23, 1, 20, 21,
     "target_system Uint8@20, target_component Uint8@21, flags Uint32@0, gimbal_device_id Uint8@22, pitch Float@4, yaw Float@8, pitch_rate Float@12, yaw_rate Float@16"},
    {"PLAY_TUNE", 258, 32, 232, 187, 0, 1,
     "target_system Uint8@0, target_component Uint8@1, tune Char[30]@2, tune2 Char[200]@32*"},
    {"NAMED_VALUE_FLOAT", 251, 18, 18, 170, -1, -1,
     "time_boot_ms Uint32@0, name Char[10]@8, value Float@4"},
    {"TUNNEL", 385, 133, 133, 147, 2, 3,
     "target_system Uint8@2, target_component Uint8@3, payload_type Uint16@0, payload_length Uint8@4, payload Uint8[128]@5"},
    {"DEBUG_VECT", 250, 30, 30, 49, -1, -1,
     "name Char[10]@20, time_usec Uint64@0, x Float@8, y Float@12, z Float@16"},
    {"SET_MODE", 11, 6, 6, 89, 4, -1,
     "target_system Uint8@4, base_mode Uint8@5, custom_mode Uint32@0"},
};
// §10.7.3의 받은 프레임과 기대 값(XML 차례, "이름 = 형 값").
struct DecodeRow {
    const char* name;
    const char* message;
    int sysid;
    int compid;
    int length;
    const char* frame;
    const char* values;
};
const DecodeRow kDecodeRows[] = {
    {"D1", "HEARTBEAT", 1, 1, 9,
     "fd090000070101000000040000000203d104035631",
     "type = uint 2; autopilot = uint 3; base_mode = uint 209; custom_mode = uint 4; system_status = uint 4; mavlink_version = uint 3"},
    {"D2", "SYS_STATUS", 1, 1, 36,
     "fd240000080101010000010000000300000002000000f4013831ffff000000000000000000000000ff01000000011d85",
     "onboard_control_sensors_present = uint 1; onboard_control_sensors_enabled = uint 3; onboard_control_sensors_health = uint 2; load = uint 500; voltage_battery = uint 12600; current_battery = int -1; battery_remaining = int -1; drop_rate_comm = uint 0; errors_comm = uint 0; errors_count1 = uint 0; errors_count2 = uint 0; errors_count3 = uint 0; errors_count4 = uint 0; onboard_control_sensors_present_extended = uint 1; onboard_control_sensors_enabled_extended = uint 1; onboard_control_sensors_health_extended = uint 0"},
    {"D3", "SYS_STATUS", 1, 1, 31,
     "fd1f0000090101010000210000002100000021000000e600182efa05000000000000000000000000577864",
     "onboard_control_sensors_present = uint 33; onboard_control_sensors_enabled = uint 33; onboard_control_sensors_health = uint 33; load = uint 230; voltage_battery = uint 11800; current_battery = int 1530; battery_remaining = int 87; drop_rate_comm = uint 0; errors_comm = uint 0; errors_count1 = uint 0; errors_count2 = uint 0; errors_count3 = uint 0; errors_count4 = uint 0; onboard_control_sensors_present_extended = uint 0; onboard_control_sensors_enabled_extended = uint 0; onboard_control_sensors_health_extended = uint 0"},
    {"D4", "STATUSTEXT", 1, 1, 14,
     "fd0e00000a0101fd00000450726541726d3a2048656c6c6f0169",
     "severity = uint 4; text = QString \"PreArm: Hello\"; id = uint 0; chunk_seq = uint 0"},
    {"D5", "STATUSTEXT", 1, 1, 54,
     "fd3600000b0101fd0000064142434445464748494a4b4c4d4e4f505152535455565758595a4142434445464748494a4b4c4d4e4f505152535455565758070002ba5b",
     "severity = uint 6; text = QString \"ABCDEFGHIJKLMNOPQRSTUVWXYZABCDEFGHIJKLMNOPQRSTUVWX\"; id = uint 7; chunk_seq = uint 2"},
    {"D6", "STATUSTEXT", 1, 1, 10,
     "fd0a00000c0101fd000005eab8b0ecb2b4204f4b5268",
     "severity = uint 5; text = QString \"기체 OK\"; id = uint 0; chunk_seq = uint 0"},
    {"D7", "GPS_RTCM_DATA", 1, 1, 12,
     "fd0c00000d0101e90000010ad300133ed000038a5c01a05c",
     "flags = uint 1; len = uint 10; data = QVariantList[180] of uint: [211, 0, 19, 62, 208, 0, 3, 138, 92, 1, then 0 ×170]"},
    {"D8", "GIMBAL_DEVICE_ATTITUDE_STATUS", 1, 154, 49,
     "fd3100000e019a1d010040e201000000803f0000000000000000000000000000c07f0000003f000080be000000000c00ffbe00004841000040c001eccd",
     "target_system = uint 255; target_component = uint 190; time_boot_ms = uint 123456; flags = uint 12; q = QVariantList[4] of float: [1, then 0 ×3]; angular_velocity_x = float NaN; angular_velocity_y = float 0.5; angular_velocity_z = float -0.25; failure_flags = uint 0; delta_yaw = float 12.5; delta_yaw_velocity = float -3; gimbal_device_id = uint 1"},
    {"D9", "GIMBAL_DEVICE_ATTITUDE_STATUS", 1, 154, 8,
     "fd0800000f019a1d0100e80300000000803fac85",
     "target_system = uint 0; target_component = uint 0; time_boot_ms = uint 1000; flags = uint 0; q = QVariantList[4] of float: [1, then 0 ×3]; angular_velocity_x = float 0; angular_velocity_y = float 0; angular_velocity_z = float 0; failure_flags = uint 0; delta_yaw = float 0; delta_yaw_velocity = float 0; gimbal_device_id = uint 0"},
    {"D10", "SYSTEM_TIME", 1, 1, 10,
     "fd0a00001001010200004062599907450600e803c33b",
     "time_unix_usec = qulonglong 1764748800123456; time_boot_ms = uint 1000"},
    {"D11", "TIMESYNC", 1, 1, 18,
     "fd1200001101016f000035fb048ee0feffff0100000000002000ffbe0ce8",
     "tc1 = qlonglong -1234567890123; ts1 = qlonglong 9007199254740993; target_system = uint 255; target_component = uint 190"},
    {"D12", "DEBUG_FLOAT_ARRAY", 1, 1, 32,
     "fd2000001201015e0100404b4c00000000000300766962004431320044310000003f0000a0bf000040406902",
     "time_usec = qulonglong 5000000; name = QString \"vib\"; array_id = uint 3; data = QVariantList[58] of float: [0.5, -1.25, 3, then 0 ×55]"},
    {"D13", "WHEEL_DISTANCE", 1, 1, 137,
     "fd8900001301012823002a00000000000000000000000000f83f00000000000002c059f3f8c21f6ea501756b7e54346f9d4100000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000004e682",
     "time_usec = qulonglong 42; count = uint 4; distance = QVariantList[16] of double: [1.5, -2.25, 1e-300, 123456789.12345679, then 0 ×12]"},
    {"D14", "VFR_HUD", 1, 1, 19,
     "fd1300001401014a000000004841000034410000f441000040bf0e01379045",
     "airspeed = float 12.5; groundspeed = float 11.25; heading = int 270; throttle = uint 55; alt = float 30.5; climb = float -0.75"},
    {"D15", "MEMORY_VECT", 1, 1, 9,
     "fd090000150101f9000034120100807fff0005f91a",
     "address = uint 4660; ver = uint 1; type = uint 0; value = QVariantList[32] of int: [-128, 127, -1, 0, 5, then 0 ×27]"},
};
FieldType typeNamed(const QString& name)
{
    static const QStringList names{"Char", "Uint8", "Int8", "Uint16", "Int16", "Uint32", "Int32", "Uint64", "Int64",
                                   "Float", "Double"};
    return static_cast<FieldType>(names.indexOf(name));
}
// "이름 형[길이]@자리" 꼴을 읽어요. 끝의 *는 확장 필드예요.
QList<FieldInfo> fieldsOf(const char* text)
{
    static const QRegularExpression pattern(R"(^(\w+) ([A-Za-z]+\d*)(?:\[(\d+)\])?@(\d+)(\*?)$)");
    QList<FieldInfo> fields;
    for (const auto& item : QString::fromUtf8(text).split(QStringLiteral(", "))) {
        const auto match = pattern.match(item);
        if (!match.hasMatch()) qFatal("Bad field row: %s", qPrintable(item));
        FieldInfo field;
        field.name = match.captured(1).toUtf8();
        field.type = typeNamed(match.captured(2));
        field.arrayLength = match.captured(3).toInt();
        field.wireOffset = match.captured(4).toInt();
        field.extension = !match.captured(5).isEmpty();
        fields.append(field);
    }
    return fields;
}
QVariant scalarOf(const QString& type, const QString& text)
{
    if (type == u"uint") return text.toUInt();
    if (type == u"int") return text.toInt();
    if (type == u"qulonglong") return text.toULongLong();
    if (type == u"qlonglong") return text.toLongLong();
    if (type == u"float") return text == u"NaN" ? std::numeric_limits<float>::quiet_NaN() : text.toFloat();
    if (type == u"double") return text.toDouble();
    qFatal("Bad value type: %s", qPrintable(type));
}
// 'QString "…"', 'QVariantList[N] of 형: [값, …, then 0 ×k]', '형 값' 셋 가운데 하나를 읽어요.
QVariant expectedOf(const QString& text)
{
    if (text.startsWith(u"QString \"")) return text.mid(9, text.size() - 10);
    static const QRegularExpression list(R"(^QVariantList\[(\d+)\] of (\w+): \[(.*)\]$)");
    const auto match = list.match(text);
    if (!match.hasMatch()) return scalarOf(text.section(u' ', 0, 0), text.section(u' ', 1));
    QVariantList items;
    for (const auto& item : match.captured(3).split(QStringLiteral(", "))) {
        if (item.startsWith(u"then 0 ")) {
            const int count = item.section(QChar(0x00D7), 1).toInt();
            for (int index = 0; index < count; ++index) items.append(scalarOf(match.captured(2), QStringLiteral("0")));
        } else {
            items.append(scalarOf(match.captured(2), item));
        }
    }
    if (items.size() != match.captured(1).toInt()) qFatal("Bad list length: %s", qPrintable(text));
    return items;
}
QVariantMap expectedMap(const char* text)
{
    QVariantMap values;
    for (const auto& item : QString::fromUtf8(text).split(QStringLiteral("; ")))
        values.insert(item.section(QStringLiteral(" = "), 0, 0), expectedOf(item.section(QStringLiteral(" = "), 1)));
    return values;
}
// float·double은 같은 비트(NaN은 둘 다 NaN), 정수는 같은 형과 값, 글은 같은 글, 목록은 길이와 칸마다 같아야 해요.
bool sameValue(const QVariant& actual, const QVariant& expected)
{
    if (actual.typeId() != expected.typeId()) return false;
    switch (actual.typeId()) {
    case QMetaType::Float: {
        const float a = actual.toFloat();
        const float e = expected.toFloat();
        return (std::isnan(a) && std::isnan(e)) || std::memcmp(&a, &e, sizeof a) == 0;
    }
    case QMetaType::Double: {
        const double a = actual.toDouble();
        const double e = expected.toDouble();
        return (std::isnan(a) && std::isnan(e)) || std::memcmp(&a, &e, sizeof a) == 0;
    }
    case QMetaType::QVariantList: {
        const auto a = actual.toList();
        const auto e = expected.toList();
        if (a.size() != e.size()) return false;
        for (qsizetype index = 0; index < a.size(); ++index)
            if (!sameValue(a[index], e[index])) return false;
        return true;
    }
    default:
        return actual == expected;
    }
}
}
class MessageCodecTest : public QObject {
    Q_OBJECT
private slots:
    /** T7: 메시지 정보 표는 ardupilotmega 고정 방언의 326개 메시지를 담고(필드 2497, 한 메시지 최대 27, 확장 190, 숫자 배열 191,
     *  char 배열 73, 배열 아닌 char 0, double 1, target_system 102·target_component 95, 가장 큰 id 52001), 모든 정보가 번호와
     *  이름으로 같은 자리를 찾아요. */
    void test_T7_table_counts()
    {
        int messages = 0, fields = 0, widest = 0, extensions = 0, numberArrays = 0, charArrays = 0, plainChars = 0;
        int doubles = 0, targetSystems = 0, targetComponents = 0;
        std::uint32_t largest = 0;
        for (std::uint32_t id = 0; id <= 65535; ++id) {
            const auto* info = messageInfo(id);
            if (!info) continue;
            ++messages;
            largest = id;
            fields += info->fields.size();
            widest = std::max(widest, int(info->fields.size()));
            targetSystems += info->targetSystemOffset >= 0;
            targetComponents += info->targetComponentOffset >= 0;
            for (const auto& field : info->fields) {
                extensions += field.extension;
                numberArrays += field.arrayLength > 0 && field.type != FieldType::Char;
                charArrays += field.arrayLength > 0 && field.type == FieldType::Char;
                plainChars += field.arrayLength == 0 && field.type == FieldType::Char;
                doubles += field.type == FieldType::Double;
            }
            QCOMPARE(info->id, id);
            QCOMPARE(messageInfo(info->id), info);
            QCOMPARE(messageInfo(QByteArrayView(info->name)), info);
        }
        QCOMPARE(messages, 326);
        QCOMPARE(fields, 2497);
        QCOMPARE(widest, 27);
        QCOMPARE(extensions, 190);
        QCOMPARE(numberArrays, 191);
        QCOMPARE(charArrays, 73);
        QCOMPARE(plainChars, 0);
        QCOMPARE(doubles, 1);
        QCOMPARE(targetSystems, 102);
        QCOMPARE(targetComponents, 95);
        QCOMPARE(largest, std::uint32_t(52001));
    }
    /** T7: 이름은 대문자로 정확히 같을 때만 찾고, 방언에 없는 번호와 이름은 nullptr예요. */
    void test_T7_table_lookup()
    {
        QCOMPARE(messageInfo(QByteArrayView("heartbeat")), nullptr);
        QVERIFY(messageInfo(QByteArrayView("HEARTBEAT")));
        QCOMPARE(messageInfo(QByteArrayView("HEARTBEAT"))->id, std::uint32_t(0));
        QCOMPARE(messageInfo(9999u), nullptr);
        QVERIFY(messageInfo(0u));
        QCOMPARE(messageInfo(0u)->name, QByteArray("HEARTBEAT"));
        QCOMPARE(messageInfo(QByteArrayView("NO_SUCH_MESSAGE")), nullptr);
    }
    void test_T7_table_rows_data()
    {
        QTest::addColumn<int>("row");
        for (int index = 0; index < int(std::size(kInfoRows)); ++index) QTest::newRow(kInfoRows[index].name) << index;
    }
    /** T7: 열여덟 메시지의 정보(id·길이·CRC 덧값·대상 자리, 필드의 이름·형·배열 길이·자리·확장 여부, XML 차례)가 표 §10.7.2 그대로예요. */
    void test_T7_table_rows()
    {
        QFETCH(int, row);
        const auto& expected = kInfoRows[row];
        const auto* info = messageInfo(QByteArrayView(expected.name));
        QVERIFY(info);
        QCOMPARE(info->id, expected.id);
        QCOMPARE(info->minLength, expected.minLength);
        QCOMPARE(info->maxLength, expected.maxLength);
        QCOMPARE(int(info->crcExtra), expected.crcExtra);
        QCOMPARE(info->targetSystemOffset, expected.targetSystem);
        QCOMPARE(info->targetComponentOffset, expected.targetComponent);
        const auto fields = fieldsOf(expected.fields);
        QCOMPARE(info->fields.size(), fields.size());
        for (qsizetype index = 0; index < fields.size(); ++index) {
            QCOMPARE(info->fields[index].name, fields[index].name);
            QCOMPARE(info->fields[index].type, fields[index].type);
            QCOMPARE(info->fields[index].arrayLength, fields[index].arrayLength);
            QCOMPARE(info->fields[index].wireOffset, fields[index].wireOffset);
            QCOMPARE(info->fields[index].extension, fields[index].extension);
        }
    }
    void test_T7_decode_data()
    {
        QTest::addColumn<int>("row");
        for (int index = 0; index < int(std::size(kDecodeRows)); ++index) QTest::newRow(kDecodeRows[index].name) << index;
    }
    /** T7: 받은 프레임을 파서에 넣어 나온 메시지를 풀면 모든 필드(확장 포함)가 표 §10.7.3의 형과 값이에요 — 잘린 끝과 없는 확장은 0,
     *  8~32비트 정수는 uint·int, 64비트는 qulonglong·qlonglong, char 배열은 첫 NUL 앞까지의 UTF-8 글, 숫자 배열은 칸 수만큼의 목록,
     *  NaN은 그대로예요. */
    void test_T7_decode()
    {
        QFETCH(int, row);
        const auto& expected = kDecodeRows[row];
        const auto bytes = QByteArray::fromHex(expected.frame);
        kgc::comm::mavlink::MavlinkParser parser;
        mavlink_message_t message{};
        bool isV1 = false;
        bool complete = false;
        for (qsizetype index = 0; index < bytes.size(); ++index)
            complete = parser.parse(static_cast<std::uint8_t>(bytes[index]), message, isV1);
        QVERIFY(complete);
        QCOMPARE(int(message.sysid), expected.sysid);
        QCOMPARE(int(message.compid), expected.compid);
        QCOMPARE(int(message.len), expected.length);
        const auto* info = messageInfo(QByteArrayView(expected.message));
        QVERIFY(info);
        QCOMPARE(std::uint32_t(message.msgid), info->id);
        const auto decoded = kgc::comm::mavlink::decodeMessage(*info, message);
        const auto values = expectedMap(expected.values);
        QCOMPARE(decoded.size(), info->fields.size());
        QCOMPARE(values.size(), info->fields.size());
        for (const auto& field : info->fields) {
            const auto key = QString::fromLatin1(field.name);
            QVERIFY2(decoded.contains(key) && values.contains(key), qPrintable(key));
            QVERIFY2(sameValue(decoded.value(key), values.value(key)), qPrintable(key));
        }
    }
};
QTEST_APPLESS_MAIN(MessageCodecTest)
#include "test_T7_message_codec.moc"
