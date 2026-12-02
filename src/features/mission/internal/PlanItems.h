// [0.7.0 4.9 T7] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/mission/MissionTypes.h>
#include <QHash>
#include <QJsonObject>
#include <optional>
namespace kgc::mission {
/** .plan의 items 객체 하나를 줄로 읽어요(specs/formats/plan.md "항목").
 * 입력: 항목 객체 object와 점프 대상 번호를 받을 jumpId(nullptr이면 받지 않아요)예요.
 * 출력: 새 id를 받은 자기 자리 줄이고 json은 받은 객체예요. ComplexItem은 통째로 든 패턴 줄이에요.
 *       177이면 *jumpId = params[0](null은 NaN)이에요. 옛 꼴(param1~4, coordinate)과 프레임 5·6·11도 읽어요.
 * 실패: type이 SimpleItem·ComplexItem이 아니거나 필수 키가 없거나 형·범위가 틀리면 nullopt(FileItem)이에요.
 */
std::optional<MissionEntry> entryOfObject(const QJsonObject& object, double* jumpId);
/** 줄 하나를 .plan의 항목 객체로 써요(읽은 객체에 고친 키만 덧써요).
 * 입력: 줄 entry, 그 줄의 자리 place(자동 자리의 위도·경도), 줄 번호 number(1부터), 줄 id → 줄 번호 numberOfId예요.
 * 출력: 읽은 객체(새 줄은 빈 객체)에 type·command·frame·autoContinue·doJumpId·params를 덧쓰고 옛 키(param1~4, coordinate)를 지운 객체예요.
 *       고도 세 키는 읽은 명령·프레임·고도가 같으면 그대로, 다르면 전역 틀이고 고도가 유한할 때 다시 쓰고 아니면 지워요. 패턴 줄은 객체 그대로예요.
 * 실패: 없어요. 대상이 없는 점프의 첫 칸과 NaN은 null이에요.
 */
QJsonObject objectOfEntry(const MissionEntry& entry, const RowPlace& place, int number, const QHash<int, int>& numberOfId);
}
