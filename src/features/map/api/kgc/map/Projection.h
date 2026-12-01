// [0.7.0 2.6 T2] specs/features/0.7.0-mission-code.md
// [0.6.1 5.2 T1] specs/features/0.6.1-map-tilt.md
#pragma once
#include <QList>
#include <QPointF>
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
/** 지도 부품 하나가 지금 보는 곳이에요. 방위는 늘 북쪽 위예요.
 * 입력: 없어요.
 * 출력: 카메라 값 camera와 화면 가운데의 위도 centerLatDeg·경도 centerLonDeg(도)예요.
 * 실패: 없어요.
 */
struct MapView { MapCamera camera; double centerLatDeg = 0; double centerLonDeg = 0; };
/** 지도에 그릴 점 하나예요.
 * 입력: 없어요.
 * 출력: 위도 latDeg·경도 lonDeg(도)와 홈 기준 높이 heightM(m)이에요. 높이가 NaN이거나 0.5 m보다 낮으면 땅이에요.
 * 실패: 없어요.
 */
struct MapPoint { double latDeg = 0; double lonDeg = 0; double heightM = 0; };
/** 점 하나의 화면 자리예요.
 * 입력: 없어요.
 * 출력: 땅 점이 카메라 앞인지 ahead, 땅 점의 화면 위치 ground, 기둥 꼭대기의 화면 위치 top(기둥이 없으면 땅 점)이에요.
 * 실패: 카메라 뒤면 ahead가 거짓이고 두 점은 (0, 0)이에요.
 */
struct ProjectedPoint { bool ahead = false; QPointF ground; QPointF top; };
/** 점들을 화면 자리로 옮겨요.
 * 입력: 보는 곳 view, 점 목록 points, 기둥의 최소 화면 길이 minLength(px)예요.
 * 출력: 점마다 하나, 차례 그대로예요. 땅 점은 Map.fromCoordinate와 같고 꼭대기는 poleOffset과 같아요.
 *       경도는 가운데에서 가까운 쪽으로 재요(날짜 변경선을 넘어도 이어져요).
 * 실패: 카메라 뒤의 점은 ahead가 거짓이에요.
 */
QList<ProjectedPoint> projectPoints(const MapView& view, const QList<MapPoint>& points, double minLength);
/** 점들의 그린 꼭대기를 이은 선을 화면 조각으로 나눠요.
 * 입력: 보는 곳 view, 점 목록 points, 기둥의 최소 화면 길이 minLength(px), 화면 밖으로 더 그릴 여백 margin(px)이에요.
 * 출력: 여백을 더한 화면 안에 남은 선의 조각들이에요. 카메라 뒤로 가는 선은 카메라 바로 앞에서 잘라요.
 * 실패: 점이 둘보다 적거나 남는 선이 없으면 빈 목록이에요.
 */
QList<QList<QPointF>> routePieces(const MapView& view, const QList<MapPoint>& points, double minLength, double margin);
/** 꼭대기가 화면의 그 점에 그려질 땅 점을 찾아요(꼭대기를 끌 때 땅 좌표를 구하는 데 써요).
 * 입력: 지도 카메라 camera, 꼭대기의 화면 위치 top, 그 점의 위도 latitudeDeg, 홈 기준 높이 heightM(m), 최소 화면 길이 minLength(px)예요.
 * 출력: 땅 점의 화면 위치예요. 위에서 보기이거나 기둥이 없는 높이면 top 그대로예요.
 * 실패: 기둥이 지도 높이에 가깝게 길면 다 맞추지 못한 마지막 값이에요.
 */
QPointF groundFor(const MapCamera& camera, QPointF top, double latitudeDeg, double heightM, double minLength);
/** 점들이 다 보이게 맞춘 보기예요.
 * 입력: 없어요.
 * 출력: 맞춤이 있는지 valid, 화면 가운데의 위도 centerLatDeg·경도 centerLonDeg(도), 확대 zoom이에요.
 * 실패: 점이 없으면 valid가 거짓이에요.
 */
struct MapFit { bool valid = false; double centerLatDeg = 0; double centerLonDeg = 0; double zoom = 0; };
/** 점들이 다 보이는 가운데와 정수 확대를 구해요(북쪽 위, 기울기 없음으로 셈해요).
 * 입력: 점 목록 points(높이는 보지 않아요), 지도 크기 width·height(px), 가장자리 여백 margin(px), 확대 범위 minZoom·maxZoom이에요.
 * 출력: 상자의 가운데와, 여백 안에 상자가 드는 가장 큰 정수 확대를 범위로 자른 값이에요. 상자의 크기가 0이면 확대 16을 잘라 써요.
 * 실패: 점이 없으면 valid가 거짓이에요.
 */
MapFit fitPoints(const QList<MapPoint>& points, double width, double height, double margin, double minZoom, double maxZoom);
}
