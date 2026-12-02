// [0.7.0 5.4 T8] specs/features/0.7.0-mission-code.md
// [0.7.0 4.7 T6] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/mission/MissionTypes.h>
#include <kgc/vehicle/firmware/MissionRules.h>
#include <QList>
#include <cstdint>
#include <optional>
namespace kgc::mission {
/** 앱이 새로 만드는 줄의 항목을 만들어요.
 * 입력: 명령 command, 기체 종류 vehicleClass, 고도 altitudeM(홈 기준 m)이에요.
 * 출력: 16·22·84는 프레임 3에 param4 NaN, param7 = altitudeM(고정익 22는 param1 15), 21·85는 같은 꼴에 고도 0,
 *       20과 그 밖은 프레임 2에 일곱 값 0이에요. autocontinue는 참이에요.
 * 실패: 없어요.
 */
kgc::vehicle::firmware::MissionItem newItem(std::uint16_t command, kgc::vehicle::firmware::VehicleClass vehicleClass, double altitudeM);
/** 새 미션의 줄을 만들어요(이륙 50 m + 기본 끝).
 * 입력: 미션 규칙 rules, 기체 종류 vehicleClass, H인 home이에요.
 * 출력: 자동 자리 이륙 줄과 endCommands의 첫째 줄이에요. 고정익·VTOL의 착륙은 H를 알면 H에 자기 자리를 가져요.
 * 실패: 이륙 명령이 없는 종류(그 밖·모름)는 빈 목록이에요.
 */
QList<MissionEntry> newEntries(const kgc::vehicle::firmware::MissionRules& rules, kgc::vehicle::firmware::VehicleClass vehicleClass, const PlanPlace& home);
/** 줄을 한 칸 위나 아래로 옮겨요.
 * 입력: 줄 목록 entries, 그 줄 셈 rows, 줄 자리 index, 방향 by(-1·+1)예요.
 * 출력: 두 자리가 모두 lo~hi − 1 안이면 맞바꾸고 참이에요.
 * 실패: 그 밖은 거짓이고 목록을 바꾸지 않아요(이륙, 이륙 앞의 DO 줄, 끝 줄은 움직이지 않아요).
 */
bool moveEntry(QList<MissionEntry>& entries, const MissionRows& rows, int index, int by);
/** 줄을 지워요.
 * 입력: 줄 목록 entries와 줄 자리 index예요.
 * 출력: 그 줄을 빼고 참이에요. 그 줄을 가리키던 점프 줄은 대상이 없어져요(jumpTarget 0).
 * 실패: 범위 밖이면 거짓이에요.
 */
bool removeEntry(QList<MissionEntry>& entries, int index);
/** 끝 줄(RTL·착륙)을 바꾸거나 없애거나 새로 둬요.
 * 입력: 줄 목록 entries, 그 줄 셈 rows, 끝 명령 command(0 = 끝 줄 없이), 기체 종류 vehicleClass, H인 home이에요.
 * 출력: 바꿨으면 참이에요. 바꾼 끝 줄은 id·json을 두고 기체에서 온 줄이 아니게 돼요. 21 ↔ 85는 점·고도·프레임이 남아요.
 *       같은 명령이어도 고정익·VTOL의 자동 착륙은 H를 알면 H에 자기 자리를 정하고 참이에요.
 * 실패: 바뀌는 것이 없으면 거짓이고 목록을 바꾸지 않아요.
 */
bool setEndCommand(QList<MissionEntry>& entries, const MissionRows& rows, std::uint16_t command,
                   kgc::vehicle::firmware::VehicleClass vehicleClass, const PlanPlace& home);
/** 이륙·웨이포인트 줄의 고도를 바꿔요(고도의 범위는 여기서만 봐요).
 * 입력: 줄 entry, 그 줄의 종류 kind, 새 고도 meters(m)예요.
 * 출력: 0.1 m로 맞춘 값을 적고 기체에서 온 줄이 아니게 하고 참이에요.
 * 실패: 고칠 수 없는 줄, 유한하지 않은 값, 1~5000 m 밖, 0.1 m로 같은 값이면 거짓이에요.
 */
bool setEntryAltitude(MissionEntry& entry, RowKind kind, double meters);
/** 기체 종류가 바뀐 목록을 그 종류에 맞춰요.
 * 입력: 줄 목록 entries, 미션 규칙 rules, 새 기체 종류 vehicleClass, H인 home이에요.
 * 출력: 첫 이륙 줄의 명령·param1을 그 종류의 것으로(이륙이 없는 종류면 그 줄을 빼요), 내지 않는 끝은 기본 끝으로 바꿔요.
 *       자동 착륙이 멀티콥터를 떠나면 H에 자기 자리를 가져요. 점·고도·다른 줄·id는 그대로예요.
 * 실패: 없어요.
 */
void adaptEntries(QList<MissionEntry>& entries, const kgc::vehicle::firmware::MissionRules& rules,
                  kgc::vehicle::firmware::VehicleClass vehicleClass, const PlanPlace& home);
/** 탭에 보일 경고 한 줄을 골라요(보내기를 막는 것은 패턴과 점프 대상뿐이에요).
 * 입력: 줄 목록 entries, 그 줄 셈 rows, 미션 규칙 rules, 기체 종류 vehicleClass, landingParam의 값 landingValue(모르면 비어요)예요.
 * 출력: 패턴 → 점프 대상 없음 → 종류가 다른 줄 → 지상 시작에 이륙 없음 → 착륙 없음 차례로 먼저 맞는 것과 그 줄 번호예요.
 * 실패: 빈 목록이거나 맞는 것이 없으면 None이에요.
 */
RowWarning rowWarning(const QList<MissionEntry>& entries, const MissionRows& rows, const kgc::vehicle::firmware::MissionRules& rules,
                      kgc::vehicle::firmware::VehicleClass vehicleClass, std::optional<double> landingValue);
/** 보낸 뒤 되읽은 값을 줄에 적어요.
 * 입력: 줄 목록 entries와 되읽은 줄 rows예요.
 * 출력: 그 id의 줄이 있고 항목이 보낸 것과 같으면 기체가 저장한 값으로 바꾸고 기체에서 온 줄로 해요. 하나라도 적었으면 참이에요.
 * 실패: 그 사이 사용자가 고친 줄과 없는 id는 건너뛰어요.
 */
bool amendEntries(QList<MissionEntry>& entries, const QList<MissionReadBack>& rows);
/** 줄 id의 자리를 찾아요.
 * 입력: 줄 목록 entries와 줄 id예요.
 * 출력: 자리(0부터)예요.
 * 실패: 없으면(id ≤ 0도) -1이에요.
 */
int indexOfId(const QList<MissionEntry>& entries, int id);
/** 점프 줄의 대상이 없어졌는지 알려요(화면은 명령 번호 대신 이것을 봐요).
 * 입력: 줄 목록 entries와 줄 자리 index예요.
 * 출력: 범위 안의 패턴이 아닌 177 줄이고 가리키는 줄이 없으면 참이에요.
 * 실패: 그 밖은 거짓이에요.
 */
bool jumpMissing(const QList<MissionEntry>& entries, int index);
/** 두 목록이 같은 미션인지 견줘요(저장 안 됨 판정).
 * 입력: 목록 a와 b예요.
 * 출력: 줄 수, 줄마다 항목의 모든 칸(NaN끼리는 같다고 봐요)·패턴인지·점프 대상의 줄 자리, 패턴 줄의 json이 같으면 참이에요.
 * 실패: 그 밖은 거짓이에요. id·자기 자리·기체에서 온 줄·패턴이 아닌 줄의 json은 보지 않아요.
 */
bool sameEntries(const QList<MissionEntry>& a, const QList<MissionEntry>& b);
/** 두 수가 같은지 NaN끼리도 같게 견줘요(줄 견주기·.plan 쓰기·전송 견주기가 함께 써요).
 * 입력: 수 a와 b예요.
 * 출력: 둘 다 NaN이거나 a == b이면 참이에요.
 * 실패: 없어요.
 */
bool sameNumber(double a, double b);
}
