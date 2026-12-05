// [0.8.0 2.6] specs/features/0.8.0-addon-code.md
#include <kgc/comm/mavlink/MessageCodec.h>
#include <QRegularExpression>
#include <QString>
#include <QtEndian>
#include <algorithm>
#include <array>
#include <bit>
#include <cmath>
#include <cstring>
#include <limits>
namespace kgc::comm::mavlink {
namespace {
// 페이로드의 필드 하나를 앱이 넘기는 값의 형으로 읽어요. 선 위의 값은 리틀 엔디언이에요.
class FieldReader {
public:
    static QVariant value(const FieldInfo& field, const std::uint8_t* payload)
    {
        const auto* at = payload + field.wireOffset;
        if (field.arrayLength == 0) return scalar(field.type, at);
        if (field.type == FieldType::Char) {
            const auto* text = reinterpret_cast<const char*>(at);
            return QString::fromUtf8(text, static_cast<qsizetype>(qstrnlen(text, static_cast<size_t>(field.arrayLength))));
        }
        QVariantList items;
        items.reserve(field.arrayLength);
        for (int index = 0; index < field.arrayLength; ++index) items.append(scalar(field.type, at + index * bytes(field.type)));
        return items;
    }
    // 선 위 형 하나의 바이트 수예요. 쓰기 쪽도 같은 표를 써요.
    static int bytes(FieldType type)
    {
        switch (type) {
        case FieldType::Uint16: case FieldType::Int16: return 2;
        case FieldType::Uint32: case FieldType::Int32: case FieldType::Float: return 4;
        case FieldType::Uint64: case FieldType::Int64: case FieldType::Double: return 8;
        default: return 1;
        }
    }
private:
    static QVariant scalar(FieldType type, const std::uint8_t* at)
    {
        switch (type) {
        case FieldType::Char: return int(*at);
        case FieldType::Uint8: return uint(*at);
        case FieldType::Int8: return int(static_cast<std::int8_t>(*at));
        case FieldType::Uint16: return uint(qFromLittleEndian<quint16>(at));
        case FieldType::Int16: return int(qFromLittleEndian<qint16>(at));
        case FieldType::Uint32: return uint(qFromLittleEndian<quint32>(at));
        case FieldType::Int32: return int(qFromLittleEndian<qint32>(at));
        case FieldType::Uint64: return qulonglong(qFromLittleEndian<quint64>(at));
        case FieldType::Int64: return qlonglong(qFromLittleEndian<qint64>(at));
        case FieldType::Float: return std::bit_cast<float>(qFromLittleEndian<quint32>(at));
        case FieldType::Double: return std::bit_cast<double>(qFromLittleEndian<quint64>(at));
        }
        return {};
    }
};
// 앱이 넘긴 값 하나를 필드의 선 위 형으로 써요. 실패는 그 필드 이름(배열 칸이면 "이름[칸]")과 함께 돌려줘요.
class FieldWriter {
public:
    using Written = std::expected<void, EncodeFailure>;
    static Written field(const FieldInfo& field, const QVariant& value, std::uint8_t* payload)
    {
        auto* at = payload + field.wireOffset;
        if (field.arrayLength == 0) return scalar(field.type, value, at, field.name);
        if (field.type == FieldType::Char) return text(field, value, at);
        return array(field, value, at);
    }
private:
    static Written fail(EncodeFault fault, const QByteArray& name) { return std::unexpected(EncodeFailure{fault, name}); }
    // 선 위 값은 리틀 엔디언이에요. 부호 있는 수도 2의 보수 아래 바이트를 그대로 써요.
    static void store(std::uint64_t bits, int size, std::uint8_t* at)
    {
        for (int index = 0; index < size; ++index) at[index] = static_cast<std::uint8_t>(bits >> (8 * index));
    }
    template<class T> static std::pair<double, double> span()
    {
        return {static_cast<double>(std::numeric_limits<T>::lowest()), static_cast<double>(std::numeric_limits<T>::max())};
    }
    // 배열 아닌 char는 풀 때처럼 0~255로 봐요(이 방언에는 없어요).
    static std::pair<double, double> spanOf(FieldType type)
    {
        switch (type) {
        case FieldType::Int8: return span<std::int8_t>();
        case FieldType::Uint16: return span<std::uint16_t>();
        case FieldType::Int16: return span<std::int16_t>();
        case FieldType::Uint32: return span<std::uint32_t>();
        case FieldType::Int32: return span<std::int32_t>();
        default: return span<std::uint8_t>();
        }
    }
    static Written text(const FieldInfo& field, const QVariant& value, std::uint8_t* at)
    {
        const auto utf8 = value.toString().toUtf8();
        if (utf8.size() > field.arrayLength) return fail(EncodeFault::TooLong, field.name);
        std::memcpy(at, utf8.constData(), static_cast<std::size_t>(utf8.size()));
        return {};
    }
    static Written array(const FieldInfo& field, const QVariant& value, std::uint8_t* at)
    {
        // JS의 ArrayBuffer는 QByteArray로 와요. 바이트 배열 칸에만 받아요.
        if (field.type == FieldType::Uint8 && value.typeId() == QMetaType::QByteArray) {
            const auto raw = value.toByteArray();
            if (raw.size() > field.arrayLength) return fail(EncodeFault::TooManyItems, field.name);
            std::memcpy(at, raw.constData(), static_cast<std::size_t>(raw.size()));
            return {};
        }
        if (value.typeId() != QMetaType::QVariantList) return fail(EncodeFault::NotANumber, field.name);
        const auto items = value.toList();
        if (items.size() > field.arrayLength) return fail(EncodeFault::TooManyItems, field.name);
        for (qsizetype index = 0; index < items.size(); ++index) {
            const auto name = field.name + '[' + QByteArray::number(index) + ']';
            auto written = scalar(field.type, items[index], at + index * FieldReader::bytes(field.type), name);
            if (!written) return written;
        }
        return {};
    }
    static Written scalar(FieldType type, const QVariant& value, std::uint8_t* at, const QByteArray& name)
    {
        if (type == FieldType::Uint64 || type == FieldType::Int64) return wide(type == FieldType::Uint64, value, at, name);
        bool ok = false;
        const double number = value.toDouble(&ok);
        if (!ok) return fail(EncodeFault::NotANumber, name);
        if (type == FieldType::Double) {
            store(std::bit_cast<std::uint64_t>(number), FieldReader::bytes(type), at);
            return {};
        }
        if (type == FieldType::Float) {
            if (std::isfinite(number) && std::abs(number) > std::numeric_limits<float>::max())
                return fail(EncodeFault::OutOfRange, name);
            store(std::bit_cast<std::uint32_t>(static_cast<float>(number)), FieldReader::bytes(type), at);
            return {};
        }
        if (!std::isfinite(number) || std::trunc(number) != number) return fail(EncodeFault::NotInteger, name);
        const auto [low, high] = spanOf(type);
        if (number < low || number > high) return fail(EncodeFault::OutOfRange, name);
        store(static_cast<std::uint64_t>(static_cast<std::int64_t>(number)), FieldReader::bytes(type), at);
        return {};
    }
    // 64비트 정수는 정수 형과 10진 글이면 정확히 읽고, 그 밖의 수는 JS 수가 정확한 2^53까지만 받아요.
    static Written wide(bool unsignedField, const QVariant& value, std::uint8_t* at, const QByteArray& name)
    {
        constexpr auto signedMax = static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max());
        const auto id = value.typeId();
        if (id == QMetaType::Int || id == QMetaType::LongLong) {
            const auto number = value.toLongLong();
            if (unsignedField && number < 0) return fail(EncodeFault::OutOfRange, name);
            store(static_cast<std::uint64_t>(number), FieldReader::bytes(FieldType::Int64), at);
            return {};
        }
        if (id == QMetaType::UInt || id == QMetaType::ULongLong) {
            const auto number = value.toULongLong();
            if (!unsignedField && number > signedMax) return fail(EncodeFault::OutOfRange, name);
            store(number, FieldReader::bytes(FieldType::Uint64), at);
            return {};
        }
        if (id == QMetaType::QString) {
            static const QRegularExpression decimal(QStringLiteral("^-?[0-9]+$"));
            const auto text = value.toString();
            if (decimal.match(text).hasMatch()) return wideText(unsignedField, text, at, name);
        }
        bool ok = false;
        const double number = value.toDouble(&ok);
        if (!ok) return fail(EncodeFault::NotANumber, name);
        if (!std::isfinite(number) || std::trunc(number) != number) return fail(EncodeFault::NotInteger, name);
        if (std::abs(number) > std::ldexp(1.0, std::numeric_limits<double>::digits) || (unsignedField && number < 0))
            return fail(EncodeFault::OutOfRange, name);
        store(static_cast<std::uint64_t>(static_cast<std::int64_t>(number)), FieldReader::bytes(FieldType::Int64), at);
        return {};
    }
    static Written wideText(bool unsignedField, const QString& text, std::uint8_t* at, const QByteArray& name)
    {
        bool ok = false;
        if (unsignedField) {
            // 부호 없는 칸에 '-'가 있으면 "-0"이어도 범위 밖으로 봐요.
            const auto number = text.toULongLong(&ok);
            if (!ok || text.startsWith(u'-')) return fail(EncodeFault::OutOfRange, name);
            store(number, FieldReader::bytes(FieldType::Uint64), at);
            return {};
        }
        const auto number = text.toLongLong(&ok);
        if (!ok) return fail(EncodeFault::OutOfRange, name);
        store(static_cast<std::uint64_t>(number), FieldReader::bytes(FieldType::Int64), at);
        return {};
    }
};
}
QVariantMap decodeMessage(const MessageInfo& info, const mavlink_message_t& message)
{
    // 보낼 때 잘라 낸 끝의 0과 없는 확장 필드가 0으로 읽히도록, 0으로 채운 페이로드에 받은 길이만큼만 옮겨요.
    std::array<std::uint8_t, MAVLINK_MAX_PAYLOAD_LEN> payload{};
    std::memcpy(payload.data(), _MAV_PAYLOAD(&message), std::min<std::size_t>(message.len, payload.size()));
    QVariantMap values;
    for (const auto& field : info.fields) values.insert(QString::fromLatin1(field.name), FieldReader::value(field, payload.data()));
    return values;
}
std::expected<Payload, EncodeFailure> encodePayload(const MessageInfo& info, const QVariantMap& fields)
{
    Payload payload;
    // QVariantMap은 열쇠의 사전 순이라 실패가 늘 같은 필드에서 나와요.
    for (auto item = fields.cbegin(); item != fields.cend(); ++item) {
        const auto name = item.key().toUtf8();
        const auto found = std::find_if(info.fields.cbegin(), info.fields.cend(),
                                        [&name](const FieldInfo& field) { return field.name == name; });
        if (found == info.fields.cend()) return std::unexpected(EncodeFailure{EncodeFault::UnknownField, name});
        if (auto written = FieldWriter::field(*found, item.value(), payload.bytes.data()); !written)
            return std::unexpected(written.error());
    }
    return payload;
}
void setTargets(const MessageInfo& info, Payload& payload, std::uint8_t system, std::uint8_t component)
{
    if (info.targetSystemOffset >= 0) payload.bytes[static_cast<std::size_t>(info.targetSystemOffset)] = system;
    if (info.targetComponentOffset >= 0) payload.bytes[static_cast<std::size_t>(info.targetComponentOffset)] = component;
}
void finalizeMessage(const MessageInfo& info, const Payload& payload, std::uint8_t sourceSystem,
                     std::uint8_t sourceComponent, std::uint8_t channel, mavlink_message_t& out)
{
    out = mavlink_message_t{};
    std::memcpy(_MAV_PAYLOAD_NON_CONST(&out), payload.bytes.data(), static_cast<std::size_t>(info.maxLength));
    out.msgid = info.id;
    // 생성 함수와 같은 길로 끝의 0을 자르고 그 채널의 순번과 CRC를 넣어요.
    mavlink_finalize_message_chan(&out, sourceSystem, sourceComponent, channel, static_cast<std::uint8_t>(info.minLength),
                                  static_cast<std::uint8_t>(info.maxLength), info.crcExtra);
}
}
