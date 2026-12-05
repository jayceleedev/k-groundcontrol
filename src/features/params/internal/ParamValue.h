// [0.8.0 2.11 T23] specs/features/0.8.0-addon-code.md
// [0.3.0 6.4 6.8-1 T2] specs/features/0.3.0-params.md
#pragma once
#include <kgc/app/errors/Result.h>
#include <kgc/params/Errors.h>
#include <kgc/params/ParamMeta.h>
#include <QList>
#include <QString>
#include <cstdint>
#include <optional>
namespace kgc::params {
/** 값을 형에 맞는 글자로 바꿔요.
 * 입력: 값 value와 MAV_PARAM_TYPE 번호 type이에요.
 * 출력: 정수형은 정수 표기, 실수형은 그 형이 왕복하는 가장 짧은 고정 소수점 표기예요. 100000은 100000으로 나와요.
 * 실패: 없어요.
 */
QString formatValue(double value, std::uint8_t type);
/** 값이 형에 담기는지 검사해요.
 * 입력: 값 value와 MAV_PARAM_TYPE 번호 type이에요.
 * 출력: 담기면 성공 결과예요.
 * 실패: 정수형에 소수면 NotInteger, 형의 범위 밖이면 TypeLimit이에요.
 */
kgc::app::errors::Result<void> validateForType(double value, std::uint8_t type);
/** 사용자가 넣은 글자를 값으로 바꿔요.
 * 입력: 글자 text와 MAV_PARAM_TYPE 번호 type이에요.
 * 출력: 앞뒤 공백을 지우고 쉼표를 점으로 읽은 값이에요.
 * 실패: 숫자가 아니거나 무한대면 NotANumber, 그 밖은 validateForType과 같아요.
 */
kgc::app::errors::Result<double> parseValue(const QString& text, std::uint8_t type);
/** 두 값이 FC에서 같은 값인지 판정해요.
 * 입력: 값 a·b와 MAV_PARAM_TYPE 번호 type이에요.
 * 출력: 정수형은 같을 때, 실수형은 float로 바꿔 kParamFloatUlps ULP 안일 때 참이에요.
 * 실패: 없어요.
 */
bool sameValue(double a, double b, std::uint8_t type);
/** 플러그인의 한 개 쓰기를 거절할지 정하는 데 쓰는 사실이에요.
 * 입력: ParamService::writeSingle이 채워요.
 * 출력: 패널의 Job(내려받기·쓰기) panelJob, 다른 한 개 쓰기 singleRunning, 그 이름의 행 known, 그 이름의 패널 대기값 pending,
 *       메타데이터의 읽기 전용 readOnly, 행의 MAV_PARAM_TYPE type이에요.
 * 실패: 없어요.
 */
struct SingleWriteFacts {   // [0.8.1]
    bool panelJob = false;        // 패널의 Job(내려받기·쓰기·재부팅)이 있음
    bool singleRunning = false;   // 다른 한 개 쓰기가 돌고 있음
    bool known = false;           // 그 이름의 행이 있음
    bool pending = false;         // 그 이름에 패널의 대기값이 있음
    bool readOnly = false;        // 메타데이터가 읽기 전용이라 함
    std::uint8_t type = 0;        // 행의 MAV_PARAM_TYPE
};
/** 플러그인의 한 개 쓰기를 거절할 까닭을 정해요(순수 함수).
 * 입력: 사실 facts와 쓸 값 value예요.
 * 출력: 쓸 수 있으면 nullopt예요. 거절은 이 차례로 봐요: 패널 Job·다른 한 개 쓰기·그 이름의 대기값이면 Busy(모르는 이름보다도 앞),
 *       행이 없으면 NotFound, 읽기 전용이면 ReadOnly, NaN·무한대면 NotANumber, 그다음 validateForType(정수형의 소수 NotInteger,
 *       범위 밖 TypeLimit, REAL32의 float 무한대 TypeLimit)이에요.
 * 실패: 없어요.
 */
std::optional<ParamError> singleWriteRefusal(const SingleWriteFacts& facts, double value);   // [0.8.1] 거절 까닭, 쓸 수 있으면 nullopt
/** 값의 형이 담는 비트 수를 읽어요.
 * 입력: MAV_PARAM_TYPE 번호 type이에요.
 * 출력: 8·16·32·64예요. 실수형은 32예요.
 * 실패: 없어요.
 */
int typeBits(std::uint8_t type);
/** 값의 비트 하나가 켜져 있는지 읽어요.
 * 입력: 값 value, MAV_PARAM_TYPE 번호 type, 비트 번호 bit예요.
 * 출력: 형의 폭 안에서 켜져 있으면 참이에요. 음수 INT32의 비트 31도 읽어요.
 * 실패: 폭 밖의 비트는 거짓이에요.
 */
bool bitIsSet(double value, std::uint8_t type, int bit);
/** 목록에 있는 비트만 바꾼 새 값을 만들어요.
 * 입력: 지금 값 value, MAV_PARAM_TYPE 번호 type, 목록의 비트 listed, 그중 켤 비트 chosen이에요.
 * 출력: 형의 폭 안에서 계산한 값이에요. 목록에 없는 비트는 그대로예요.
 * 실패: 폭 밖의 비트는 무시해요.
 */
double withBits(double value, std::uint8_t type, const QList<int>& listed, const QList<int>& chosen);
/** 값이 메타데이터의 범위 밖인지 판정해요.
 * 입력: 값 value와 메타데이터 meta이며, meta는 없어도 돼요.
 * 출력: min보다 작거나 max보다 크면 참이에요.
 * 실패: 없어요.
 */
bool outOfRange(double value, const ParamMeta* meta);
/** 범위를 사람이 읽는 글자로 바꿔요.
 * 입력: 메타데이터 meta와 MAV_PARAM_TYPE 번호 type이에요.
 * 출력: `min ~ max`, `min 이상`, `max 이하`이며, 범위가 없으면 빈 문자열이에요.
 * 실패: 없어요.
 */
QString formatRange(const ParamMeta& meta, std::uint8_t type);
}
