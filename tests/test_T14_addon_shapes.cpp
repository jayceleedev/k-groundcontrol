// [0.8.0 T14] specs/features/0.8.0-addon-code.md
#include "Shapes.h"
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>
#include <limits>
using namespace kgc::addon;
namespace {
QVariantMap point(double lat, double lon) { return {{QStringLiteral("lat"), lat}, {QStringLiteral("lon"), lon}}; }
QVariantMap home() { return point(35.1587, 129.1604); }
// 키·값 짝으로 도형 맵 하나를 만들어요.
QVariantMap item(std::initializer_list<std::pair<QString, QVariant>> pairs)
{
    QVariantMap map;
    for (const auto& [key, value] : pairs) map.insert(key, value);
    return map;
}
QVariantMap circleS1() { return item({{"kind", "circle"}, {"center", home()}, {"radiusM", 120}}); }
QVariantMap markerS1() { return item({{"kind", "marker"}, {"at", home()}, {"icon", "icon.svg"}, {"text", "H"}, {"color", "ink"}}); }
QVariantMap circleRadius(const QVariant& radius) { return item({{"kind", "circle"}, {"center", home()}, {"radiusM", radius}}); }
QVariantMap circleColour(const QString& colour) { return item({{"kind", "circle"}, {"center", home()}, {"radiusM", 120}, {"color", colour}}); }
QVariantMap lineWidth(double width) { return item({{"kind", "line"}, {"path", QVariantList{home(), point(35.16, 129.17)}}, {"width", width}}); }
QVariantMap markerIcon(const QString& icon) { return item({{"kind", "marker"}, {"at", home()}, {"icon", icon}}); }
QVariantList repeated(const QVariant& value, int count)
{
    QVariantList list;
    for (int i = 0; i < count; ++i) list.append(value);
    return list;
}
// 기대 글의 점이에요("lat,lon", 소수 여섯 자리): home, {35.16, 129.17}, {35.17, 129.16}.
const QString kHomeAt = QStringLiteral("35.158700,129.160400");
const QString kEastAt = QStringLiteral("35.160000,129.170000");
const QString kNorthAt = QStringLiteral("35.170000,129.160000");
// 받은 도형 한 줄의 기대 글이에요: 종류, [받은 점을 차례대로], 나머지(반지름·굵기·색·채움·그림·글).
QString shapeText(const QString& kind, const QStringList& points, const QString& rest)
{
    return kind + QStringLiteral(" [") + points.join(QLatin1Char(' ')) + QStringLiteral("] ") + rest;
}
QString circleS1Text() { return shapeText("circle", {kHomeAt}, "r120 w2 accent fill= icon= text="); }
QString bareMarkerText() { return shapeText("marker", {kHomeAt}, "r0 w2 accent fill= icon= text="); }
}
class AddonShapesTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void test_T14_parse_shapes_data();
    void test_T14_parse_shapes();
    void test_T14_shape_colour_data();
    void test_T14_shape_colour();
private:
    void shapeRowsPlaces();
    void shapeRowsLooks();
    void shapeRowsEdges();
    // 받은 도형을 한 줄 글로 줄여 견줘요: 종류, 점(차례대로), 반지름, 굵기, 색, 채움, 그림 주소, 글.
    QString describe(const Shape& shape) const;
    QTemporaryDir dir_;
    QString folder_;
};

void AddonShapesTest::initTestCase()
{
    // 표식 그림 규칙(폴더 안 .svg 파일)을 보려고 icon.svg, img/arrow.SVG, note.txt를 둬요.
    QVERIFY(dir_.isValid());
    folder_ = dir_.path();
    QVERIFY(QDir(folder_).mkpath(QStringLiteral("img")));
    for (const QString& name : {QStringLiteral("icon.svg"), QStringLiteral("img/arrow.SVG"), QStringLiteral("note.txt")}) {
        QFile file(folder_ + QLatin1Char('/') + name);
        QVERIFY(file.open(QIODevice::WriteOnly));
        file.write("<svg xmlns=\"http://www.w3.org/2000/svg\"/>");
    }
}

