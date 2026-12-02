// [0.7.0 4.3 5.13] specs/features/0.7.0-mission-code.md
#pragma once
#include <chrono>
namespace kgc::mission {
// 되돌리기 단계 수예요.
inline constexpr int kUndoLimit = 100;
// 메뉴에 보이는 저장된 미션 수예요.
inline constexpr int kSavedPlanLimit = 8;
// 첫 줄의 고도예요(홈 기준 m).
inline constexpr double kFirstAltitudeM = 50;
// 입력란 고도의 아래 끝이에요(m).
inline constexpr double kAltitudeMinM = 1;
// 입력란 고도의 위 끝이에요(m).
inline constexpr double kAltitudeMaxM = 5000;
// 대기 시간의 위 끝이에요(초).
inline constexpr int kHoldMaxS = 65535;
// H가 옮겨 가는 거리이자 이륙 자리를 자기 자리로 보는 거리예요(m).
inline constexpr double kHomeHysteresisM = 10;
// 첫 점 옆에 H를 두는 거리예요(북쪽 m).
inline constexpr double kHomeBesideM = 30;
// 앞쪽 이륙 자리의 가장 가까운 거리예요(m).
inline constexpr double kTakeoffAheadMinM = 100;
// 앞쪽 이륙 자리의 가장 먼 거리예요(m).
inline constexpr double kTakeoffAheadMaxM = 300;
// 시간을 셈할 때의 빠르기예요(멀티콥터·그 밖·모름, m/s).
inline constexpr double kHoverSpeedMs = 5;
// 시간을 셈할 때의 빠르기예요(고정익·VTOL, m/s).
inline constexpr double kCruiseSpeedMs = 15;
// 시작 뒤 MISSION_CURRENT가 그 줄을 보이기를 기다리는 시간이에요.
inline constexpr std::chrono::seconds kSeqConfirmTimeout{2};
// 보낸 뒤 거부 글을 보는 동안이에요.
inline constexpr std::chrono::seconds kRejectWindow{3};
// 전체 수·id가 이만큼 잇달아 다르면 기체 미션이 바뀐 것으로 봐요.
inline constexpr int kMismatchCount = 2;
// 거부 글로 보는 STATUSTEXT 등급이에요.
inline constexpr int kRejectSeverityMax = 2;
// 선을 자르는 화면 밖 여백이에요(px).
inline constexpr double kClipMarginPx = 64;
// 둘째 누름을 무시하는 거리예요(px).
inline constexpr double kDoubleTapPx = 10;
// 표식까지의 거리가 같다고 보는 차이예요(px).
inline constexpr double kMarkTiePx = 1;
// 보기를 옮길 때 점 둘레에 두는 여백이에요(px).
inline constexpr double kFitMarginPx = 80;
// 보기를 옮길 때 가장 큰 확대예요.
inline constexpr double kFitMaxZoom = 17;
}
