// [0.8.0 10.19] specs/features/0.8.0-addon-code.md
// [0.8.0 T19] specs/features/0.8.0-addon-code.md
#include "VehicleMaps.h"
#include <QtTest>
#include <cmath>
#include <limits>
using namespace kgc::addon;
using namespace kgc::vehicle::states;
using kgc::vehicle::firmware::VehicleClass;
namespace {
constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
// 맵이 기대와 키·형·값 모두 같은지 봐요. 키가 하나라도 더 있거나 빠지면 실패예요.
// 형도 봐요: QVariant의 ==는 false와 0.0을 같다고 보므로, 값만 견주면 bool이 수로 나가도 지나가요.
// 기대값이 NaN이면 실제도 NaN(double)이어야 해요.
void compareMap(const QVariantMap& actual, const QVariantMap& expected)
{
    QCOMPARE(actual.keys(), expected.keys());
    for (auto it = expected.cbegin(); it != expected.cend(); ++it) {
        const QVariant value = actual.value(it.key());
        const QString where = QStringLiteral("%1: %2 / %3").arg(it.key(), QString::fromLatin1(value.metaType().name()),
                                                                QString::fromLatin1(it.value().metaType().name()));
        QVERIFY2(value.metaType() == it.value().metaType(), qPrintable(where));
        const bool unknown = it.value().metaType() == QMetaType::fromType<double>() && std::isnan(it.value().toDouble());
        if (unknown) QVERIFY2(std::isnan(value.toDouble()), qPrintable(where));
        else QVERIFY2(value == it.value(), qPrintable(where));
    }
}
// 키마다 NaN인 맵이에요(모르는 수).
QVariantMap unknownNumbers(const QStringList& keys)
{
    QVariantMap map;
    for (const QString& key : keys) map.insert(key, kNaN);
    return map;
}
const QStringList kPositionKeys{"latDeg", "lonDeg", "altAmslM", "altRelM", "groundSpeedMs", "climbMs", "headingDeg",
                                "homeLatDeg", "homeLonDeg", "homeAltAmslM"};
}
class VehicleMapsTest : public QObject {
    Q_OBJECT
private slots:
    void test_T19_defaults_data();
    void test_T19_defaults();
    void test_T19_filled_bundles_data();
    void test_T19_filled_bundles();
    void test_T19_class_names_data();
    void test_T19_class_names();
    void test_T19_components();
};

void VehicleMapsTest::test_T19_defaults_data()
{
    QTest::addColumn<QVariantMap>("actual");
    QTest::addColumn<QVariantMap>("expected");
    QTest::newRow("linkMap") << linkMap(LinkBundle{})
                             << QVariantMap{{"connected", false}, {"lost", false}, {"lastMessageMs", -1.0}};
    QTest::newRow("armingMap") << armingMap(ArmingBundle{})
                               << QVariantMap{{"armed", false}, {"modeId", -1.0}, {"modeName", QString()}, {"systemStatus", -1.0}};
    QTest::newRow("attitudeMap") << attitudeMap(AttitudeBundle{}) << unknownNumbers({"rollDeg", "pitchDeg", "yawDeg"});
    QTest::newRow("positionMap") << positionMap(PositionBundle{}) << unknownNumbers(kPositionKeys);
    QVariantMap gps = unknownNumbers({"hdop"});
    gps.insert("fixType", -1.0);
    gps.insert("satellites", -1.0);
    QTest::newRow("gpsMap") << gpsMap(GpsBundle{}) << gps;
    QVariantMap battery = unknownNumbers({"voltageV", "currentA"});
    battery.insert("remainingPct", -1.0);
    QTest::newRow("batteryMap") << batteryMap(BatteryBundle{}) << battery;
    QTest::newRow("flightMap") << flightMap(FlightBundle{}) << QVariantMap{{"landedState", -1.0}, {"vtolState", -1.0}};
    QVariantMap target = unknownNumbers({"latDeg", "lonDeg", "altM", "orbitRadiusM", "orbitLatDeg", "orbitLonDeg"});
    target.insert("targetCount", 0.0);
    QTest::newRow("navTargetMap") << navTargetMap(NavTargetBundle{}) << target;
}