QString AddonShapesTest::describe(const Shape& shape) const
{
    QStringList points;
    for (const QGeoCoordinate& at : shape.points)
        points.append(QStringLiteral("%1,%2").arg(at.latitude(), 0, 'f', 6).arg(at.longitude(), 0, 'f', 6));
    // 그림은 주소 전체를 견줘요: 시험 폴더의 file: 주소 앞부분만 <folder>로 줄이므로 폴더 밖이나 상대 경로의 주소는 그대로 드러나요.
    QString icon = shape.icon.toString();
    const QString base = QUrl::fromLocalFile(folder_).toString() + QLatin1Char('/');
    if (icon.startsWith(base)) icon = QStringLiteral("<folder>/") + icon.sliced(base.size());
    return QStringLiteral("%1 [%2] r%3 w%4 %5 fill=%6 icon=%7 text=%8")
        .arg(shape.kind, points.join(QLatin1Char(' ')))
        .arg(shape.radiusM)
        .arg(shape.width)
        .arg(shape.color, shape.fill, icon, shape.text);
}

void AddonShapesTest::test_T14_parse_shapes_data()
{
    QTest::addColumn<QVariantList>("input");
    QTest::addColumn<QStringList>("shapes");
    QTest::addColumn<QStringList>("problems");
    shapeRowsPlaces();
    shapeRowsLooks();
    shapeRowsEdges();
}

// S1~S11, S34: 좋은 네 도형, 항목 꼴, 반지름, 자리, 점 수예요.
void AddonShapesTest::shapeRowsPlaces()
{
    const QString badRadius = QStringLiteral("Map shape 0: bad radius");
    const QVariantMap line = item({{"kind", "line"}, {"path", QVariantList{home(), point(35.16, 129.17)}}, {"color", "#ff0000"}, {"width", 3.4}});
    const QVariantMap polygon = item({{"kind", "polygon"}, {"path", QVariantList{home(), point(35.16, 129.17), point(35.17, 129.16)}},
                                      {"color", "warn"}, {"fill", "#4000ff00"}});
    QTest::newRow("S1") << QVariantList{circleS1(), line, polygon, markerS1()}
                        << QStringList{circleS1Text(), shapeText("line", {kHomeAt, kEastAt}, "r0 w3 #ff0000 fill= icon= text="),
                                       shapeText("polygon", {kHomeAt, kEastAt, kNorthAt}, "r0 w2 warn fill=#4000ff00 icon= text="),
                                       shapeText("marker", {kHomeAt}, "r0 w2 ink fill= icon=<folder>/icon.svg text=H")}
                        << QStringList{};
    QTest::newRow("S2") << QVariantList{5} << QStringList{} << QStringList{"Map shape 0: not an object"};
    QTest::newRow("S3") << QVariantList{item({{"kind", "square"}})} << QStringList{} << QStringList{"Map shape 0: unknown kind"};
    QTest::newRow("S4") << QVariantList{circleRadius(0)} << QStringList{} << QStringList{badRadius};
    QTest::newRow("S5") << QVariantList{circleRadius(100000)} << QStringList{shapeText("circle", {kHomeAt}, "r100000 w2 accent fill= icon= text=")}
                        << QStringList{};
    QTest::newRow("S6") << QVariantList{circleRadius(100000.5)} << QStringList{} << QStringList{badRadius};
    QTest::newRow("S34") << QVariantList{circleRadius(std::numeric_limits<double>::quiet_NaN())} << QStringList{} << QStringList{badRadius};
    QTest::newRow("S7") << QVariantList{item({{"kind", "marker"}, {"at", point(91, 0)}})} << QStringList{}
                        << QStringList{"Map shape 0: bad coordinate"};
    QTest::newRow("S9") << QVariantList{item({{"kind", "marker"}, {"at", item({{"lat", "35"}, {"lon", 129}})}})} << QStringList{}
                        << QStringList{"Map shape 0: bad coordinate"};
    QTest::newRow("S8") << QVariantList{item({{"kind", "marker"}, {"at", point(0, -180)}})}
                        << QStringList{shapeText("marker", {"0.000000,-180.000000"}, "r0 w2 accent fill= icon= text=")} << QStringList{};
    QTest::newRow("S10") << QVariantList{item({{"kind", "line"}, {"path", QVariantList{home()}}})} << QStringList{}
                         << QStringList{"Map shape 0: bad path"};
    QTest::newRow("S11") << QVariantList{item({{"kind", "polygon"}, {"path", QVariantList{home(), point(35.16, 129.17)}}})} << QStringList{}
                         << QStringList{"Map shape 0: bad path"};
}

