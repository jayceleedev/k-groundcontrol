// [0.6.2 5.1 T1] specs/features/0.6.2-vehicle-motion.md
#include "MotionMath.h"
#include "Constants.h"
#include <kgc/app/geo/Geodesy.h>
#include <algorithm>
#include <cmath>
namespace kgc::map {
namespace {
// 위도와 경도를 아는 자리인지예요. 높이는 몰라도 돼요.
bool isKnown(const MotionPose& pose) { return std::isfinite(pose.latDeg) && std::isfinite(pose.lonDeg); }
// 가까운 쪽으로 도는 각(도, [-180, 180])이에요.
double shortWay(double fromDeg, double toDeg) { return std::remainder(toDeg - fromDeg, 360.0); }
}
// 속도를 모르면(NaN) 비교가 거짓이라 시동만 봐요.
bool glides(bool armed, double groundSpeedMs) { return armed || groundSpeedMs >= kMotionMinSpeedMs; }
MotionTrack trackFix(const MotionTrack& track, const MotionPose& fix, bool glide, qint64 nowMs)
{
    if (fix.latDeg == track.to.latDeg && fix.lonDeg == track.to.lonDeg && fix.heightM == track.to.heightM) return track;
    MotionTrack next{fix, fix, nowMs, 0};
    if (!glide || !isKnown(track.to) || !isKnown(fix)) return next;
    // 마지막 받은 자리가 아니라 그린 자리에서 재고 거기서 이어 가야, 움직이는 도중에 새 자리가 와도 뛰지 않아요.
    const MotionPose shown = shownAt(track, nowMs);
    const double away = kgc::app::geo::distanceMeters(shown.latDeg, shown.lonDeg, fix.latDeg, fix.lonDeg);
    const bool heights = std::isfinite(shown.heightM) && std::isfinite(fix.heightM);
    const double rise = heights ? std::abs(fix.heightM - shown.heightM) : 0;
    if (away > kMotionJumpM) return next;
    // 작은 흔들림마다 다시 그리지 않고 쉬게 하려고 바로 옮겨요.
    if (away < kMotionMinM && rise < kMotionMinRiseM) return next;
    next.from = shown;
    // 한쪽 높이를 모르면 사이 높이를 셈할 수 없으므로 받은 높이(모르면 NaN)로 시작해요.
    if (!heights) next.from.heightM = fix.heightM;
    next.spanMs = kMotionSpan.count();
    return next;
}
MotionPose shownAt(const MotionTrack& track, qint64 nowMs)
{
    if (!isMoving(track, nowMs)) return track.to;
    const double part = std::clamp(double(nowMs - track.atMs) / double(track.spanMs), 0.0, 1.0);
    // 경도는 날짜 변경선을 넘을 수 있어 가까운 쪽으로 가고 [-180, 180]으로 접어요. 넘친 경도는 QGeoCoordinate가 무효가 돼요.
    return {track.from.latDeg + (track.to.latDeg - track.from.latDeg) * part,
            std::remainder(track.from.lonDeg + shortWay(track.from.lonDeg, track.to.lonDeg) * part, 360.0),
            track.from.heightM + (track.to.heightM - track.from.heightM) * part};
}
bool isMoving(const MotionTrack& track, qint64 nowMs) { return nowMs - track.atMs < track.spanMs; }
TurnTrack trackTurn(const TurnTrack& track, double headingDeg, bool glide, qint64 nowMs)
{
    if (headingDeg == track.toDeg) return track;
    const double shown = shownTurn(track, nowMs);
    if (!glide || std::abs(shortWay(shown, headingDeg)) < kTurnMinDeg) return {headingDeg, headingDeg, nowMs, 0};
    return {shown, headingDeg, nowMs, kTurnSpan.count()};
}
double shownTurn(const TurnTrack& track, qint64 nowMs)
{
    if (!isTurning(track, nowMs)) return track.toDeg;
    const double part = std::clamp(double(nowMs - track.atMs) / double(track.spanMs), 0.0, 1.0);
    return std::fmod(track.fromDeg + shortWay(track.fromDeg, track.toDeg) * part + 360.0, 360.0);
}
bool isTurning(const TurnTrack& track, qint64 nowMs) { return nowMs - track.atMs < track.spanMs; }
bool trailReached(const MotionTrack& track, qint64 heldMs, qint64 nowMs)
{
    return nowMs - heldMs >= kMotionSpan.count() || !isMoving(track, nowMs);
}
}
