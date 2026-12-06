// [0.8.0 2.2 T18] specs/features/0.8.0-addon-code.md
// [0.8.0 2.2] specs/features/0.8.0-addon-code.md
// [0.5.0 S2 T8] specs/features/0.5.0-map.md
// [0.2.0 S3 S4] specs/features/0.2.0-fcflash.md
// [0.1.0 T8] specs/features/0.1.0-link.md
// [0.0.1 T1] specs/features/0.0.1-shell.md
#include <kgc/app/boot/BootOptions.h>
#include <QCommandLineParser>
#include <QDir>
#include <QSettings>
#include <QStandardPaths>
#include <QUrl>
namespace kgc::app::boot {
BootOptions BootOptions::parse(const QStringList& args)
{
    QSettings ini(QDir(QStandardPaths::writableLocation(QStandardPaths::AppConfigLocation))
                      .filePath("kgc.ini"), QSettings::IniFormat);
    QCommandLineParser parser;
    // 번역 목록에는 넣되, 번역기가 없는 부팅 단계에서는 한국어 원문을 보여 줘요.
    parser.addOption({"log-level", QT_TRANSLATE_NOOP("BootOptions", "로그 수준"), "level"});
    parser.addOption({"data-dir", QT_TRANSLATE_NOOP("BootOptions", "데이터 폴더"), "path"});
    parser.addOption({"extra-serial", QT_TRANSLATE_NOOP("BootOptions", "추가 시리얼 경로"), "path"});
    parser.addOption({"tile-host", QT_TRANSLATE_NOOP("BootOptions", "타일 서버 주소(시험용)"), "url"});
    // --github-host의 시험 서버도 이 인증서를 쓰므로 타일 서버만이 아니라 시험 서버 전부의 인증서예요.
    parser.addOption({"tile-ca",
        QT_TRANSLATE_NOOP("BootOptions", "시험 서버 인증서 PEM 파일(시험용, 이번 실행의 모든 HTTPS 요청에서 신뢰)"), "file"});
    parser.addOption({"github-host", QT_TRANSLATE_NOOP("BootOptions", "GitHub 대체 서버 주소(시험용)"), "url"});
    parser.addOption({"no-plugins", QT_TRANSLATE_NOOP("BootOptions", "플러그인 없이 시작")});
    parser.process(args);
    // 앱에서 환경을 만지는 곳은 여기 하나예요. 엔진이 생기기 전이라 플러그인 XHR의 파일 읽기·쓰기가 켜지지 않아요.
    qunsetenv("QML_XHR_ALLOW_FILE_READ");
    qunsetenv("QML_XHR_ALLOW_FILE_WRITE");
    // Qt는 소스 경로 + "c"의 번역된 코드를 가로채기 없이 먼저 찾아 돌려요. aot는 빌드에 넣은 것만 쓰고,
    // 두 값은 프로세스에서 한 번만 읽히므로 어떤 엔진보다 먼저 둬요.
    qputenv("QML_DISK_CACHE", "aot");
    qunsetenv("QML_FORCE_DISK_CACHE");
    BootOptions options;
    options.extraSerial = parser.values("extra-serial");
    options.noPlugins = parser.isSet("no-plugins");
    if (parser.isSet("tile-host")) {
        const auto value = parser.value("tile-host");
        const auto host = parseTileHost(value);
        if (!host)
            QCommandLineParser::showMessageAndExit(QCommandLineParser::MessageType::Error,
                QString(QT_TRANSLATE_NOOP("BootOptions", "타일 주소는 https://호스트[:포트] 형식 필요: %1")).arg(value), 1);
        options.tileHost = *host;
    }
    options.tileCa = parser.value("tile-ca");
    if (parser.isSet("github-host")) {
        const auto value = parser.value("github-host");
        const auto host = parseTileHost(value);
        if (!host)
            QCommandLineParser::showMessageAndExit(QCommandLineParser::MessageType::Error,
                QString(QT_TRANSLATE_NOOP("BootOptions", "GitHub 주소는 https://호스트[:포트] 형식 필요: %1")).arg(value), 1);
        options.githubHost = *host;
    }
    const auto levelName = parser.isSet("log-level") ? parser.value("log-level")
        : ini.value("log/level", "info").toString();
    const auto level = kgc::app::log::parseLogLevel(levelName);
    if (!level && parser.isSet("log-level"))
        QCommandLineParser::showMessageAndExit(QCommandLineParser::MessageType::Error,
            QString(QT_TRANSLATE_NOOP("BootOptions", "지원하지 않는 로그 수준: %1")).arg(levelName), 1);
    // 파일 오타 때문에 앱이 열리지 않는 일을 막도록 기본 수준으로 돌아가요.
    options.logLevel = level.value_or(kgc::app::log::LogLevel::Info);
    options.maxFileMB = qMax(1, ini.value("log/maxFileMB", 5).toInt());
    options.maxFiles = qMax(1, ini.value("log/maxFiles", 5).toInt());
    options.dataDir = parser.isSet("data-dir") ? parser.value("data-dir")
        : ini.value("paths/dataDir").toString();
    if (options.dataDir.isEmpty())
        options.dataDir = QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation);
    return options;
}
std::optional<QString> BootOptions::parseTileHost(const QString& value)
{
    const QUrl url(value, QUrl::StrictMode);
    const bool plainPath = url.path().isEmpty() || url.path() == u"/";
    if (!url.isValid() || url.scheme() != u"https" || url.host().isEmpty() || !plainPath || url.hasQuery()
        || url.hasFragment() || !url.userInfo().isEmpty())
        return std::nullopt;
    return url.adjusted(QUrl::RemovePath).toString();
}
void BootOptions::exitBadCertificate(const QString& path)
{
    // 번역기가 없는 부팅 단계라 다른 부팅 오류처럼 한국어 원문을 보여 줘요.
    QCommandLineParser::showMessageAndExit(QCommandLineParser::MessageType::Error,
        QString(QT_TRANSLATE_NOOP("BootOptions", "시험용 인증서 읽기 실패: %1")).arg(path), 1);
}
}
