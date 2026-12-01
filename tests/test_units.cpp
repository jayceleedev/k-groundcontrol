// [0.7.0 7.1.3 B1] specs/features/0.7.0-mission-code.md
#include <kgc/app/units/Units.h>
#include <QtTest>
#include <limits>
using kgc::app::units::distanceText;
using kgc::app::units::lengthNumber;
using kgc::app::units::positionText;
namespace {
constexpr double kNan = std::numeric_limits<double>::quiet_NaN();
}
class UnitsTest : public QObject {
    Q_OBJECT
private slots:
    /** B1: 거리·길이·좌표 글이 정한 모양이에요. */
    void test_B1_texts()
    {
        QCOMPARE(distanceText(258.5), QStringLiteral("259 m"));
        QCOMPARE(distanceText(999.4), QStringLiteral("999 m"));
        QCOMPARE(distanceText(999.6), QStringLiteral("1 km"));
        QCOMPARE(distanceText(1234), QStringLiteral("1.2 km"));
        QCOMPARE(distanceText(25000), QStringLiteral("25 km"));
        QCOMPARE(distanceText(kNan), QStringLiteral("—"));
        QCOMPARE(lengthNumber(50), QStringLiteral("50"));
        QCOMPARE(lengthNumber(30.46), QStringLiteral("30.5"));
        QCOMPARE(lengthNumber(30.04), QStringLiteral("30"));
        QCOMPARE(lengthNumber(121.92), QStringLiteral("121.9"));
        QCOMPARE(positionText(35.1587, 129.1604), QStringLiteral("35.158700, 129.160400"));
    }
};
QTEST_APPLESS_MAIN(UnitsTest)
#include "test_units.moc"