// S12~S33, S35: 굵기, 색, 채움, 그림, 글, 첫 문제 하나, 개수·점 한도, 빠진 키와 모르는 키예요.
void AddonShapesTest::shapeRowsLooks()
{
    QTest::newRow("S12") << QVariantList{lineWidth(0.5)} << QStringList{} << QStringList{"Map shape 0: bad width"};
    QTest::newRow("S14") << QVariantList{lineWidth(11)} << QStringList{} << QStringList{"Map shape 0: bad width"};
    QTest::newRow("S13") << QVariantList{lineWidth(10)} << QStringList{shapeText("line", {kHomeAt, kEastAt}, "r0 w10 accent fill= icon= text=")}
                         << QStringList{};
    QTest::newRow("S33") << QVariantList{lineWidth(1.5), lineWidth(2.5)}
                         << QStringList{shapeText("line", {kHomeAt, kEastAt}, "r0 w2 accent fill= icon= text="),
                                        shapeText("line", {kHomeAt, kEastAt}, "r0 w3 accent fill= icon= text=")}
                         << QStringList{};
    for (const QString& bad : {QStringLiteral("#abc"), QStringLiteral("red"), QStringLiteral("Accent")})
        QTest::newRow(qPrintable(QStringLiteral("S15-S17 %1").arg(bad))) << QVariantList{circleColour(bad)} << QStringList{}
                                                                         << QStringList{"Map shape 0: bad colour"};
    QTest::newRow("S18") << QVariantList{circleColour(QStringLiteral("#80FFaa00"))}
                         << QStringList{shapeText("circle", {kHomeAt}, "r120 w2 #80FFaa00 fill= icon= text=")} << QStringList{};
    QTest::newRow("S19") << QVariantList{item({{"kind", "polygon"}, {"path", QVariantList{home(), point(35.16, 129.17), point(35.17, 129.16)}},
                                               {"fill", "mapShadow"}})}
                         << QStringList{} << QStringList{"Map shape 0: bad fill"};
    QTest::newRow("S20") << QVariantList{markerIcon(QStringLiteral("img/arrow.SVG"))}
                         << QStringList{shapeText("marker", {kHomeAt}, "r0 w2 accent fill= icon=<folder>/img/arrow.SVG text=")} << QStringList{};
    for (const QString& bad : {QStringLiteral("note.txt"), QStringLiteral("../x.svg"), QStringLiteral("/etc/x.svg"), QStringLiteral("missing.svg"),
                               QStringLiteral("C:/x.svg"), QStringLiteral("img\\arrow.SVG")})
        QTest::newRow(qPrintable(QStringLiteral("S21-S26 %1").arg(bad))) << QVariantList{markerIcon(bad)} << QStringList{}
                                                                         << QStringList{"Map shape 0: bad icon"};
    QTest::newRow("S27") << QVariantList{item({{"kind", "marker"}, {"at", home()}, {"text", 5}})} << QStringList{}
                         << QStringList{"Map shape 0: bad text"};
    QTest::newRow("S28") << QVariantList{item({{"kind", "x"}}), circleRadius(-1), circleS1()}
                         << QStringList{circleS1Text()} << QStringList{"Map shape 0: unknown kind"};
    const QVariant bare = item({{"kind", "marker"}, {"at", home()}});
    QStringList twoHundred;
    for (int i = 0; i < 200; ++i) twoHundred.append(bareMarkerText());
    QTest::newRow("S29") << repeated(bare, 201) << twoHundred << QStringList{"Map shape 200: more than 200 shapes"};
    QTest::newRow("S30") << QVariantList{item({{"kind", "line"}, {"path", repeated(home(), 4999)}}), circleS1(), markerS1()}
                         << QStringList{shapeText("line", QStringList(4999, kHomeAt), "r0 w2 accent fill= icon= text="), circleS1Text()}
                         << QStringList{"Map shape 2: more than 5000 points"};
    QTest::newRow("S31") << QVariantList{item({{"kind", "line"}, {"path", repeated(home(), 5001)}}), bare}
                         << QStringList{bareMarkerText()} << QStringList{"Map shape 0: more than 5000 points"};
    QTest::newRow("S32") << QVariantList{item({{"kind", "polygon"}, {"path", QVariantList{home(), point(35.16, 129.17), point(35.17, 129.16)}}}), bare}
                         << QStringList{shapeText("polygon", {kHomeAt, kEastAt, kNorthAt}, "r0 w2 accent fill= icon= text="), bareMarkerText()}
                         << QStringList{};
    QTest::newRow("S35") << QVariantList{item({{"kind", "marker"}, {"at", home()}, {"size", 9}, {"onClick", "x"}})}
                         << QStringList{bareMarkerText()} << QStringList{};
}

