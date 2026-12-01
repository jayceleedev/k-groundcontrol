// [0.7.0 2.6] specs/features/0.7.0-mission-code.md
// [0.6.1 5.2 T1] specs/features/0.6.1-map-tilt.md
#pragma once
#include <kgc/map/Projection.h>
namespace kgc::map {
/** 땅 점 위 heightM m에서 수평 방위 headingDeg가 화면에서 가리키는 각을 구해요(화살표 Shape.rotation에 써요).
 * 입력: 지도 카메라 camera, 땅 점의 화면 위치 groundX·groundY, 그 땅 점의 위도 latitudeDeg, 높이 heightM(m),
 *       기수 방위 headingDeg(북 0°, 시계 방향)이에요. 높이가 유한하지 않거나 0 이하면 땅(높이 0)에서 셈해요.
 * 출력: 화면 위를 0°로 시계 방향인 각(도, [0, 360))이에요. 위에서 보기에서는 headingDeg를 [0, 360)으로 접은 값 그대로예요.
 * 실패: 땅 점이 유한하지 않거나, 땅 점·그 높이의 점이 카메라 뒤이거나 카메라 높이 이상이면 headingDeg를 [0, 360)으로 접어 돌려줘요.
 */
double screenHeading(const MapCamera& camera, double groundX, double groundY, double latitudeDeg, double heightM, double headingDeg);
/** 오른쪽 끌기로 바뀐 기울기를 구해요.
 * 입력: 끌기를 시작할 때의 기울기 startTilt(도)와 지금 y − 누른 y인 dyPixels(px, 위로 끌면 음수)예요.
 * 출력: startTilt − dyPixels · kTiltPerPixel을 [kTiltMin, kTiltMax]로 자른 값이에요(위로 끌면 더 기울어요).
 * 실패: 없어요.
 */
double dragTilt(double startTilt, double dyPixels);
/** 저장된 기울기로 지도를 열 기울기를 구해요.
 * 입력: 운영 설정에 저장된 기울기 stored(도)예요.
 * 출력: 0보다 크지 않으면(0·음수·NaN) 0(위에서 보기), 아니면 [kTiltMin, kTiltMax]로 자른 값이에요(15는 30, 75는 60).
 * 실패: 없어요.
 */
double tiltFromSaved(double stored);
}
