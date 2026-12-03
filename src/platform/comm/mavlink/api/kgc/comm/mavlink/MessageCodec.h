// [0.8.0 2.6] specs/features/0.8.0-addon-code.md
#pragma once
#include <kgc/comm/mavlink/Mavlink.h>
#include <QByteArray>
#include <QByteArrayView>
#include <QList>
#include <QVariantMap>
#include <cstdint>
namespace kgc::comm::mavlink {
/** 메시지 필드 하나의 선 위 형이에요. 차례는 MAVLink의 형 번호와 같아요.
 * 입력: 없어요.
 * 출력: 없어요.
 * 실패: 없어요.
 */
enum class FieldType : std::uint8_t { Char, Uint8, Int8, Uint16, Int16, Uint32, Int32, Uint64, Int64, Float, Double };
/** 고정 방언의 메시지 필드 하나를 설명해요.
 * 입력: 없어요. 표가 채워요.
 * 출력: 이름 name, 형 type, 배열 칸 수 arrayLength(0이면 배열 아님), 페이로드 안 바이트 자리 wireOffset,
 *       확장 필드인지 extension(wireOffset이 minLength 이상)이에요.
 * 실패: 없어요.
 */
struct FieldInfo {
    QByteArray name;
    FieldType type = FieldType::Uint8;
    int arrayLength = 0;      // 0: 배열 아님
    int wireOffset = 0;       // 페이로드 안 바이트 자리
    bool extension = false;   // wireOffset >= minLength
};
/** 고정 방언(ardupilotmega)의 메시지 하나를 설명해요.
 * 입력: 없어요. 표가 채워요.
 * 출력: 번호 id, 대문자 이름 name, XML 차례의 필드 fields, 확장 필드 앞까지의 길이 minLength, 가장 긴 길이 maxLength,
 *       CRC 덧값 crcExtra, target_system·target_component 필드의 페이로드 자리(없으면 -1)예요.
 * 실패: 없어요.
 */
struct MessageInfo {
    std::uint32_t id = 0;
    QByteArray name;                  // 대문자 이름("HEARTBEAT")
    QList<FieldInfo> fields;          // XML 차례(선 위 차례가 아님)
    int minLength = 0;                // 확장 필드 앞까지의 길이
    int maxLength = 0;
    std::uint8_t crcExtra = 0;
    int targetSystemOffset = -1;      // -1: 그 필드 없음
    int targetComponentOffset = -1;
};
/** 메시지 번호로 고정 방언의 메시지 정보를 찾아요. 표는 처음 부를 때 한 번 만들어요.
 * 입력: 메시지 번호 id예요.
 * 출력: 앱이 끝날 때까지 사는 정보의 포인터예요.
 * 실패: 고정 방언에 없는 번호면 nullptr예요.
 */
const MessageInfo* messageInfo(std::uint32_t id);       // 고정 방언에 없으면 nullptr; 표는 처음 부를 때 한 번 만듦
/** 메시지 이름으로 고정 방언의 메시지 정보를 찾아요.
 * 입력: 대문자 메시지 이름 name("HEARTBEAT")이에요.
 * 출력: 이름이 정확히 같은 정보의 포인터예요.
 * 실패: 대소문자가 다르거나 없는 이름이면 nullptr예요.
 */
const MessageInfo* messageInfo(QByteArrayView name);    // 이름이 정확히 같을 때만(대문자)
/** 받은 메시지의 모든 필드를 이름 → 값으로 풀어요.
 * 입력: 그 메시지 번호의 정보 info(messageInfo(message.msgid)여야 해요)와 받은 메시지 message예요.
 * 출력: 확장 필드를 포함한 모든 필드 이름의 값이에요. 정수는 uint·int(8~32비트)·qulonglong·qlonglong, 실수는 float·double,
 *       char 배열은 첫 NUL 앞까지(없으면 모두) UTF-8로 읽은 QString, 숫자 배열은 칸 수만큼의 QVariantList예요.
 *       잘려 온 끝과 없는 확장 필드는 0이고, NaN·무한대는 그대로예요.
 * 실패: 없어요.
 */
QVariantMap decodeMessage(const MessageInfo& info, const mavlink_message_t& message);
}