// S36~S49: 빈 fill·icon, 자리의 경계(±90·±180·NaN·무한), 굵기 하한, 그림 경로의 "..", 그 종류에 없는 키, 수 자리의 참거짓,
// 경로 안의 나쁜 점, 검사 차례(자리가 반지름보다 먼저), 종류의 대소문자예요.
void AddonShapesTest::shapeRowsEdges()
{
    const QStringList badCoordinate{QStringLiteral("Map shape 0: bad coordinate")};
    const auto markerAt = [](const QVariant& at) { return QVariant(item({{"kind", "marker"}, {"at", at}})); };
    const QVariantList triangle{home(), point(35.16, 129.17), point(35.17, 129.16)};
    const QVariantList twoPoints{home(), point(35.16, 129.17)};
    QTest::newRow("S36") << QVariantList{item({{"kind", "polygon"}, {"path", triangle}, {"fill", ""}})}
                         << QStringList{shapeText("polygon", {kHomeAt, kEastAt, kNorthAt}, "r0 w2 accent fill= icon= text=")} << QStringList{};
    QTest::newRow("S37") << QVariantList{markerIcon(QStringLiteral(""))} << QStringList{bareMarkerText()} << QStringList{};
    QTest::newRow("S38") << QVariantList{markerAt(point(90, 0)), markerAt(point(-90, 180))}
                         << QStringList{shapeText("marker", {"90.000000,0.000000"}, "r0 w2 accent fill= icon= text="),
                                        shapeText("marker", {"-90.000000,180.000000"}, "r0 w2 accent fill= icon= text=")}
                         << QStringList{};
    QTest::newRow("S39") << QVariantList{markerAt(point(-91, 0))} << QStringList{} << badCoordinate;
    QTest::newRow("S40") << QVariantList{markerAt(point(0, -181))} << QStringList{} << badCoordinate;
    const double nan = std::numeric_limits<double>::quiet_NaN();
    const double inf = std::numeric_limits<double>::infinity();
    QTest::newRow("S41 lat NaN") << QVariantList{markerAt(point(nan, 0))} << QStringList{} << badCoordinate;
    QTest::newRow("S41 lon NaN") << QVariantList{markerAt(point(0, nan))} << QStringList{} << badCoordinate;
    QTest::newRow("S41 lat inf") << QVariantList{markerAt(point(inf, 0))} << QStringList{} << badCoordinate;
    QTest::newRow("S41 lon -inf") << QVariantList{markerAt(point(0, -inf))} << QStringList{} << badCoordinate;
    QTest::newRow("S42") << QVariantList{lineWidth(1)} << QStringList{shapeText("line", {kHomeAt, kEastAt}, "r0 w1 accent fill= icon= text=")}
                         << QStringList{};
    QTest::newRow("S43") << QVariantList{markerIcon(QStringLiteral("img/../icon.svg"))} << QStringList{} << QStringList{"Map shape 0: bad icon"};
    QTest::newRow("S44") << QVariantList{item({{"kind", "line"}, {"path", twoPoints}, {"fill", "mapShadow"}}),
                                         item({{"kind", "line"}, {"path", twoPoints}, {"fill", "#4000ff00"}})}
                         << QStringList(2, shapeText("line", {kHomeAt, kEastAt}, "r0 w2 accent fill= icon= text=")) << QStringList{};
    QTest::newRow("S45") << QVariantList{item({{"kind", "marker"}, {"at", home()}, {"width", 11}}), item({{"kind", "marker"}, {"at", home()}, {"width", 5}})}
                         << QStringList(2, bareMarkerText()) << QStringList{};
    QTest::newRow("S46 radiusM true") << QVariantList{circleRadius(true)} << QStringList{} << QStringList{"Map shape 0: bad radius"};
    QTest::newRow("S46 width true") << QVariantList{item({{"kind", "line"}, {"path", twoPoints}, {"width", true}})} << QStringList{}
                                    << QStringList{"Map shape 0: bad width"};
    QTest::newRow("S46 lat true") << QVariantList{markerAt(item({{"lat", true}, {"lon", 129}}))} << QStringList{} << badCoordinate;
    QTest::newRow("S46 lon false") << QVariantList{markerAt(item({{"lat", 35}, {"lon", false}}))} << QStringList{} << badCoordinate;
    QTest::newRow("S47 line") << QVariantList{item({{"kind", "line"}, {"path", QVariantList{home(), point(91, 0)}}})} << QStringList{} << badCoordinate;
    QTest::newRow("S47 polygon") << QVariantList{item({{"kind", "polygon"}, {"path", QVariantList{home(), point(35.16, 129.17), 5}}})} << QStringList{}
                                 << badCoordinate;
    QTest::newRow("S48") << QVariantList{item({{"kind", "circle"}, {"center", point(91, 0)}, {"radiusM", 0}})} << QStringList{} << badCoordinate;
    QTest::newRow("S49") << QVariantList{item({{"kind", "Circle"}, {"center", home()}, {"radiusM", 120}}),
                                         item({{"kind", "Line"}, {"path", twoPoints}}), item({{"kind", "Polygon"}, {"path", triangle}}),
                                         item({{"kind", "MARKER"}, {"at", home()}})}
                         << QStringList{} << QStringList{"Map shape 0: unknown kind"};
}

