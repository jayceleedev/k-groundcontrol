// [0.8.0 5.9 T14] specs/features/0.8.0-addon-code.md
#pragma once
#include <QGeoCoordinate>
#include <QList>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QVariantList>
namespace kgc::addon {
/** 검사를 지난 지도 도형 하나예요(원·선·다각형·표식).
 * 입력: parseShapes가 채워요.
 * 출력: kind("circle"·"line"·"polygon"·"marker"), 점(원은 가운데, 표식은 자리), 반지름(m), 선 색·채움 색(받은 글 그대로,
 *       빈 채움 = 채우지 않음), 선 굵기(px, 반올림), 표식 그림(플러그인 폴더 안 SVG의 file: 주소, 빈 주소 = 그림 없음)과 글이에요.
 * 실패: 없어요(검사에 걸린 항목은 만들지 않아요).
 */
struct Shape {
    QString kind;                           // circle line polygon marker
    QList<QGeoCoordinate> points;           // circle: 가운데, marker: 자리
    double radiusM = 0;
    QString color;                          // 약속한 Theme 색 이름 또는 #rrggbb·#aarrggbb, 그대로
    QString fill;                           // 빈 글 = 채우지 않음
    int width = 2;
    QUrl icon;                              // 빈 URL = 그림 없음
    QString text;
};
/** 한 번 읽은 결과예요.
 * 입력: parseShapes가 채워요.
 * 출력: 받은 도형(넣은 차례)과 문제(한 번에 많아야 하나, "Map shape %1: %2")예요.
 * 실패: 없어요.
 */
struct ShapeSet { QList<Shape> shapes; QStringList problems; };   // problems: 한 번에 많아야 하나
/** 플러그인의 MapShapes.shapes를 검사해 그릴 도형만 골라요(순수).
 * 입력: 플러그인이 준 목록(QML에서 온 맵·목록·수·글)과 그 플러그인 폴더(절대 경로)예요.
 * 출력: 항목마다 차례대로 검사해 지난 것은 shapes에, 처음 걸린 문제 하나는 problems에 둬요. 항목 번호(0부터) 200 이상,
 *       곧 201번째 항목부터는 보지 않아요(도형은 200개까지). fill·icon의 빈 글은 그 키가 없는 것과 같아요.
 * 실패: 잘못된 항목은 건너뛰고 나머지는 그대로 받아요. 문제의 말은 코드 스펙 5.9-2의 열두 가지예요(영어).
 */
ShapeSet parseShapes(const QVariantList& shapes, const QString& pluginFolder);
/** 도형 색 글이 약속한 Theme 색 이름(대소문자 그대로)이나 #rrggbb·#aarrggbb인지 봐요.
 * 입력: 색 글이에요.
 * 출력: 받을 수 있으면 참이에요.
 * 실패: 빈 글·다른 이름(red, mapShadow, transparent)·짧거나 긴 #글은 거짓이에요.
 */
bool shapeColourOk(const QString& colour);
}
