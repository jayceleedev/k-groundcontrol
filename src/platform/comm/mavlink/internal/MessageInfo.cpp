// [0.8.0 2.6] specs/features/0.8.0-addon-code.md
// 라이브러리의 정보 매크로가 offsetof를 쓰는데 스스로 include하지 않아요.
#include <cstddef>
// 메시지 정보 표를 켜는 유일한 번역 단위예요. 정보 함수가 바깥 연결을 가져 둘째 단위는 링크가 깨져요(검사 mavlink_include).
#define MAVLINK_USE_MESSAGE_INFO
#include <kgc/comm/mavlink/Mavlink.h>
#include <kgc/comm/mavlink/MessageCodec.h>
#include <QHash>
namespace kgc::comm::mavlink {
namespace {
// 우리 형의 차례가 라이브러리의 형 번호와 같아야 그대로 옮길 수 있어요.
static_assert(int(FieldType::Char) == MAVLINK_TYPE_CHAR && int(FieldType::Uint8) == MAVLINK_TYPE_UINT8_T
              && int(FieldType::Int8) == MAVLINK_TYPE_INT8_T && int(FieldType::Uint16) == MAVLINK_TYPE_UINT16_T
              && int(FieldType::Int16) == MAVLINK_TYPE_INT16_T && int(FieldType::Uint32) == MAVLINK_TYPE_UINT32_T
              && int(FieldType::Int32) == MAVLINK_TYPE_INT32_T && int(FieldType::Uint64) == MAVLINK_TYPE_UINT64_T
              && int(FieldType::Int64) == MAVLINK_TYPE_INT64_T && int(FieldType::Float) == MAVLINK_TYPE_FLOAT
              && int(FieldType::Double) == MAVLINK_TYPE_DOUBLE);
// 방언의 모든 메시지 정보를 번호 차례로 들고, 번호와 이름으로 찾게 해요. 만든 뒤로는 바꾸지 않아 포인터가 그대로예요.
class MessageTable {
public:
    static const MessageTable& instance()
    {
        static const MessageTable table;
        return table;
    }
    const MessageInfo* find(std::uint32_t id) const
    {
        const auto at = byId_.constFind(id);
        return at == byId_.cend() ? nullptr : &infos_[*at];
    }
    const MessageInfo* find(QByteArrayView name) const
    {
        const auto at = byName_.constFind(name.toByteArray());
        return at == byName_.cend() ? nullptr : &infos_[*at];
    }
private:
    MessageTable()
    {
        static const mavlink_msg_entry_t entries[] = MAVLINK_MESSAGE_CRCS;
        for (const auto& entry : entries) {
            const auto* library = mavlink_get_message_info_by_id(entry.msgid);
            if (!library) continue;
            byId_.insert(entry.msgid, infos_.size());
            byName_.insert(QByteArray(library->name), infos_.size());
            infos_.append(infoOf(entry, *library));
        }
    }
    static MessageInfo infoOf(const mavlink_msg_entry_t& entry, const mavlink_message_info_t& library)
    {
        MessageInfo info;
        info.id = entry.msgid;
        info.name = QByteArray(library.name);
        info.minLength = entry.min_msg_len;
        info.maxLength = entry.max_msg_len;
        info.crcExtra = entry.crc_extra;
        info.targetSystemOffset = (entry.flags & MAV_MSG_ENTRY_FLAG_HAVE_TARGET_SYSTEM) ? entry.target_system_ofs : -1;
        info.targetComponentOffset =
            (entry.flags & MAV_MSG_ENTRY_FLAG_HAVE_TARGET_COMPONENT) ? entry.target_component_ofs : -1;
        for (unsigned index = 0; index < library.num_fields; ++index) {
            const auto& field = library.fields[index];
            FieldInfo item;
            item.name = QByteArray(field.name);
            item.type = static_cast<FieldType>(field.type);
            item.arrayLength = static_cast<int>(field.array_length);
            item.wireOffset = static_cast<int>(field.wire_offset);
            item.extension = item.wireOffset >= info.minLength;
            info.fields.append(item);
        }
        return info;
    }
    QList<MessageInfo> infos_;
    QHash<std::uint32_t, qsizetype> byId_;
    QHash<QByteArray, qsizetype> byName_;
};
}
const MessageInfo* messageInfo(std::uint32_t id) { return MessageTable::instance().find(id); }
const MessageInfo* messageInfo(QByteArrayView name) { return MessageTable::instance().find(name); }
}
