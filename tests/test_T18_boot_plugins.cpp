// [0.8.0 T18 2.2] specs/features/0.8.0-addon-code.md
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
        QTest::addColumn<QString>("githubHost");
        QTest::newRow("(없음)") << QStringList{} << false << QString();
        QTest::newRow("--no-plugins") << QStringList{"--no-plugins"} << true << QString();
        QTest::newRow("--github-host") << QStringList{"--github-host", "https://127.0.0.1:8443/"} << false
                                       << QStringLiteral("https://127.0.0.1:8443");
        QTest::newRow("--github-host 대문자 --no-plugins")
            << QStringList{"--github-host", "HTTPS://GH.Example:9443", "--no-plugins"} << true
            << QStringLiteral("https://gh.example:9443");
    }
    /** T18: --no-plugins는 명령줄로 켜지고, [0.8.2] --github-host는 --tile-host처럼 끝 "/" 없이 소문자로 다듬어져요.
     *  어느 인자로 시작하든 XHR 파일 읽기·쓰기 환경 둘이 지워지며 QML_DISK_CACHE는 aot, QML_FORCE_DISK_CACHE는
     *  지워져요(시험 전에 넷 다 켜 둔 채 parse를 불러요). */
    void test_T18_boot_plugins()
    {
        QFETCH(QStringList, arguments);
        QFETCH(bool, noPlugins);
        QFETCH(QString, githubHost);
        qputenv("QML_XHR_ALLOW_FILE_READ", "1");
        qputenv("QML_XHR_ALLOW_FILE_WRITE", "1");
        qputenv("QML_DISK_CACHE", "qmlc");
        qputenv("QML_FORCE_DISK_CACHE", "1");
        const auto options = BootOptions::parse(QStringList{"KGroundControl"} + arguments);
        QCOMPARE(options.noPlugins, noPlugins);
        QCOMPARE(options.githubHost, githubHost);
        QVERIFY(!qEnvironmentVariableIsSet("QML_XHR_ALLOW_FILE_READ"));
        QVERIFY(!qEnvironmentVariableIsSet("QML_XHR_ALLOW_FILE_WRITE"));
        QCOMPARE(qgetenv("QML_DISK_CACHE"), QByteArray("aot"));
        QVERIFY(!qEnvironmentVariableIsSet("QML_FORCE_DISK_CACHE"));
    }
    /** T18: [0.8.2] 꼴이 틀린 --github-host 값(http, 경로가 있음)은 parseTileHost가 값 없음으로 돌려줘요.
     *  parse는 그때 터미널에 오류를 내고 1로 끝나므로 프로세스를 끝내지 않는 이 함수만 봐요. */
    void test_T18_github_host_rejected()
    {
        QVERIFY(!BootOptions::parseTileHost(QStringLiteral("http://127.0.0.1:8443")));
        QVERIFY(!BootOptions::parseTileHost(QStringLiteral("https://h/api")));
    }
};
QTEST_GUILESS_MAIN(BootPluginsTest)
#include "test_T18_boot_plugins.moc"
