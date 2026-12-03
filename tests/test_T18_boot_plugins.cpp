// [0.8.0 T18] specs/features/0.8.0-addon-code.md
#include <kgc/app/boot/BootOptions.h>
#include <QStandardPaths>
#include <QtTest>
using kgc::app::boot::BootOptions;
class BootPluginsTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase()
    {
        // 사용자의 kgc.ini를 읽지 않게 시험용 폴더를 써요.
        QStandardPaths::setTestModeEnabled(true);
    }
    void test_T18_boot_plugins_data()
    {
        QTest::addColumn<QStringList>("arguments");
        QTest::addColumn<bool>("noPlugins");
        QTest::newRow("(없음)") << QStringList{} << false;
        QTest::newRow("--no-plugins") << QStringList{"--no-plugins"} << true;
    }
    /** T18: --no-plugins는 명령줄로 켜지고, 어느 인자로 시작하든 XHR 파일 읽기·쓰기 환경 둘이 지워지며
     *  QML_DISK_CACHE는 aot, QML_FORCE_DISK_CACHE는 지워져요(시험 전에 넷 다 켜 둔 채 parse를 불러요). */
    void test_T18_boot_plugins()
    {
        QFETCH(QStringList, arguments);
        QFETCH(bool, noPlugins);
        qputenv("QML_XHR_ALLOW_FILE_READ", "1");
        qputenv("QML_XHR_ALLOW_FILE_WRITE", "1");
        qputenv("QML_DISK_CACHE", "qmlc");
        qputenv("QML_FORCE_DISK_CACHE", "1");
        const auto options = BootOptions::parse(QStringList{"KGroundControl"} + arguments);
        QCOMPARE(options.noPlugins, noPlugins);
        QVERIFY(!qEnvironmentVariableIsSet("QML_XHR_ALLOW_FILE_READ"));
        QVERIFY(!qEnvironmentVariableIsSet("QML_XHR_ALLOW_FILE_WRITE"));
        QCOMPARE(qgetenv("QML_DISK_CACHE"), QByteArray("aot"));
        QVERIFY(!qEnvironmentVariableIsSet("QML_FORCE_DISK_CACHE"));
    }
};
QTEST_GUILESS_MAIN(BootPluginsTest)
#include "test_T18_boot_plugins.moc"
