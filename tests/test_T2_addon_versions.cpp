// [0.8.0 T2] specs/features/0.8.0-addon-code.md
#include "Versions.h"
#include <QtTest>
using namespace kgc::addon;
class AddonVersionsTest : public QObject {
    Q_OBJECT
private slots:
    void test_T2_api_compatible_data()
    {
        QTest::addColumn<QString>("plugin");
        QTest::addColumn<QString>("app");
        QTest::addColumn<int>("major");
        QTest::addColumn<int>("minor");
        QTest::addColumn<bool>("compatible");
        QTest::newRow("B1") << "1.0" << "1.0" << 1 << 0 << true;
        QTest::newRow("B2") << "1.0" << "1.1" << 1 << 0 << true;
        QTest::newRow("B3") << "1.1" << "1.1" << 1 << 1 << true;
        QTest::newRow("B4") << "1.2" << "1.1" << 1 << 2 << false;
        QTest::newRow("B5") << "2.0" << "1.1" << 2 << 0 << false;
        QTest::newRow("B6") << "0.9" << "1.1" << 0 << 9 << false;
        QTest::newRow("B7") << "1.10" << "1.1" << 1 << 10 << false;
        QTest::newRow("B8") << "1.9" << "1.10" << 1 << 9 << true;
        QTest::newRow("B9") << "1.10" << "1.9" << 1 << 10 << false;
        QTest::newRow("B10") << "1.1" << "1.0" << 1 << 1 << false;
        QTest::newRow("B11") << "0.0" << "0.0" << 0 << 0 << true;
    }
    /** T2: parseApiVersion은 "주.부"를 수 둘로 읽고(1.10은 1.1과 다름), apiCompatible은 앞자리가 같고
     *  플러그인의 부 번호가 앱의 것 이하일 때만 참이에요(B1~B11). */
    void test_T2_api_compatible()
    {
        QFETCH(QString, plugin);
        QFETCH(QString, app);
        QFETCH(int, major);
        QFETCH(int, minor);
        QFETCH(bool, compatible);
        const auto parsedPlugin = parseApiVersion(plugin);
        const auto parsedApp = parseApiVersion(app);
        QVERIFY(parsedPlugin.has_value());
        QVERIFY(parsedApp.has_value());
        QCOMPARE(parsedPlugin->major, major);
        QCOMPARE(parsedPlugin->minor, minor);
        QCOMPARE(apiCompatible(*parsedPlugin, *parsedApp), compatible);
    }
    void test_T2_newer_version_data()
    {
        QTest::addColumn<QString>("candidate");
        QTest::addColumn<QString>("installed");
        QTest::addColumn<bool>("newer");
        QTest::newRow("B12") << "2.1.0" << "2.0.0" << true;
        QTest::newRow("B13") << "2.0.0" << "2.0.0" << false;
        QTest::newRow("B14") << "1.10.0" << "1.9.0" << true;
        QTest::newRow("B15") << "1.9.0" << "1.10.0" << false;
        QTest::newRow("B16") << "2.0.0" << "10.0.0" << false;
        QTest::newRow("B17") << "1.0.1" << "1.0.0" << true;
        QTest::newRow("B18") << "1.0" << "0.9.0" << false;
        QTest::newRow("B19") << "2.0.0-rc1" << "1.0.0" << false;
        QTest::newRow("B20") << "1.0.0" << "bad" << false;
    }
    /** T2: newerVersion은 두 판이 모두 세 부분으로 읽힐 때만 수로 견주고, 읽히지 않는 판이 하나라도 있으면 거짓이에요(B12~B20). */
    void test_T2_newer_version()
    {
        QFETCH(QString, candidate);
        QFETCH(QString, installed);
        QFETCH(bool, newer);
        QCOMPARE(newerVersion(candidate, installed), newer);
    }
};
QTEST_APPLESS_MAIN(AddonVersionsTest)
#include "test_T2_addon_versions.moc"
