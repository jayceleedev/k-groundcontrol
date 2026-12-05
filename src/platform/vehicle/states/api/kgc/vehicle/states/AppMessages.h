// [0.8.0 2.13] specs/features/0.8.0-addon-code.md
#pragma once
#include <QList>
#include <cstdint>
namespace kgc::vehicle::states {
/** 앱의 상태와 모듈이 읽는 스트림 메시지 번호를 한 곳에서 내놓아요.
 * 입력: 없어요.
 * 출력: 오름차순이고 겹침 없는 번호 목록이에요. 앱이 끝날 때까지 같은 목록(같은 주소)이에요.
 *       플러그인은 이 번호의 간격을 SET_MESSAGE_INTERVAL로 바꾸지 못해요. 스트림을 새로 읽는 모듈은 같은 커밋에 번호를 더해요(검사 app_read_ids).
 * 실패: 없어요.
 */
const QList<std::uint32_t>& appReadMessageIds();   // 앱의 상태와 모듈이 읽는 스트림 메시지 id, 오름차순
}