/** T14: 도형 읽기는 모양 넷(원·선·다각형·표식), 색 이름·#rrggbb·#aarrggbb, 한도(200개·5000점·반지름 100 000 m·굵기 1~10 px,
 *  |lat| ≤ 90·|lon| ≤ 180), 폴더 안 .svg 그림을 받고, 잘못된 항목은 건너뛰며 문제는 한 번에 첫 하나만 남겨요(코드 스펙 §10.14 S1~S49).
 *  빈 fill·icon은 키가 없는 것과 같고, 그 종류에 없는 키(선의 fill, 표식의 width)는 보지 않으며, 종류는 대소문자를 가려요.
 *  받은 도형은 넣은 좌표를 차례대로, 그림은 폴더/파일의 file: 주소 그대로 지녀요. */
void AddonShapesTest::test_T14_parse_shapes()
{
    QFETCH(QVariantList, input);
    QFETCH(QStringList, shapes);
    QFETCH(QStringList, problems);
    const ShapeSet set = parseShapes(input, folder_);
    QStringList got;
    for (const Shape& shape : set.shapes) got.append(describe(shape));
    QCOMPARE(got, shapes);
    QCOMPARE(set.problems, problems);
}

void AddonShapesTest::test_T14_shape_colour_data()
{
    QTest::addColumn<QString>("colour");
    QTest::addColumn<bool>("ok");
    for (const char* good : {"accent", "addonInk", "okSoft", "#000000", "#ABCDEF", "#FFffFF00"}) QTest::newRow(good) << QString::fromLatin1(good) << true;
    for (const char* bad : {"", "Accent", "red", "#abc", "#1234567", "mapShadow", "transparent"})
        QTest::newRow(qPrintable(QStringLiteral("not %1").arg(QString::fromLatin1(bad)))) << QString::fromLatin1(bad) << false;
}

/** T14: 도형 색은 약속한 Theme 색 이름 24개(대소문자 그대로, okSoft 포함)나 #rrggbb·#aarrggbb(16진 글자는 대소문자 모두)만이에요
 *  (코드 스펙 §10.14 shapeColourOk). */
void AddonShapesTest::test_T14_shape_colour()
{
    QFETCH(QString, colour);
    QFETCH(bool, ok);
    QCOMPARE(shapeColourOk(colour), ok);
}

QTEST_APPLESS_MAIN(AddonShapesTest)
#include "test_T14_addon_shapes.moc"
