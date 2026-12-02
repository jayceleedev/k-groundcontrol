// [0.7.0 7.12 T12] specs/features/0.7.0-mission-code.md
#pragma once
#include "OverlayShapes.h"
#include <QStringList>
#include <QtTest>
#include <cmath>
#include <initializer_list>
#include <limits>
using kgc::mission::MarkState;
using kgc::mission::MissionEntry;
using kgc::mission::OverlayHandle;
using kgc::mission::OverlayInput;
using kgc::mission::OverlayMark;
using kgc::mission::OverlayShapes;
using kgc::mission::PlanPlace;
using kgc::mission::RowKind;
using kgc::mission::RowPlace;
using Points = QList<QPointF>;
using Pieces = QList<QList<QPointF>>;
inline constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
// 자리 표기 (위도, 경도, heightM, 경로, 끌기, 자동)예요. 모름은 기본 RowPlace예요.
inline RowPlace spot(double latDeg, double lonDeg, double heightM, bool onPath, bool draggable, bool automatic)
{
    return {true, latDeg, lonDeg, heightM, onPath, draggable, automatic};
}
// 표의 한 줄이에요: id, 명령, 프레임, param7, 종류, 자리.
struct Row { int id; std::uint16_t command; std::uint8_t frame; double param7; RowKind kind; RowPlace place; };
// 바탕(§7.12): 1440×1000, 시야각 20°, 확대 17, 가운데 (35.1587, 129.1604), 크기 {28, 60, 7, 64}, H는 가운데(고도 NaN)예요.
inline OverlayInput baseInput(double tiltDeg, double zoom = 17)
{
    OverlayInput input;
    input.view = {{1440, 1000, tiltDeg, 20, zoom}, 35.1587, 129.1604};
    input.sizes = {28, 60, 7, 64};
    input.home = PlanPlace{35.1587, 129.1604, kNaN};
    return input;
}
// 줄들을 초안·줄 종류·자리로 넣어요(MissionRows는 kinds만 읽어요).
inline OverlayInput inputOf(std::initializer_list<Row> rows, double tiltDeg, double zoom = 17)
{
    OverlayInput input = baseInput(tiltDeg, zoom);
    for (const Row& row : rows) {
        MissionEntry entry;
        entry.id = row.id;
        entry.item.command = row.command;
        entry.item.frame = row.frame;
        entry.item.param7 = row.param7;
        input.entries << entry;
        input.rows.kinds << row.kind;
        input.places << row.place;
    }
    return input;
}
// 목록 L(§7.12)이에요.
inline OverlayInput listL(double tiltDeg)
{
    return inputOf({{11, 22, 3, 50, RowKind::Takeoff, spot(35.1587, 129.1604, 50, true, false, true)},
                    {12, 16, 3, 50, RowKind::Waypoint, spot(35.1605, 129.1604, 50, true, true, false)},
                    {13, 16, 3, 70, RowKind::Waypoint, spot(35.1605, 129.1640, 70, true, true, false)},
                    {14, 16, 3, 50.5, RowKind::Waypoint, spot(35.1570, 129.1640, 50.5, true, true, false)},
                    {15, 20, 2, 0, RowKind::End, RowPlace{}}},
                   tiltDeg);
}
// 이름 붙인 점(§7.12)이에요.
inline const QPointF P1{720, 500}, P2{720, 294.7870}, P3{1055.5443, 294.7870}, P4{1055.5443, 693.8082};
inline const QPointF G1{720, 500}, G2{720, 361.9565}, G3{1039.2095, 361.9565}, G4{1072.5843, 644.0025};
inline const QPointF T1{720, 463.3231}, T2{720, 325.3887}, T3{1044.7322, 310.5086}, T4{1077.4280, 607.0258};
inline const QPointF h12{720, 397.3935}, h23{887.7722, 294.7870}, h34{1055.5443, 494.2976};
inline const QPointF H12{720, 394.3559}, H23{882.3661, 317.9487}, H34{1061.0801, 458.7672};
inline const Points a12{{727, 359.2466}, {720, 345.2466}, {713, 359.2466}};
inline const Points a23{{954.5919, 301.7870}, {968.5919, 294.7870}, {954.5919, 287.7870}};
inline const Points a34{{1048.5443, 575.0822}, {1055.5443, 589.0822}, {1062.5443, 575.0822}};
inline const Points b12{{727, 371.0104}, {720, 357.0104}, {713, 371.0104}};
inline const Points b23{{947.1349, 321.9881}, {960.7998, 314.3546}, {946.4941, 308.0028}};
inline const Points b34{{1060.5481, 517.8104}, {1069.0403, 530.9588}, {1074.4637, 516.2760}};
// 화면 px는 0.01 안이면 같아요.
inline bool samePoint(QPointF a, QPointF b) { return std::abs(a.x() - b.x()) <= 0.01 && std::abs(a.y() - b.y()) <= 0.01; }
inline bool samePoints(const Points& a, const Points& b)
{
    if (a.size() != b.size()) return false;
    for (qsizetype i = 0; i < a.size(); ++i)
        if (!samePoint(a.at(i), b.at(i))) return false;
    return true;
}
inline bool samePieces(const Pieces& a, const Pieces& b)
{
    if (a.size() != b.size()) return false;
    for (qsizetype i = 0; i < a.size(); ++i)
        if (!samePoints(a.at(i), b.at(i))) return false;
    return true;
}
inline QString describe(const Points& points)
{
    QStringList parts;
    for (const QPointF& point : points) parts << QStringLiteral("(%1, %2)").arg(point.x(), 0, 'f', 4).arg(point.y(), 0, 'f', 4);
    return QStringLiteral("[") + parts.join(QStringLiteral(" ")) + QStringLiteral("]");
}
inline QString describe(const Pieces& pieces)
{
    QStringList parts;
    for (const Points& piece : pieces) parts << describe(piece);
    return parts.join(QStringLiteral(" "));
}
template <typename T>
QList<T> fieldOf(const QList<OverlayMark>& marks, T OverlayMark::*member)
{
    QList<T> values;
    for (const OverlayMark& mark : marks) values << mark.*member;
    return values;
}
// 상태를 글자 N·S·C·F로, 참·거짓을 T·F로 이어 보여요.
inline QString statesOf(const QList<OverlayMark>& marks)
{
    QString text;
    for (const OverlayMark& mark : marks) text += QStringLiteral("NSCF").at(int(mark.state));
    return text;
}
inline QString flagsOf(const QList<OverlayMark>& marks, bool OverlayMark::*member)
{
    QString text;
    for (const OverlayMark& mark : marks) text += mark.*member ? QLatin1Char('T') : QLatin1Char('F');
    return text;
}
inline QString altitudesOf(const QList<OverlayMark>& marks)
{
    QStringList parts;
    for (const OverlayMark& mark : marks) parts << (std::isnan(mark.altitudeM) ? QStringLiteral("nan") : QString::number(mark.altitudeM));
    return parts.join(QLatin1Char(' '));
}
inline Points handleAts(const OverlayShapes& shapes)
{
    Points points;
    for (const OverlayHandle& handle : shapes.handles) points << handle.at;
    return points;
}
inline QList<int> handleIds(const OverlayShapes& shapes)
{
    QList<int> ids;
    for (const OverlayHandle& handle : shapes.handles) ids << handle.beforeId;
    return ids;
}
// 선 목록·점 목록 하나가 기대(뒤의 인자들이 조각·점)와 같은지 보고, 다르면 실제 값을 보여요.
#define T12_PIECES(actual, ...) QVERIFY2(samePieces(actual, Pieces{__VA_ARGS__}), qPrintable(describe(actual)))
#define T12_POINTS(actual, ...) QVERIFY2(samePoints(actual, Points{__VA_ARGS__}), qPrintable(describe(actual)))
