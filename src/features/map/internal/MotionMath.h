// [0.6.2 5.1 T1] specs/features/0.6.2-vehicle-motion.md
#pragma once
#include <QtGlobal>
#include <limits>
namespace kgc::map {
/** 기체를 그릴 자리 하나예요.
 * 입력: 없어요.
 * 출력: 위도 latDeg·경도 lonDeg(도)와 홈 기준 높이 heightM(m)이에요.
 * 실패: 모르는 값은 NaN이에요.
 */
struct MotionPose {
    double latDeg = std::numeric_limits<double>::quiet_NaN();
    double lonDeg = std::numeric_limits<double>::quiet_NaN();
    double heightM = std::numeric_limits<double>::quiet_NaN();
};
/** 기체 한 대의 자리 이어 그리기예요.
 * 입력: 없어요.
 * 출력: from에서 마지막으로 받은 자리 to까지 atMs(이어 그리기 시계의 ms)부터 spanMs(ms) 동안 같은 빠르기로 움직여요. spanMs가 0이면 이미 to예요.
 * 실패: 받은 자리가 아직 없으면 from·to가 NaN이에요.
 */
struct MotionTrack { MotionPose from; MotionPose to; qint64 atMs = 0; qint64 spanMs = 0; };
/** 기체 한 대의 기수 이어 돌리기예요.
 * 입력: 없어요.
 * 출력: fromDeg에서 마지막으로 받은 기수 toDeg까지(도) atMs부터 spanMs(ms) 동안 가까운 쪽으로 돌아요. spanMs가 0이면 이미 toDeg예요.
 * 실패: 없어요.
 */
struct TurnTrack { double fromDeg = 0; double toDeg = 0; qint64 atMs = 0; qint64 spanMs = 0; };
/** 받은 값까지 이어 그릴 기체인지 판정해요.
 * 입력: 시동 상태 armed와 대지 속도 groundSpeedMs(m/s, 모르면 NaN)예요.
 * 출력: 시동이 켜졌거나 대지 속도가 kMotionMinSpeedMs 이상이면 참이에요. 속도를 모르면 시동만 봐요.
 * 실패: 없어요.
 */
bool glides(bool armed, double groundSpeedMs);
/** 새로 받은 자리로 이어 그리기를 다시 정해요.
 * 입력: 지금 이어 그리기 track, 받은 자리 fix, 이어 그릴 기체인지 glide, 지금 때 nowMs예요.
 * 출력: 지금 그린 자리에서 fix까지 kMotionSpan 동안 가는 이어 그리기예요(그래서 그린 자리가 뛰지 않아요).
 *       받은 자리 세 값이 그대로면 하던 움직임을 그대로 둬요(HOME_POSITION도 위치 바뀜을 알려요).
 *       한쪽 높이를 모르면 높이는 움직이지 않고 받은 값이에요.
 * 실패: glide가 거짓이거나, 앞 자리나 새 자리의 위도·경도를 모르거나, 그린 자리에서 kMotionJumpM보다 멀거나,
 *       kMotionMinM·높이 kMotionMinRiseM보다 덜 움직였으면 이어 그리지 않고 바로 fix예요(spanMs 0).
 */
MotionTrack trackFix(const MotionTrack& track, const MotionPose& fix, bool glide, qint64 nowMs);
/** 그 때에 그릴 자리를 구해요.
 * 입력: 이어 그리기 track과 때 nowMs예요.
 * 출력: 지난 때의 비율만큼 from에서 to로 간 자리예요. 경도는 가까운 쪽으로 가고 [-180, 180]으로 접어요. 다 움직였으면 정확히 to예요.
 * 실패: 받은 자리를 모르면 NaN이에요.
 */
MotionPose shownAt(const MotionTrack& track, qint64 nowMs);
/** 그 때에 아직 움직이는 중인지 판정해요.
 * 입력: 이어 그리기 track과 때 nowMs예요.
 * 출력: atMs부터 지난 때가 spanMs보다 짧으면 참이에요.
 * 실패: 없어요.
 */
bool isMoving(const MotionTrack& track, qint64 nowMs);
/** 새로 받은 기수로 이어 돌리기를 다시 정해요.
 * 입력: 지금 이어 돌리기 track, 받은 기수 headingDeg(도), 이어 그릴 기체인지 glide, 지금 때 nowMs예요.
 * 출력: 지금 그린 기수에서 headingDeg까지 kTurnSpan 동안 도는 이어 돌리기예요.
 *       받은 기수가 그대로면 하던 돌기를 그대로 둬요(위치 메시지가 같은 기수로 다시 불러도 처음부터 돌지 않게요).
 * 실패: glide가 거짓이거나 그린 기수에서 kTurnMinDeg보다 덜 돌았으면 바로 headingDeg예요(spanMs 0).
 */
TurnTrack trackTurn(const TurnTrack& track, double headingDeg, bool glide, qint64 nowMs);
/** 그 때에 그릴 기수를 구해요.
 * 입력: 이어 돌리기 track과 때 nowMs예요.
 * 출력: 지난 때의 비율만큼 가까운 쪽으로 돈 기수(도, [0, 360))예요. 다 돌았으면 정확히 toDeg예요.
 * 실패: 없어요.
 */
double shownTurn(const TurnTrack& track, qint64 nowMs);
/** 그 때에 아직 도는 중인지 판정해요.
 * 입력: 이어 돌리기 track과 때 nowMs예요.
 * 출력: atMs부터 지난 때가 spanMs보다 짧으면 참이에요.
 * 실패: 없어요.
 */
bool isTurning(const TurnTrack& track, qint64 nowMs);
/** 붙들어 둔 궤적 점을 내보낼 때인지 판정해요.
 * 입력: 그 기체의 이어 그리기 track, 점을 받은 때 heldMs, 지금 때 nowMs예요.
 * 출력: 받은 지 kMotionSpan이 지났거나 기체가 더 움직이지 않으면 참이에요(그린 기체가 그 점에 닿은 때예요).
 * 실패: 없어요.
 */
bool trailReached(const MotionTrack& track, qint64 heldMs, qint64 nowMs);
}
