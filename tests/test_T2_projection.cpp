// [0.7.0 7.2 T2] specs/features/0.7.0-mission-code.md
#include <kgc/map/Projection.h>
#include <QtTest>
#include <cmath>
#include <limits>
using kgc::map::MapCamera;
using kgc::map::MapFit;
using kgc::map::MapPoint;
using kgc::map::MapView;
using Points = QList<MapPoint>;
using Piece = QList<QPointF>;
using Pieces = QList<Piece>;
namespace {
constexpr double kNan = std::numeric_limits<double>::quiet_NaN();
// 화면 점의 여유(px), 각도의 여유(도), 확대의 여유예요.
constexpr double kPixel = 1e-3;
constexpr double kDegree = 1e-7;
constexpr double kZoom = 1e-9;
constexpr double kMinLength = 28;
// 벡터의 보기 W(기울기, 확대)예요. 가운데를 따로 적으면 그 값이에요.
MapView W(double tilt, double zoom, double lat = 35.1587, double lon = 129.1604)
{
    return {{1440, 1000, tilt, 20, zoom}, lat, lon};
}
// 벡터의 점들이에요. 높이가 없으면 NaN이에요.
MapPoint A(double height = kNan) { return {35.1587, 129.1604, height}; }
MapPoint B(double height = kNan) { return {35.1605, 129.1622, height}; }
MapPoint D(double height = kNan) { return {35.1570, 129.1550, height}; }
MapPoint E(double height = kNan) { return {35.1650, 129.1800, height}; }
MapPoint S(double height = kNan) { return {35.1400, 129.1604, height}; }
MapPoint U(double height = kNan) { return {35.1300, 129.1700, height}; }
MapPoint at(double lat, double lon, double height = kNan) { return {lat, lon, height}; }
bool same(QPointF actual, QPointF wanted) { return std::hypot(actual.x() - wanted.x(), actual.y() - wanted.y()) <= kPixel; }
QString words(QPointF point) { return QStringLiteral("(%1, %2)").arg(point.x(), 0, 'f', 4).arg(point.y(), 0, 'f', 4); }
QString words(const Pieces& pieces)
{
    QString text;
    for (const auto& piece : pieces) {
        text += QStringLiteral("[");
        for (const auto& point : piece) text += words(point);
        text += QStringLiteral("]");
    }
    return text;
}
}
class ProjectionTest : public QObject {
    Q_OBJECT
private slots:
    void test_T2_project_points_data()
    {
        QTest::addColumn<MapView>("view");
        QTest::addColumn<MapPoint>("point");
        QTest::addColumn<double>("minLength");
        QTest::addColumn<bool>("ahead");
        QTest::addColumn<QPointF>("ground");
        QTest::addColumn<QPointF>("top");
        const auto row = [](const char* name, const MapView& view, const MapPoint& point, double minLength, bool ahead,
                            QPointF ground, QPointF top) {
            QTest::newRow(name) << view << point << minLength << ahead << ground << top;
        };
        row("1", W(0, 17), A(50), kMinLength, true, {720, 500}, {720, 500});
        row("2", W(0, 17), B(50), kMinLength, true, {887.7722, 294.7870}, {887.7722, 294.7870});
        row("3", W(0, 17), S(50), kMinLength, true, {720, 2631.6670}, {720, 2631.6670});
        row("4", W(0, 2, 0, 0), at(89.9, 0), kMinLength, true, {720, -12}, {720, -12});
        row("5", W(45, 17), A(50), kMinLength, true, {720, 500}, {720, 463.3231});
        row("6", W(45, 17), B(50), kMinLength, true, {879.6047, 361.9565}, {881.5674, 325.3887});
        row("7", W(60, 17), D(120), kMinLength, true, {185.0177, 603.0007}, {172.4051, 489.6373});
        row("8", W(30, 15), E(50), kMinLength, true, {1162.6963, 349.2636}, {1169.4261, 322.0844});
        row("9", W(45, 17, 60, 10), at(60.001, 10.002, 50), kMinLength, true, {898.1329, 374.0391}, {901.7594, 313.7458});
        row("10", W(45, 15), B(10), kMinLength, true, {761.4132, 464.1814}, {761.8170, 436.1843});
        row("11", W(45, 15), B(10), 0, true, {761.4132, 464.1814}, {761.4394, 462.3700});
        row("12", W(45, 17), B(0.49), kMinLength, true, {879.6047, 361.9565}, {879.6047, 361.9565});
        row("13", W(45, 17), B(0.5), kMinLength, true, {879.6047, 361.9565}, {881.1054, 333.9968});
        row("14", W(45, 17), B(kNan), kMinLength, true, {879.6047, 361.9565}, {879.6047, 361.9565});
        row("15", W(60, 20), A(120), kMinLength, true, {720, 500}, {720, 500});
        row("16 W(60, 18)", W(60, 18), S(50), kMinLength, false, {0, 0}, {0, 0});
        row("16 W(45, 19)", W(45, 19), S(50), kMinLength, false, {0, 0}, {0, 0});
        row("17", W(45, 17, 0, 179.9999), at(0, -179.9999, 30), kMinLength, true, {738.6414, 500}, {738.8254, 472.0006});
    }
    /** T2 7.2.1: 점이 지도 부품과 같은 화면 자리로 옮겨지고, 기둥 꼭대기는 poleOffset과 같아요. */
    void test_T2_project_points()
    {
        QFETCH(MapView, view);
        QFETCH(MapPoint, point);
        QFETCH(double, minLength);
        QFETCH(bool, ahead);
        QFETCH(QPointF, ground);
        QFETCH(QPointF, top);
        const auto result = projectPoints(view, {point}, minLength);
        QCOMPARE(result.size(), 1);
        QCOMPARE(result.first().ahead, ahead);
        QVERIFY2(same(result.first().ground, ground), qPrintable(words(result.first().ground)));
        QVERIFY2(same(result.first().top, top), qPrintable(words(result.first().top)));
    }
    /** T2 7.2.1의 18: 빈 목록은 빈 목록이고, 여러 점은 차례 그대로 하나씩이에요. */
    void test_T2_project_list()
    {
        QCOMPARE(projectPoints(W(45, 17), {}, kMinLength).size(), 0);
        const Points points{A(), B(), D()};
        const auto result = projectPoints(W(0, 17), points, kMinLength);
        QCOMPARE(result.size(), 3);
        for (qsizetype index = 0; index < points.size(); ++index)
            QVERIFY(same(result[index].ground, projectPoints(W(0, 17), {points[index]}, kMinLength).first().ground));
        QVERIFY(same(result[0].ground, {720, 500}));
        QVERIFY(same(result[1].ground, {887.7722, 294.7870}));
        QVERIFY(same(result[2].ground, {216.6835, 693.8082}));
    }
    void test_T2_route_pieces_data()
    {
        QTest::addColumn<MapView>("view");
        QTest::addColumn<double>("margin");
        QTest::addColumn<Points>("points");
        QTest::addColumn<Pieces>("pieces");
        const auto row = [](const char* name, const MapView& view, double margin, const Points& points, const Pieces& pieces) {
            QTest::newRow(name) << view << margin << points << pieces;
        };
        row("1", W(0, 17), 64, {A(50), B(50), D(50)}, {{{720, 500}, {887.7722, 294.7870}, {216.6835, 693.8082}}});
        row("2", W(0, 17), 64, {A(), E(), B()}, {{{720, 500}, {1504, 191.7539}}, {{1504, 104.2252}, {887.7722, 294.7870}}});
        row("3", W(0, 17), 64, {at(35.1650, 129.1480), at(35.1520, 129.1740)}, {{{-64, 9.0956}, {1504, 968.0441}}});
        row("4", W(0, 17), 64, {E(), at(35.1700, 129.1900)}, {});
        row("5 점 하나", W(0, 17), 64, {A()}, {});
        row("5 점 없음", W(0, 17), 64, {}, {});
        row("6", W(0, 17), 64, {at(35.1650, 129.1400), at(35.1550, 129.1400)}, {});
        row("7", W(0, 17), 0, {A(), S()}, {{{720, 500}, {720, 1000}}});
        row("8", W(0, 17), 0, {A(), at(35.1587, 129.1640), at(35.1587, 129.1700), at(35.1587, 129.1600)},
            {{{720, 500}, {1055.5443, 500}, {1440, 500}}, {{1440, 500}, {682.7173, 500}}});
        row("9", W(0, 17, 0, 179.9999), 64, {at(0, 179.9990), at(0, -179.9990)}, {{{636.1139, 500}, {822.5274, 500}}});
        row("10", W(45, 17), 64, {A(50), B(50), D(50)}, {{{720, 463.3231}, {881.5674, 325.3887}, {183.9310, 607.3969}}});
        row("11", W(45, 15), 64, {A(10), B(10), D(10)}, {{{720, 472}, {761.8170, 436.1843}, {591.3601, 506.7087}}});
        row("12", W(60, 20), 64, {A(120), at(35.1590, 129.1604, 120)}, {{{720, 500}, {720, -64}}});
        row("13", W(45, 19), 64, {A(), U(), B()}, {{{720, 500}, {938.1623, 1064}}, {{1504, 400.9300}, {1277.0629, 18.1917}}});
        row("14", W(45, 19), 64, {A(50), U(100), B(50)},
            {{{720, 347.3699}, {1018.1654, 1064}}, {{1504, 176.5050}, {1344.6028, -64}}});
        row("15", W(45, 19), 64, {A(), S(), U(), B()}, {{{720, 500}, {720, 1064}}, {{1504, 400.9300}, {1277.0629, 18.1917}}});
        row("16", W(45, 19), 64, {S(), U()}, {});
        row("17", W(60, 20), 64, {A(120), U(120)}, {{{720, 500}, {1049.9924, 1064}}});
    }
    /** T2 7.2.2: 그린 꼭대기를 이은 선이 화면 테두리와 카메라 앞 평면에서 잘려 조각으로 나뉘어요. */
    void test_T2_route_pieces()
    {
        QFETCH(MapView, view);
        QFETCH(double, margin);
        QFETCH(Points, points);
        QFETCH(Pieces, pieces);
        const auto result = routePieces(view, points, kMinLength, margin);
        QCOMPARE(result.size(), pieces.size());
        for (qsizetype piece = 0; piece < pieces.size(); ++piece) {
            QVERIFY2(result[piece].size() == pieces[piece].size(), qPrintable(words(result)));
            for (qsizetype point = 0; point < pieces[piece].size(); ++point)
                QVERIFY2(same(result[piece][point], pieces[piece][point]), qPrintable(words(result)));
        }
    }
    void test_T2_ground_for_data()
    {
        QTest::addColumn<double>("tilt");
        QTest::addColumn<double>("zoom");
        QTest::addColumn<double>("lat");
        QTest::addColumn<double>("height");
        QTest::addColumn<QPointF>("top");
        QTest::addColumn<QPointF>("ground");
        const auto row = [](const char* name, double tilt, double zoom, double lat, double height, QPointF top, QPointF ground) {
            QTest::newRow(name) << tilt << zoom << lat << height << top << ground;
        };
        row("1", 45, 17, 35.1587, 50, {720, 463.3231}, {720, 500});
        row("2", 60, 17, 35.162697, 120, {1209.3084, 200.8759}, {1200, 300});
        row("3", 45, 15, 35.169376, 10, {1204.3731, 272.3436}, {1200, 300});
        row("4", 60, 19, 35.1587, 120, {720, 192.3427}, {720, 700});
        row("5", 45, 20, 35.1587, 50, {246.5151, 477.0986}, {300, 800});
        row("6", 60, 20, 35.1587, 60, {720, 272.9804}, {720, 800});
        row("7", 45, 17, 35.1587, 0.2, {400, 400}, {400, 400});
        row("8", 0, 17, 35.1587, 50, {400, 400}, {400, 400});
    }
    /** T2 7.2.3: 꼭대기가 그 점에 그려지는 땅 점을 찾고, 그 땅 점의 꼭대기를 다시 넣어도 같은 땅 점이에요. */
    void test_T2_ground_for()
    {
        QFETCH(double, tilt);
        QFETCH(double, zoom);
        QFETCH(double, lat);
        QFETCH(double, height);
        QFETCH(QPointF, top);
        QFETCH(QPointF, ground);
        const MapCamera camera{1440, 1000, tilt, 20, zoom};
        const auto found = groundFor(camera, top, lat, height, kMinLength);
        QVERIFY2(same(found, ground), qPrintable(words(found)));
        const auto offset = poleOffset(camera, ground.x(), ground.y(), lat, height, kMinLength);
        const auto back = groundFor(camera, ground + QPointF(offset.dx, offset.dy), lat, height, kMinLength);
        QVERIFY2(same(back, ground), qPrintable(words(back)));
    }
    void test_T2_fit_points_data()
    {
        QTest::addColumn<Points>("points");
        QTest::addColumn<QSizeF>("size");
        QTest::addColumn<double>("minZoom");
        QTest::addColumn<double>("maxZoom");
        QTest::addColumn<MapFit>("fit");
        const QSizeF wide(1440, 1000);
        const QSizeF narrow(400, 300);
        const auto row = [](const char* name, const Points& points, QSizeF size, double minZoom, double maxZoom, double lat,
                            double lon, double zoom) {
            QTest::newRow(name) << points << size << minZoom << maxZoom << MapFit{true, lat, lon, zoom};
        };
        row("1", {A()}, wide, 2, 17, 35.1587, 129.1604, 16);
        row("2", {A()}, wide, 2, 15, 35.1587, 129.1604, 15);
        row("3", {A(), A(), A()}, wide, 2, 17, 35.1587, 129.1604, 16);
        row("4 높이 NaN", {A(), B(), D()}, wide, 2, 17, 35.1587500188, 129.1586, 17);
        row("4 높이 500·50·5", {A(500), B(50), D(5)}, wide, 2, 17, 35.1587500188, 129.1586, 17);
        row("5", {A(), E(), S()}, wide, 2, 17, 35.1525009602, 129.1702, 15);
        row("6", {A(), E(), S()}, narrow, 2, 17, 35.1525009602, 129.1702, 12);
        row("7", {A(), E(), S()}, {150, 150}, 2, 17, 35.1525009602, 129.1702, 5);
        row("8", {at(0, 179.9), at(0, -179.9)}, wide, 2, 17, 0, 180, 13);
        row("8 거꾸로", {at(0, -179.9), at(0, 179.9)}, wide, 2, 17, 0, 180, 13);
        row("9", {at(0, 179.9), at(0, -179.5)}, wide, 2, 17, 0, -179.8, 11);
        row("10", {at(0, -60), at(0, 60), at(80, 0)}, narrow, 2.49, 17, 57.0451646733, 0, 2.49);
        row("11", {A(), at(35.1588, 129.1604)}, wide, 2, 17, 35.15875, 129.1604, 17);
        row("12", {A(), at(35.1687, 129.1604)}, wide, 2, 17, 35.1637001537, 129.1604, 16);
        row("13", {at(60, 10), at(61, 12)}, wide, 2, 17, 60.5038564255, 11, 9);
        row("14", {at(0, 0), at(0, 1)}, wide, 2, 17, 0, 0.5, 10);
        row("15", {at(89.9, 0), at(80, 1)}, wide, 2, 17, 82.9628967932, 0.5, 4);
        QTest::newRow("16") << Points{} << wide << 2.0 << 17.0 << MapFit{};
    }
    /** T2 7.2.4: 점들이 여백 80 안에 다 드는 가장 큰 정수 확대와 메르카토르 상자의 가운데예요. */
    void test_T2_fit_points()
    {
        QFETCH(Points, points);
        QFETCH(QSizeF, size);
        QFETCH(double, minZoom);
        QFETCH(double, maxZoom);
        QFETCH(MapFit, fit);
        const auto result = fitPoints(points, size.width(), size.height(), 80, minZoom, maxZoom);
        QCOMPARE(result.valid, fit.valid);
        if (!fit.valid) return;
        QVERIFY2(std::abs(result.centerLatDeg - fit.centerLatDeg) <= kDegree, qPrintable(QString::number(result.centerLatDeg, 'f', 10)));
        QVERIFY2(std::abs(std::remainder(result.centerLonDeg - fit.centerLonDeg, 360.0)) <= kDegree,
                 qPrintable(QString::number(result.centerLonDeg, 'f', 10)));
        QVERIFY(result.centerLonDeg >= -180 && result.centerLonDeg <= 180);
        QVERIFY2(std::abs(result.zoom - fit.zoom) <= kZoom, qPrintable(QString::number(result.zoom, 'f', 10)));
    }
};
QTEST_APPLESS_MAIN(ProjectionTest)
#include "test_T2_projection.moc"
