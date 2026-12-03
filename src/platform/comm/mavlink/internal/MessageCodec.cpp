// [0.8.0 2.6] specs/features/0.8.0-addon-code.md
#include <kgc/comm/mavlink/MessageCodec.h>
#include <QString>
#include <QtEndian>
#include <algorithm>
#include <array>
#include <bit>
#include <cstring>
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
private:
    static int bytes(FieldType type)
    {
        switch (type) {
        case FieldType::Uint16: case FieldType::Int16: return 2;
        case FieldType::Uint32: case FieldType::Int32: case FieldType::Float: return 4;
        case FieldType::Uint64: case FieldType::Int64: case FieldType::Double: return 8;
        default: return 1;
        }
    }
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
}
