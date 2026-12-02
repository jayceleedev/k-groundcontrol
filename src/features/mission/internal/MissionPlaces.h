// [0.7.0 4.5 T5] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/mission/MissionTypes.h>
#include <kgc/vehicle/firmware/MissionRules.h>
#include <QList>
#include <limits>
#include <optional>
namespace kgc::mission {
/** planHome이 H를 고르는 데 쓰는 값이에요.
 * 입력: 기체가 있는지 hasVehicle, 시동 armed, 기체 위치 vehicle, 기체 홈 vehicleHome, 계획 홈 planned, 지난 셈의 H inUse, 자리가 있는 첫 줄 firstPoint예요.
 * 출력: planHome의 입력이에요.
 * 실패: 모르는 자리는 NaN이에요.
 */
struct HomeInput {
    bool hasVehicle = false, armed = false;
    PlanPlace vehicle, vehicleHome, planned, inUse;   // 차례로 기체 위치, 기체 홈, 계획 홈, 지난 셈의 H예요
    std::optional<PlanPlace> firstPoint;              // 자리가 있는 첫 줄이에요
};
/** planHome이 고른 H예요.
 * 입력: 없어요.
 * 출력: H의 자리 place, 편집기가 그리고 끄는 H인지 owned(④·⑤), 첫 점 옆에 둔 것이라 계획 홈이 되는지 fromFirstPoint(⑤)예요.
 * 실패: H를 모르면 place가 모르는 자리예요.
 */
struct HomeChoice { PlanPlace place; bool owned = false; bool fromFirstPoint = false; };
/** 계획과 자동 자리의 기준점 H를 골라요(코드 스펙 §4.5 표, 첫 줄부터 맞는 것).
 * 입력: input이에요.
 * 출력: ① 시동 꺼진 기체 위치 ② 기체 홈 ③ 기체 위치 ④ 계획 홈 ⑤ 첫 점의 북쪽 30 m ⑥ 모름 가운데 먼저 맞는 것이에요.
 *       ①·③은 지난 셈의 H에서 10 m 안이면 그 위도·경도를 그대로 써요(GPS 흔들림을 걸러요).
 * 실패: 맞는 것이 없으면 모르는 자리예요.
 */
HomeChoice planHome(const HomeInput& input);
/** rowPlaces가 자리를 셈하는 데 쓰는 값이에요.
 * 입력: 미션 규칙 rules, 기체 종류 vehicleClass, H인 home, 이륙 자동 자리의 H인 takeoffHome(시동 중에는 얼어 있어요), 기수 headingDeg(모르면 NaN)예요.
 * 출력: rowPlaces의 입력이에요.
 * 실패: 없어요.
 */
struct PlaceInput {
    const kgc::vehicle::firmware::MissionRules& rules;
    kgc::vehicle::firmware::VehicleClass vehicleClass;
    PlanPlace home;                                   // H예요(착륙 자동 자리와 프레임 0 줄의 높이에 써요)
    PlanPlace takeoffHome;                            // 이륙 자동 자리의 H예요(시동 중에는 얼어 있어요, §4.12)
    double headingDeg = std::numeric_limits<double>::quiet_NaN();   // 기수이고, 모르면 NaN이에요
};
/** 줄마다 그릴 자리(자동 자리면 보낼 자리)를 셈해요.
 * 입력: 줄 목록 entries, 그 줄 셈 rows, 자리 셈 값 input이에요.
 * 출력: 줄마다 하나의 자리예요. 앞 줄의 결과를 다음 줄이 봐요(멀티콥터 자동 착륙은 앞의 경로 줄 자리).
 * 실패: 자리가 없는 줄(DO 줄, RTL, 위치 없는 줄, 패턴)은 known이 거짓이에요.
 */
QList<RowPlace> rowPlaces(const QList<MissionEntry>& entries, const MissionRows& rows, const PlaceInput& input);
/** H를 첫 점 옆에 둘 때 쓰는 첫 점을 찾아요.
 * 입력: 줄 목록 entries예요.
 * 출력: 경로 명령(16·17·18·19·31·82·21·85)이고 자기 자리이고 전역 틀이고 위치를 아는 첫 줄의 위도·경도예요(고도 NaN).
 * 실패: 그런 줄이 없으면 없음이에요. 이륙·ROI는 세지 않아요.
 */
std::optional<PlanPlace> firstPoint(const QList<MissionEntry>& entries);
/** 열거나 받은 목록의 첫 이륙·마지막 착륙이 자기 자리인지 자동인지 정해요(한 번).
 * 입력: 줄 목록 entries와 기준점 reference(파일의 plannedHomePosition, 기체 목록은 ①·②의 H)예요.
 * 출력: 첫 줄 22·84는 위치를 알 때 기준을 모르거나 기준에서 10 m 넘게 떨어져 있으면 자기 자리, 마지막 줄 21·85는 위치 칸이 모두 수이면 자기 자리예요.
 * 실패: 없어요. 다른 줄과 패턴 줄은 건드리지 않아요.
 */
void markOwnPlaces(QList<MissionEntry>& entries, const PlanPlace& reference);
}
