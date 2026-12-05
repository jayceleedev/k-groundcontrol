// [0.8.0 2.6] specs/features/0.8.0-addon-code.md
#pragma once
#include <kgc/comm/mavlink/Mavlink.h>
#include <QByteArray>
#include <QByteArrayView>
#include <QList>
#include <QVariantMap>
#include <array>
#include <cstdint>
#include <expected>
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
/** 앱이 넘긴 값을 페이로드에 쓰지 못한 까닭이에요(이름이 …Error가 아닌 것은 오류 열거가 Errors.h에만 있어서예요).
 * 입력: 없어요.
 * 출력: 모르는 필드 UnknownField, 수로 읽히지 않음 NotANumber, 정수 칸의 소수·NaN·무한대 NotInteger, 형의 범위 밖 OutOfRange,
 *       char 배열보다 긴 글 TooLong, 칸 수보다 많은 배열 TooManyItems예요.
 * 실패: 없어요.
 */
enum class EncodeFault : std::uint8_t { UnknownField, NotANumber, NotInteger, OutOfRange, TooLong, TooManyItems };
/** 싸기가 처음 실패한 자리예요.
 * 입력: 없어요. encodePayload가 채워요.
 * 출력: 까닭 fault와 그 필드 이름 field(배열 칸이면 "data[2]", 모르는 필드면 받은 열쇠 그대로)예요.
 * 실패: 없어요.
 */
struct EncodeFailure {
    EncodeFault fault = EncodeFault::UnknownField;
    QByteArray field;   // 필드 이름, 배열 칸이면 "data[2]"
};
/** 선 위 차례로 쓴 페이로드예요. 쓰지 않은 바이트는 0이에요.
 * 입력: 없어요. encodePayload가 채우고 setTargets가 대상 칸을 고쳐요.
 * 출력: 가장 긴 MAVLink 페이로드만큼의 바이트 bytes예요.
 * 실패: 없어요.
 */
struct Payload {
    std::array<std::uint8_t, MAVLINK_MAX_PAYLOAD_LEN> bytes{};
};
/** 필드 이름 → 값을 고정 방언의 페이로드로 싸요.
 * 입력: 메시지 정보 info와 필드 이름 → 값 fields예요. 값은 JS가 넘기는 꼴(int·double·QString·qlonglong·qulonglong·QByteArray·QVariantList)이에요.
 * 출력: 모두 0인 페이로드에 받은 필드만 쓴 것이에요. 빠진 필드(확장 포함)는 0이에요. 8~32비트 정수는 숫자 글("176")도 받고,
 *       64비트 정수는 정수 형과 10진 글을 정확히 읽어요. float는 NaN·무한대를 그대로 쓰고, char 배열은 UTF-8 바이트(꽉 차면 NUL 없음)예요.
 * 실패: 열쇠를 이름의 사전 순으로 보고 첫 실패를 EncodeFailure로 돌려줘요. 숫자가 아니면 NotANumber, 정수 칸에 소수·NaN·무한대면
 *       NotInteger, 형의 범위 밖(float는 유한한 FLT_MAX 넘음, 64비트 정수의 수는 절댓값 2^53 넘음)이면 OutOfRange,
 *       char 배열보다 긴 UTF-8이면 TooLong, 칸 수보다 많은 배열이면 TooManyItems예요. 배열이 아닌 값을 숫자 배열에 주면 NotANumber예요.
 */
std::expected<Payload, EncodeFailure> encodePayload(const MessageInfo& info, const QVariantMap& fields);
/** 페이로드의 대상 시스템·컴포넌트 칸을 채워요.
 * 입력: 메시지 정보 info, 고칠 payload, 대상 시스템 system과 컴포넌트 component예요.
 * 출력: target_system·target_component 칸이 있는 것만 써요.
 * 실패: 없어요. 그 칸이 없는 메시지는 건너뛰어요.
 */
void setTargets(const MessageInfo& info, Payload& payload, std::uint8_t system, std::uint8_t component);   // 없는 필드는 건너뜀
/** 페이로드를 보낼 수 있는 MAVLink 2 메시지로 마무리해요.
 * 입력: 메시지 정보 info, 페이로드 payload, 보내는 쪽 sourceSystem·sourceComponent와 채널 channel이에요.
 * 출력: out을 비우고 maxLength바이트와 번호를 둔 뒤 mavlink_finalize_message_chan으로 끝의 0을 잘라(적어도 1바이트) 그 채널의 순번과
 *       CRC를 넣어요. 같은 순번이면 생성 함수 mavlink_msg_*_pack_chan이 만든 프레임과 바이트까지 같아요.
 * 실패: 없어요.
 */
void finalizeMessage(const MessageInfo& info, const Payload& payload, std::uint8_t sourceSystem,
                     std::uint8_t sourceComponent, std::uint8_t channel, mavlink_message_t& out);   // mavlink_finalize_message_chan
}
