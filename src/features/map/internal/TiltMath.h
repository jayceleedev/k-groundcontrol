// [0.6.1 5.2 T1] specs/features/0.6.1-map-tilt.md
#pragma once
namespace kgc::map {
/** 기울인 지도 셈에 쓰는 지도 카메라 값이에요. 방위는 늘 0으로 봐요(지도는 북쪽이 위예요).
 * 입력: 없어요.
 * 출력: 지도 크기 width·height(논리 px)와 Map.tilt인 tiltDeg, Map.fieldOfView인 fieldOfViewDeg(도), Map.zoomLevel인 zoom이에요.
 * 실패: 없어요.
 */
struct MapCamera { double width = 0; double height = 0; double tiltDeg = 0; double fieldOfViewDeg = 0; double zoom = 0; };
/** 기둥 꼭대기가 땅 점에서 화면으로 얼마나 떨어져 있는지예요.
 * 입력: 없어요.
 * 출력: 셈이 맞으면 valid가 참이고, dx·dy는 땅 점 기준 꼭대기의 화면 위치(px, 오른쪽·아래가 +)예요. 무효면 {false, 0, 0}이에요.
 * 실패: 없어요.
 */
struct PoleOffset { bool valid = false; double dx = 0; double dy = 0; };
/** 땅 점 위 heightM m 점(기둥 꼭대기)의 화면 위치를 땅 점 기준으로 구해요.
 * 입력: 지도 카메라 camera, 땅 점의 화면 위치 groundX·groundY(Map.fromCoordinate(땅 좌표, false)), 그 땅 점의 위도 latitudeDeg,
 *       홈 기준 높이 heightM(m), 꼭대기까지의 최소 화면 길이 minLength(px)예요.
 * 출력: Qt 카메라 모형(초점 거리 height / (2·tan(시야각/2)), 기울기 축)으로 투영한 꼭대기의 땅 점 기준 위치예요.
 *       실제 길이가 minLength보다 짧으면 방향은 그대로 두고 길이를 minLength로 늘려요(실제 비율 + 최소 길이).
 *       기둥은 늘 소실점에서 땅 점으로 가는 직선 위로 뻗어요. 화면 가운데에서는 곧게 위이고 길이는 약 높이(px)·sin 기울기예요.
 * 실패: 위에서 보기(기울기가 0보다 크지 않음·NaN), 높이가 유한하지 않거나 kPoleMinAltitudeM보다 낮음, 땅 점이 유한하지 않음,
 *       땅 점이나 꼭대기가 카메라 뒤, 꼭대기가 가상 카메라 높이 이상, 길이가 지도 높이보다 길거나 0이면 무효 {false, 0, 0}이에요.
 */
PoleOffset poleOffset(const MapCamera& camera, double groundX, double groundY, double latitudeDeg, double heightM, double minLength);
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