/** T19: 기본 묶음(생성자 그대로)을 옮긴 맵은 §10.19 표의 키만 있고, 값은 그 형(bool·double·글)과 기본값(false·−1·""·NaN·0)이에요. */
void VehicleMapsTest::test_T19_defaults()
{
    QFETCH(QVariantMap, actual);
    QFETCH(QVariantMap, expected);
    compareMap(actual, expected);
}

void VehicleMapsTest::test_T19_filled_bundles_data()
{
    QTest::addColumn<QVariantMap>("actual");
    QTest::addColumn<QVariantMap>("expected");
    ArmingBundle arming;
    arming.armed = true;
    arming.modeId = 4;
    arming.modeName = QStringLiteral("GUIDED");
    arming.systemStatus = 4;
    QTest::newRow("armingMap") << armingMap(arming)
                               << QVariantMap{{"armed", true}, {"modeId", 4.0}, {"modeName", QStringLiteral("GUIDED")}, {"systemStatus", 4.0}};
    PositionBundle position;
    position.latDeg = 35.1587;
    position.lonDeg = 129.1604;
    position.altRelM = 12.5;
    QVariantMap placed = unknownNumbers(kPositionKeys);
    placed.insert("latDeg", 35.1587);
    placed.insert("lonDeg", 129.1604);
    placed.insert("altRelM", 12.5);
    QTest::newRow("positionMap") << positionMap(position) << placed;
    // 칸마다 다른 값이라 voltageV와 currentA를 바꿔 옮기면 실패해요.
    BatteryBundle battery;
    battery.voltageV = 16.4;
    battery.currentA = 12.25;
    battery.remainingPct = 73;
    QTest::newRow("batteryMap") << batteryMap(battery)
                                << QVariantMap{{"voltageV", 16.4}, {"currentA", 12.25}, {"remainingPct", 73.0}};
    FlightBundle flight;
    flight.landedState = 2;
    flight.vtolState = 3;
    QTest::newRow("flightMap") << flightMap(flight) << QVariantMap{{"landedState", 2.0}, {"vtolState", 3.0}};
}

/** T19: 값이 있는 arming·position·battery·flight 묶음은 그 값이 bool·수(double)·글 그대로 제 키로 옮겨지고 나머지 위치 칸은 NaN으로 남아요
 * (battery·flight 줄은 칸마다 다른 값이라, 두 칸을 바꿔 옮기면 실패해요). */
void VehicleMapsTest::test_T19_filled_bundles()
{
    QFETCH(QVariantMap, actual);
    QFETCH(QVariantMap, expected);
    compareMap(actual, expected);
}

void VehicleMapsTest::test_T19_class_names_data()
{
    QTest::addColumn<VehicleClass>("value");
    QTest::addColumn<QString>("expected");
    QTest::newRow("Unknown") << VehicleClass::Unknown << "unknown";
    QTest::newRow("Multicopter") << VehicleClass::Multicopter << "multicopter";
    QTest::newRow("FixedWing") << VehicleClass::FixedWing << "fixedWing";
    QTest::newRow("Vtol") << VehicleClass::Vtol << "vtol";
    QTest::newRow("Other") << VehicleClass::Other << "other";
}

/** T19: 기체 종류 다섯은 플러그인이 보는 글 다섯으로 바뀌어요. */
void VehicleMapsTest::test_T19_class_names()
{
    QFETCH(VehicleClass, value);
    QFETCH(QString, expected);
    QCOMPARE(vehicleClassName(value), expected);
}

/** T19: 컴포넌트 묶음은 같은 차례의 {compid, type} 목록(수는 double)이 되고, 빈 묶음은 빈 목록이에요. */
void VehicleMapsTest::test_T19_components()
{
    ComponentsBundle bundle;
    bundle.compids = {100, 154};
    bundle.types = {30, 26};
    bundle.seenMs = {1000, 2000};
    const QVariantList list = componentsList(bundle);
    QCOMPARE(list.size(), 2);
    compareMap(list.at(0).toMap(), {{"compid", 100.0}, {"type", 30.0}});
    compareMap(list.at(1).toMap(), {{"compid", 154.0}, {"type", 26.0}});
    QVERIFY(componentsList(ComponentsBundle{}).isEmpty());
}

QTEST_APPLESS_MAIN(VehicleMapsTest)
#include "test_T19_vehicle_maps.moc"
