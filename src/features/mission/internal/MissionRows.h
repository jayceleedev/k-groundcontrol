// [0.7.0 4.4 T4] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/mission/MissionTypes.h>
#include <QList>
#include <cstdint>
namespace kgc::mission {
/** 목록의 줄 종류와 새 점을 넣을 수 있는 범위를 셈해요(순수 함수, 저장하지 않아요).
 * 입력: 줄 목록 entries와 그 기체 종류의 이륙 명령 takeoffCommand(0 = 없음)예요.
 * 출력: 줄마다의 종류, lo·hi, 가상 줄 둘, 첫 비행 줄이 이륙인지, 공중 시작 줄, 착륙 줄이 있는지예요(코드 스펙 §4.4 표).
 * 실패: 없어요. 빈 목록은 종류 없이 lo = hi = 0이에요.
 */
MissionRows missionRows(const QList<MissionEntry>& entries, std::uint16_t takeoffCommand);
/** 새 웨이포인트가 들어갈 자리를 정해요.
 * 입력: 줄 셈 rows, 고른 것 selectedId(줄 id나 kNoRow·kTopRow·kBottomRow·kHomeRow), 그 줄의 자리 selectedIndex(selectedId > 0일 때만 봐요)예요.
 * 출력: 가상 위 줄이면 lo, 고른 것이 없거나 가상 아래 줄·H·없는 id면 hi, 줄이면 그 다음 자리를 lo~hi로 자른 것이에요.
 * 실패: 없어요.
 */
int insertIndex(const MissionRows& rows, int selectedId, int selectedIndex);
/** 구간 가운데 손잡이로 넣을 자리를 정해요.
 * 입력: 줄 셈 rows와 구간 둘째 줄의 자리 beforeIndex예요.
 * 출력: beforeIndex를 lo~hi로 자른 것이에요.
 * 실패: 없어요.
 */
int handleIndex(const MissionRows& rows, int beforeIndex);
/** index에 넣을 새 줄이 물려받을 고도를 정해요.
 * 입력: 줄 목록 entries와 넣을 자리 index예요.
 * 출력: 바로 앞부터 거꾸로 찾은, 프레임 3이고 고도가 1~5000 m인 첫 비행 줄의 고도예요(이륙 줄도 세요).
 * 실패: 그런 줄이 없으면 kFirstAltitudeM(50 m)이에요. 가운데 착륙(0 m)이나 ROI의 고도는 물려받지 않아요.
 */
double inheritedAltitude(const QList<MissionEntry>& entries, int index);
/** 줄 번호를 기체의 seq로 바꿔요.
 * 입력: 항목 0이 홈인지 homeIsItem과 줄 번호 row(1부터)예요.
 * 출력: 홈이 항목이면 row, 아니면 row − 1이에요.
 * 실패: 없어요.
 */
int seqOfRow(bool homeIsItem, int row);
/** 기체의 seq를 줄 번호로 바꿔요.
 * 입력: 항목 0이 홈인지 homeIsItem, seq, 기체가 보낸 전체 수 total이에요.
 * 출력: 홈이 항목이면 seq(0은 0 = 없음), 아니면 seq + 1이에요. total을 넘어도 자르지 않아요.
 * 실패: seq < 0, total ≤ 0, total = 65535(모름)면 0이에요.
 */
int rowOfSeq(bool homeIsItem, int seq, int total);
/** 줄의 고도 칸을 고칠 수 있는지 알려요.
 * 입력: 줄 entry와 그 줄의 종류 kind예요.
 * 출력: 이륙·웨이포인트이고 프레임 3이면 참이에요.
 * 실패: 그 밖은 거짓이에요.
 */
bool altitudeEditable(const MissionEntry& entry, RowKind kind);
}
