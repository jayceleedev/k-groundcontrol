// [0.7.0 4.3 T4] specs/features/0.7.0-mission-code.md
#pragma once
namespace kgc::mission {
/** 줄과 문서에 붙일 새 번호를 내요. 되돌리기는 옛 번호를 되살려요.
 * 입력: 없어요. GUI 스레드에서만 불러요.
 * 출력: 1, 2, 3 …이에요. 앱이 도는 동안 셈이 하나뿐이라 같은 번호가 다시 나오지 않아요.
 * 실패: 없어요.
 */
int nextMissionId();
}
