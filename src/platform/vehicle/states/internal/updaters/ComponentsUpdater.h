// [0.8.0 2.7] specs/features/0.8.0-addon-code.md
#pragma once
#include <kgc/vehicle/states/ComponentsBundle.h>
#include <QtGlobal>
namespace kgc::vehicle::states {
/** 컴포넌트 하나의 HEARTBEAT를 목록에 반영해요.
 * 입력: 고칠 묶음 bundle, 보낸 compid(부르는 쪽이 1이 아닌 것만 줘요), HEARTBEAT type mavType, 소유자 시계의 지금 nowMs예요.
 * 출력: 없던 compid는 오름차순 자리에 넣고(세 목록 같은 자리) 참이에요. 있던 compid는 seenMs를 고치고, type이 바뀌었으면
 *       type도 고치고 참, 같으면 거짓이에요(시각만 바뀐 것은 알리지 않아요).
 * 실패: 없어요.
 */
bool seeComponent(ComponentsBundle& bundle, int compid, int mavType, qint64 nowMs);   // 목록이 바뀌면(새 compid·바뀐 type) 참
/** 5초보다 오래 HEARTBEAT가 오지 않은 컴포넌트를 목록에서 빼요.
 * 입력: 고칠 묶음 bundle과 소유자 시계의 지금 nowMs예요.
 * 출력: nowMs - seenMs가 5000을 넘는 것(같으면 남김)을 모두 빼고, 하나라도 뺐으면 참이에요.
 * 실패: 없어요.
 */
bool expireComponents(ComponentsBundle& bundle, qint64 nowMs);                         // isStale(seenMs, nowMs, kComponentStale)인 것을 빼고, 뺐으면 참
}
