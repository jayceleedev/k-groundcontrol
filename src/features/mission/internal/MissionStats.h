// [0.7.0 4.6 T6] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/mission/MissionTypes.h>
#include <QList>
namespace kgc::mission {
/** 경로의 거리와 걸리는 시간을 어림해요(띠의 "거리 · 약 n분").
 * 입력: 줄 목록 entries, 그 줄 셈 rows, 줄마다의 자리 places, H인 home, 기체 종류 vehicleClass예요.
 * 출력: 거리는 아는 경로 줄을 차례로 이은 수평 거리의 합(끝 줄이 RTL이면 마지막 점에서 H까지 더해요)이에요.
 *       시간은 구간마다 입체 길이 ÷ 빠르기(고정익·VTOL 15 m/s, 그 밖 5 m/s) + RTL 구간 + 웨이포인트의 대기 시간이에요.
 * 실패: 경로 줄이 없으면 0이에요. 점프의 되풀이는 세지 않아요.
 */
MissionStats missionStats(const QList<MissionEntry>& entries, const MissionRows& rows, const QList<RowPlace>& places,
                          const PlanPlace& home, kgc::vehicle::firmware::VehicleClass vehicleClass);
}
