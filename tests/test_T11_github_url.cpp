// [0.8.3 T88] specs/features/0.8.3-addon-search.md
// [0.8.0 2.3b 7.5] specs/features/0.8.0-addon-code.md
// [0.8.0 T11] specs/features/0.8.0-addon-code.md
#include "Constants.h"
#include "GithubClient.h"
#include "GithubUrl.h"
#include "RateLimit.h"
#include "UpdateCheck.h"
#include <QtTest>
using namespace kgc::addon;
using kgc::app::net::HttpError;
namespace {
QString pastedText(const QString& text)
{
    static const QStringList failures{"Empty", "NotGithub", "UserInfo", "Port", "BadPath", "BadOwner", "BadRepo"};
    const auto repo = parseGithubUrl(text);
    if (!repo) return QStringLiteral("refused ") + failures.at(static_cast<int>(repo.error()));
    const QString names = repo->owner + u'/' + repo->repo;
    return repo->pastedRef.isEmpty() ? names : names + QStringLiteral(", ref \"%1\"").arg(repo->pastedRef);
}
QString outcomeName(GithubOutcome outcome)
{
    static const QStringList names{"Ok", "NoRelease", "NotFound", "Limited", "Outdated", "TooLarge", "Failed"};
    return names.at(static_cast<int>(outcome));
}
// 업데이트 확인 벡터의 서버 답이에요(상태 0 = 묻지 않음, 403·429는 x-ratelimit-remaining 0인 한도).
struct Server {
    int latest = 0; QString tag; int repo = 0; QString branch; int head = 0; QString sha; int raw = 0;
    QString rawId = QStringLiteral("vehicle-glance"); QString rawVersion; QString rawApi = QStringLiteral("1.1"); bool rawJson = true;
};
struct CheckRow { const char* name; QString kind; QString ref; Server server; QString calls; QString result; };
const QString kA(40, u'a');
const QString kB(40, u'b');
const QList<CheckRow> kCheckRows{
    {"I1", "release", "v1.2.0", {.latest = 200, .tag = "v1.2.0"}, "L", "UpToDate"},
    {"I2", "release", "v1.2.0", {.latest = 200, .tag = "v1.3.0", .raw = 200, .rawVersion = "1.3.0"}, "L, P@v1.3.0",
     "Available 1.3.0, compatible yes, release v1.3.0"},
    {"I3", "release", "v1.2.0", {.latest = 200, .tag = "v1.3.0", .raw = 200, .rawVersion = "1.3.0", .rawApi = "1.2"}, "L, P@v1.3.0",
     "Available 1.3.0, compatible no, release v1.3.0"},
    {"I4", "release", "v1.2.0", {.latest = 200, .tag = "v1.2.1-docs", .raw = 200, .rawVersion = "1.2.0"}, "L, P@v1.2.1-", "UpToDate"},
    {"I5", "release", "v1.2.0", {.latest = 200, .tag = "v2.0.0", .raw = 200, .rawId = "other-id", .rawVersion = "2.0.0"}, "L, P@v2.0.0",
     "FailedId"},
    {"I6", "release", "v1.2.0", {.latest = 200, .tag = "v1.3.0", .raw = 404}, "L, P@v1.3.0", "Failed"},
    {"I7", "release", "v1.2.0", {.latest = 200, .tag = "v1.3.0", .raw = 200, .rawJson = false}, "L, P@v1.3.0", "Failed"},
    {"I8", "release", "v1.2.0", {.latest = 404}, "L", "Failed"},
    {"I9", "release", "v1.2.0", {.latest = 403}, "L", "Limited"},
    {"I10", "release", "v1.2.0", {.latest = 410}, "L", "Failed"},
    {"I11", "branch", "main", {.latest = 404, .repo = 200, .branch = "main", .head = 200, .sha = kA}, "L, R, H(main)", "UpToDate"},
    {"I12", "branch", "main", {.latest = 404, .repo = 200, .branch = "main", .head = 200, .sha = kB, .raw = 200, .rawVersion = "1.2.1"},
     "L, R, H(main), P@bbbbbbb", "Available 1.2.1, compatible yes, branch main bbbbbbb"},
    {"I13", "branch", "main", {.latest = 404, .repo = 200, .branch = "trunk", .head = 200, .sha = kB, .raw = 200, .rawVersion = "1.2.1"},
     "L, R, H(trunk), P@bbbbbbb", "Available 1.2.1, compatible yes, branch trunk bbbbbbb"},
    {"I14", "branch", "main", {.latest = 404, .repo = 200, .branch = "main", .head = 200, .sha = kB, .raw = 200, .rawVersion = "1.2.0"},
     "L, R, H(main), P@bbbbbbb", "UpToDate"},
    {"I15", "branch", "main", {.latest = 200, .tag = "v1.3.0", .raw = 200, .rawVersion = "1.3.0"}, "L, P@v1.3.0",
     "Available 1.3.0, compatible yes, release v1.3.0, source changes to release"},
    {"I16", "branch", "main", {.latest = 200, .tag = "v1.0.0", .raw = 200, .rawVersion = "1.0.0"}, "L, P@v1.0.0", "UpToDate"},
    {"I17", "branch", "main", {.latest = 404, .repo = 404}, "L, R", "Failed"},
    {"I18", "branch", "main", {.latest = 404, .repo = 200, .branch = "main", .head = 429}, "L, R, H(main)", "Limited"},
    {"I19", "branch", "main", {.latest = 404, .repo = 200, .branch = "main", .head = 409}, "L, R, H(main)", "Failed"},
};
// 서버의 상태를 GithubClient가 하듯 결과 판정으로 바꿔요.
GithubOutcome serverOutcome(GithubCall call, int status)
{
    if (status == 200) return githubOutcome(call, std::nullopt, status, false);
    const bool limited = rateLimitedUntil(status, "0", "1796277600").has_value();
    return githubOutcome(call, HttpError::HttpStatus, status, limited);
}
QByteArray serverManifest(const Server& server)
{
    if (!server.rawJson) return "not json";
    return QStringLiteral(R"({"id":"%1","name":"N","version":"%2","apiVersion":"%3","author":"A","panel":"Panel.qml"})")
        .arg(server.rawId, server.rawVersion, server.rawApi).toUtf8();
}
// nextCheckCall이 묻는 차례대로 답을 넣고 부른 호출을 적어요.
QStringList askServer(const SourceRecord& installed, const Server& server, CheckReplies& replies)
{
    QStringList calls;
    for (CheckCall call = nextCheckCall(installed, replies); call != CheckCall::Done; call = nextCheckCall(installed, replies)) {
        if (calls.size() > 4) break;
        if (call == CheckCall::Latest) {
            calls << QStringLiteral("L");
            replies.latest = serverOutcome(GithubCall::Latest, server.latest);
            if (replies.latest == GithubOutcome::Ok) replies.latestTag = server.tag;
        } else if (call == CheckCall::Repo) {
            calls << QStringLiteral("R");
            replies.repo = serverOutcome(GithubCall::Repo, server.repo);
            if (replies.repo == GithubOutcome::Ok) replies.defaultBranch = server.branch;
        } else if (call == CheckCall::BranchHead) {
            calls << QStringLiteral("H(%1)").arg(replies.defaultBranch);
            replies.head = serverOutcome(GithubCall::BranchHead, server.head);
            if (replies.head == GithubOutcome::Ok) replies.headSha = server.sha;
        } else {
            calls << QStringLiteral("P@") + checkRef(installed, replies).left(7);
            replies.raw = serverOutcome(GithubCall::RawManifest, server.raw);
            if (replies.raw == GithubOutcome::Ok) replies.manifest = serverManifest(server);
        }
    }
    return calls;
}
QString foundText(const UpdateFound& found)
{
    static const QStringList verdicts{"UpToDate", "Available", "Failed", "FailedId", "Limited"};
    if (found.verdict != UpdateVerdict::Available) return verdicts.at(static_cast<int>(found.verdict));
    QString text = QStringLiteral("Available %1, compatible %2, %3 %4")
                       .arg(found.version, found.compatible ? QStringLiteral("yes") : QStringLiteral("no"), found.kind, found.ref);
    if (!found.commit.isEmpty()) text += u' ' + found.commit.left(7);
    if (found.sourceChanges) text += QStringLiteral(", source changes to release");
    return text;
}
// 붙여 넣은 주소 표의 뒤쪽 줄(G44~)과 PM 메모의 줄이에요. 한 함수가 60줄을 넘지 않게 나눴어요.
void pastedAddressLaterRows(const QString& base, const QString& ok)
{
    QTest::newRow("G44") << "https://github.com/-example/kgc-gimbal" << "refused BadOwner";
    QTest::newRow("G45") << "https://github.com/" + QString(39, u'a') + "/r" << QString(39, u'a') + "/r";
    QTest::newRow("G46") << "https://github.com/" + QString(40, u'a') + "/r" << "refused BadOwner";
    QTest::newRow("G47") << "https://github.com/o/" + QString(100, u'r') << "o/" + QString(100, u'r');
    QTest::newRow("G48") << "https://github.com/o/" + QString(101, u'r') << "refused BadRepo";
    QTest::newRow("G49") << "https://github.com/o/r.git.git" << "o/r.git";
    QTest::newRow("G50") << "https://github.com/example labs/kgc-gimbal" << "refused NotGithub";
    QTest::newRow("G51") << "ftp://github.com/example-labs/kgc-gimbal" << "refused NotGithub";
    QTest::newRow("G52") << "example-labs/kgc-gimbal/extra" << "refused NotGithub";
    QTest::newRow("G53") << "git@gitlab.com:example-labs/kgc-gimbal.git" << "refused NotGithub";
    // 셋째 조각 뒤의 빈 조각도 §7.4 6에서 BadPath예요(PM 메모 16). 태그는 퍼센트를 풀지 않고 적힌 그대로예요(PM 메모 17).
    QTest::newRow("N16-tree-empty-piece") << "https://github.com/o/r/tree//x" << "refused BadPath";
    QTest::newRow("N17-tag-as-written") << base + "/releases/tag/v%2F1" << ok + ", ref \"v%2F1\"";
}
}
class GithubUrlTest : public QObject {
    Q_OBJECT
private slots:
    void test_T11_pasted_address_data();
    void test_T11_pasted_address();
    void test_T11_github_url_data();
    void test_T11_github_url();
    void test_T11_rate_limited_until_data();
    void test_T11_rate_limited_until();
    void test_T11_github_outcome_data();
    void test_T11_github_outcome();
    void test_T11_github_failure_data();
    void test_T11_github_failure();
    void test_T11_parse_replies_data();
    void test_T11_parse_replies();
    void test_T11_update_check_data();
    void test_T11_update_check();
    void test_T88_plugin_index_call();
};
void GithubUrlTest::test_T11_pasted_address_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("result");
    const QString base = QStringLiteral("https://github.com/example-labs/kgc-gimbal");
    const QString ok = QStringLiteral("example-labs/kgc-gimbal");
    QTest::newRow("G1") << base << ok;
    QTest::newRow("G2") << base + ".git" << ok;
    QTest::newRow("G3") << base + "/" << ok;
    QTest::newRow("G4") << "https://www.github.com/example-labs/kgc-gimbal" << ok;
    QTest::newRow("G5") << "http://github.com/example-labs/kgc-gimbal" << ok;
    QTest::newRow("G6") << "github.com/example-labs/kgc-gimbal" << ok;
    QTest::newRow("G7") << "www.github.com/example-labs/kgc-gimbal" << ok;
    QTest::newRow("G8") << "example-labs/kgc-gimbal" << ok;
    QTest::newRow("G9") << "example-labs/kgc-gimbal/" << ok;
    QTest::newRow("G10") << "  " + base + "  " << ok;
    QTest::newRow("G11") << base + "?tab=readme-ov-file#install" << ok;
    QTest::newRow("G12") << "git@github.com:example-labs/kgc-gimbal.git" << ok;
    QTest::newRow("G13") << "ssh://git@github.com/example-labs/kgc-gimbal.git" << ok;
    QTest::newRow("G14") << "git://github.com/example-labs/kgc-gimbal.git" << ok;
    QTest::newRow("G15") << "HTTPS://GitHub.com/Example-Labs/KGC-Gimbal" << "Example-Labs/KGC-Gimbal";
    QTest::newRow("G16") << base + "/tree/main" << ok + ", ref \"main\"";
    QTest::newRow("G17") << base + "/tree/feature/new-ui" << ok + ", ref \"feature/new-ui\"";
    QTest::newRow("G18") << base + "/releases/tag/v1.2.0" << ok + ", ref \"v1.2.0\"";
    QTest::newRow("G19") << base + "/releases/latest" << ok;
    QTest::newRow("G20") << base + "/releases" << ok;
    QTest::newRow("G21") << base + "/tree/%ED%95%9C" << ok + ", ref \"한\"";
    QTest::newRow("G22") << base + "/blob/main/plugin.json" << "refused BadPath";
    QTest::newRow("G23") << base + "/issues" << "refused BadPath";
    QTest::newRow("G24") << base + "/archive/refs/heads/main.zip" << "refused BadPath";
    QTest::newRow("G25") << base + "/tree" << "refused BadPath";
    QTest::newRow("G26") << "https://user:token@github.com/example-labs/kgc-gimbal" << "refused UserInfo";
    QTest::newRow("G27") << "https://git@github.com/example-labs/kgc-gimbal" << "refused UserInfo";
    QTest::newRow("G28") << "https://github.com:443/example-labs/kgc-gimbal" << "refused Port";
    QTest::newRow("G29") << "https://github.com/example-labs" << "refused BadPath";
    QTest::newRow("G30") << "https://github.com/" << "refused BadPath";
    QTest::newRow("G31") << "https://gitlab.com/example-labs/kgc-gimbal" << "refused NotGithub";
    QTest::newRow("G32") << "https://raw.githubusercontent.com/example-labs/kgc-gimbal/main/plugin.json" << "refused NotGithub";
    QTest::newRow("G33") << "https://gist.github.com/example-labs/abc" << "refused NotGithub";
    QTest::newRow("G34") << "https://github.com/../kgc-gimbal" << "refused BadOwner";
    QTest::newRow("G35") << "https://github.com/example-labs/.." << "refused BadRepo";
    QTest::newRow("G36") << "https://github.com/example-labs/." << "refused BadRepo";
    QTest::newRow("G37") << "https://github.com/example-labs/kgc%2Fgimbal" << "refused BadRepo";
    QTest::newRow("G38") << "https://github.com/ex%61mple/kgc-gimbal" << "example/kgc-gimbal";
    QTest::newRow("G39") << "https://github.com/예제/kgc-gimbal" << "refused BadOwner";
    QTest::newRow("G40") << "file:///home/user/kgc-gimbal" << "refused NotGithub";
    QTest::newRow("G41") << "" << "refused Empty";
    QTest::newRow("G42") << "   " << "refused Empty";
    QTest::newRow("G43") << "https://github.com//example-labs/kgc-gimbal" << "refused BadPath";
    pastedAddressLaterRows(base, ok);
}
/** T11: 붙여 넣은 GitHub 주소의 꼴마다 저장소를 읽거나 까닭과 함께 거절해요. 가지·태그는 pastedRef로만 남고 받기에는 쓰지 않아요. */
void GithubUrlTest::test_T11_pasted_address()
{
    QFETCH(QString, text);
    QFETCH(QString, result);
    QCOMPARE(pastedText(text), result);
}
void GithubUrlTest::test_T11_github_url_data()
{
    QTest::addColumn<QString>("host");
    QTest::addColumn<int>("call");
    QTest::addColumn<QString>("ref");
    QTest::addColumn<QString>("url");
    const QString sha = QStringLiteral("3f2a9c1d5e7b8a90c1d2e3f4a5b6c7d8e9f0a1b2");
    const QString test = QStringLiteral("https://127.0.0.1:8443");
    const auto row = [](const char* name, const QString& host, GithubCall call, const QString& ref, const char* url) {
        QTest::newRow(name) << host << static_cast<int>(call) << ref << QString::fromUtf8(url);
    };
    row("H1", "", GithubCall::Latest, "", "https://api.github.com/repos/o/r/releases/latest");
    row("H2", "", GithubCall::Repo, "", "https://api.github.com/repos/o/r");
    row("H3", "", GithubCall::BranchHead, "feature/new ui", "https://api.github.com/repos/o/r/commits/heads/feature/new%20ui");
    row("H4", "", GithubCall::Zip, "main", "https://codeload.github.com/o/r/zip/refs/heads/main");
    row("H5", "", GithubCall::RawManifest, "v1.2.0", "https://raw.githubusercontent.com/o/r/refs/tags/v1.2.0/plugin.json");
    row("H6", "", GithubCall::RawManifest, sha,
        "https://raw.githubusercontent.com/o/r/3f2a9c1d5e7b8a90c1d2e3f4a5b6c7d8e9f0a1b2/plugin.json");
    row("H7", test, GithubCall::Latest, "", "https://127.0.0.1:8443/api/repos/o/r/releases/latest");
    row("H8", test, GithubCall::Zip, "main", "https://127.0.0.1:8443/codeload/o/r/zip/refs/heads/main");
    row("H9", test, GithubCall::RawManifest, "v1.2.0", "https://127.0.0.1:8443/raw/o/r/refs/tags/v1.2.0/plugin.json");
}
/** T11: 앱이 만드는 GitHub 주소는 세 뿌리(진짜 GitHub 또는 --github-host 아래)에서 나오고, 이름은 조각마다 인코딩하며 raw는 태그·SHA로 물어요. */
void GithubUrlTest::test_T11_github_url()
{
    QFETCH(QString, host);
    QFETCH(int, call);
    QFETCH(QString, ref);
    QFETCH(QString, url);
    const QUrl made = githubUrl(githubHosts(host), static_cast<GithubCall>(call), QStringLiteral("o"), QStringLiteral("r"), ref);
    QCOMPARE(made.toString(QUrl::FullyEncoded), url);
}
void GithubUrlTest::test_T11_rate_limited_until_data()
{
    QTest::addColumn<int>("status");
    QTest::addColumn<QByteArray>("remaining");
    QTest::addColumn<QByteArray>("reset");
    QTest::addColumn<QString>("until");
    QTest::newRow("H10") << 403 << QByteArray("0") << QByteArray("1796277600") << "2026-12-03T06:00:00Z";
    QTest::newRow("H11") << 429 << QByteArray("0") << QByteArray("1796277600") << "2026-12-03T06:00:00Z";
    QTest::newRow("H12") << 403 << QByteArray("12") << QByteArray("1796277600") << "";
    QTest::newRow("H13") << 403 << QByteArray() << QByteArray() << "";
    QTest::newRow("H14") << 404 << QByteArray("0") << QByteArray("1796277600") << "";
    QTest::newRow("H15") << 403 << QByteArray("0") << QByteArray() << "";
    QTest::newRow("H16") << 403 << QByteArray("0") << QByteArray("abc") << "";
    QTest::newRow("H17") << 200 << QByteArray("0") << QByteArray("1796277600") << "";
}
/** T11: 한도는 403·429이고 남은 횟수 "0"과 풀리는 시각(UTC epoch 초)이 있을 때만이에요. */
void GithubUrlTest::test_T11_rate_limited_until()
{
    QFETCH(int, status);
    QFETCH(QByteArray, remaining);
    QFETCH(QByteArray, reset);
    QFETCH(QString, until);
    const auto limited = rateLimitedUntil(status, remaining, reset);
    QCOMPARE(limited ? limited->toString(Qt::ISODate) : QString(), until);
}
void GithubUrlTest::test_T11_github_outcome_data()
{
    QTest::addColumn<int>("failure");
    QTest::addColumn<int>("status");
    QTest::addColumn<bool>("limited");
    QTest::addColumn<QString>("outcomes");
    const int status = static_cast<int>(HttpError::HttpStatus);
    QTest::newRow("H18") << -1 << 200 << false << "Ok Ok Ok Ok Ok";
    QTest::newRow("H19") << status << 404 << false << "NoRelease NotFound Failed Failed Failed";
    QTest::newRow("H20") << status << 410 << false << "Outdated Outdated Outdated Failed Failed";
    QTest::newRow("H21") << status << 451 << false << "NotFound NotFound Failed Failed Failed";
    QTest::newRow("H22") << status << 403 << true << "Limited Limited Limited Limited Limited";
    QTest::newRow("H23") << status << 429 << true << "Limited Limited Limited Limited Limited";
    QTest::newRow("H24") << status << 403 << false << "Failed Failed Failed Failed Failed";
    QTest::newRow("H25") << status << 409 << false << "Failed Failed Failed Failed Failed";
    QTest::newRow("H26") << status << 500 << false << "Failed Failed Failed Failed Failed";
    QTest::newRow("H27") << static_cast<int>(HttpError::TooLarge) << 200 << false << "TooLarge TooLarge TooLarge TooLarge TooLarge";
    for (const auto& [error, name] : {std::pair{HttpError::NetworkFailed, "NetworkFailed"}, {HttpError::TimedOut, "TimedOut"},
                                      {HttpError::RedirectRefused, "RedirectRefused"}})
        QTest::addRow("H28 %s", name) << static_cast<int>(error) << 0 << false << "Failed Failed Failed Failed Failed";
}
/** T11: 호출의 결과(실패·상태·한도)를 Latest·Repo·BranchHead·Zip·RawManifest마다 §7.5 표대로 골라요. */
void GithubUrlTest::test_T11_github_outcome()
{
    QFETCH(int, failure);
    QFETCH(int, status);
    QFETCH(bool, limited);
    QFETCH(QString, outcomes);
    const auto error = failure < 0 ? std::nullopt : std::optional(static_cast<HttpError>(failure));
    QStringList got;
    for (const auto call : {GithubCall::Latest, GithubCall::Repo, GithubCall::BranchHead, GithubCall::Zip, GithubCall::RawManifest})
        got << outcomeName(githubOutcome(call, error, status, limited));
    QCOMPARE(got.join(u' '), outcomes);
}
void GithubUrlTest::test_T11_github_failure_data()
{
    QTest::addColumn<int>("failure");
    QTest::addColumn<int>("status");
    QTest::addColumn<bool>("limited");
    QTest::addColumn<QString>("outcomes");
    const int large = static_cast<int>(HttpError::TooLarge);
    QTest::newRow("N5-404-large") << large << 404 << false << "NoRelease NotFound Failed Failed Failed";
    QTest::newRow("N5-403-large-limited") << large << 403 << true << "Limited Limited Limited Limited Limited";
    QTest::newRow("N5-410-large") << large << 410 << false << "Outdated Outdated Outdated Failed Failed";
    QTest::newRow("N5-500-large") << large << 500 << false << "Failed Failed Failed Failed Failed";
    QTest::newRow("N5-200-large") << large << 200 << false << "TooLarge TooLarge TooLarge TooLarge TooLarge";
    QTest::newRow("N5-0-large") << large << 0 << false << "TooLarge TooLarge TooLarge TooLarge TooLarge";
    QTest::newRow("N5-404-network") << static_cast<int>(HttpError::NetworkFailed) << 404 << false << "Failed Failed Failed Failed Failed";
    QTest::newRow("N5-ok") << -1 << 200 << false << "Ok Ok Ok Ok Ok";
}
/** T11: 호출하는 쪽(githubFailure)은 Http가 TooLarge로 끝낸 응답도 상태가 400 이상이면 HttpStatus로 넘겨요 — 30만 바이트의 404 쪽은
 *  "받기 용량 초과"가 아니라 404의 결과예요(0.8.2 스펙 메모 5·11). 상태가 400 미만이거나 없으면 TooLarge 그대로예요. */
void GithubUrlTest::test_T11_github_failure()
{
    QFETCH(int, failure);
    QFETCH(int, status);
    QFETCH(bool, limited);
    QFETCH(QString, outcomes);
    const auto error = failure < 0 ? std::nullopt : std::optional(static_cast<HttpError>(failure));
    QStringList got;
    for (const auto call : {GithubCall::Latest, GithubCall::Repo, GithubCall::BranchHead, GithubCall::Zip, GithubCall::RawManifest})
        got << outcomeName(githubOutcome(call, githubFailure(error, status), status, limited));
    QCOMPARE(got.join(u' '), outcomes);
}
void GithubUrlTest::test_T11_parse_replies_data()
{
    QTest::addColumn<QString>("parse");
    QTest::addColumn<QByteArray>("body");
    QTest::addColumn<QString>("result");
    const QByteArray zip = "https://api.github.com/repos/o/r/zipball/v1.2.0";
    QTest::newRow("H29") << "release" << QByteArray(R"({"tag_name":"v1.2.0","zipball_url":")" + zip + R"(","prerelease":false})")
                         << "tag v1.2.0, zip " + QString::fromUtf8(zip);
    QTest::newRow("H30") << "release" << QByteArray(R"({"tag_name":"","zipball_url":")" + zip + R"("})") << "nullopt";
    QTest::newRow("H31") << "release" << QByteArray(R"({"tag_name":"v1.2.0","zipball_url":"http://api.github.com/repos/o/r/zipball/v1.2.0"})")
                         << "nullopt";
    QTest::newRow("H32") << "release" << QByteArray(R"({"tag_name":"v1.2.0"})") << "nullopt";
    QTest::newRow("H33") << "repo" << QByteArray(R"({"full_name":"Example-Labs/KGC-Gimbal","default_branch":"main"})")
                         << "Example-Labs/KGC-Gimbal, default main";
    QTest::newRow("H34") << "repo" << QByteArray(R"({"full_name":"o/r","default_branch":""})") << "nullopt";
    QTest::newRow("H35") << "repo" << QByteArray(R"({"full_name":"o","default_branch":"main"})") << "nullopt";
    QTest::newRow("H36") << "sha" << QByteArray("3f2a9c1d5e7b8a90c1d2e3f4a5b6c7d8e9f0a1b2\n") << "3f2a9c1d5e7b8a90c1d2e3f4a5b6c7d8e9f0a1b2";
    QTest::newRow("H37") << "sha" << QByteArray("3F2A9C1D5E7B8A90C1D2E3F4A5B6C7D8E9F0A1B2") << "nullopt";
    QTest::newRow("H38") << "sha" << QByteArray("3f2a9c1") << "nullopt";
}
/** T11: 릴리스·저장소·커밋 응답을 읽어요. 빈 태그, https 아닌 zip 주소, 이름 규칙에 맞지 않는 full_name, 대문자·짧은 SHA는 읽지 않아요. */
void GithubUrlTest::test_T11_parse_replies()
{
    QFETCH(QString, parse);
    QFETCH(QByteArray, body);
    QFETCH(QString, result);
    QString got = QStringLiteral("nullopt");
    if (parse == u"release") {
        if (const auto release = parseRelease(body))
            got = QStringLiteral("tag %1, zip %2").arg(release->tag, release->zipball.toString(QUrl::FullyEncoded));
    } else if (parse == u"repo") {
        if (const auto repo = parseRepo(body)) got = QStringLiteral("%1/%2, default %3").arg(repo->owner, repo->repo, repo->defaultBranch);
    } else if (const auto sha = parseSha(body)) {
        got = *sha;
    }
    QCOMPARE(got, result);
}
void GithubUrlTest::test_T11_update_check_data()
{
    QTest::addColumn<int>("row");
    for (int i = 0; i < kCheckRows.size(); ++i) QTest::newRow(kCheckRows.at(i).name) << i;
}
/** T11: 업데이트 확인은 nextCheckCall이 정한 차례로만 묻고(REST 셋까지), 결과는 한도·실패·같은 태그/SHA·id·판 차례로 정해요(앱 API 1.1, 설치 판 1.2.0). */
void GithubUrlTest::test_T11_update_check()
{
    QFETCH(int, row);
    const CheckRow& check = kCheckRows.at(row);
    SourceRecord installed;
    installed.kind = check.kind;
    installed.ref = check.ref;
    installed.commit = kA;
    CheckReplies replies;
    QCOMPARE(askServer(installed, check.server, replies).join(QStringLiteral(", ")), check.calls);
    QCOMPARE(foundText(checkResult(installed, QStringLiteral("vehicle-glance"), QStringLiteral("1.2.0"), replies, ApiVersion{1, 1})),
             check.result);
}
/** T88: 등록 목록(Index)은 raw 뿌리의 main 가지에서 받고(진짜·--github-host), 404·410·500은 Failed, 한도 머리글은 Limited, 큰 본문은 TooLarge예요. */
void GithubUrlTest::test_T88_plugin_index_call()
{
    const QString path = QStringLiteral("/jayceleedev/kgc-plugins/refs/heads/main/plugins.json");
    for (const auto& [host, root] : {std::pair{"", "https://raw.githubusercontent.com"}, {"https://127.0.0.1:8443", "https://127.0.0.1:8443/raw"}})
        QCOMPARE(githubUrl(githubHosts(host), GithubCall::Index, kIndexOwner, kIndexRepo, kIndexBranch).toString(QUrl::FullyEncoded), root + path);
    for (const auto& [status, name] : {std::pair{200, "Ok"}, {404, "Failed"}, {410, "Failed"}, {500, "Failed"}, {403, "Limited"}, {429, "Limited"}})
        QCOMPARE(outcomeName(serverOutcome(GithubCall::Index, status)), name);
    QCOMPARE(outcomeName(githubOutcome(GithubCall::Index, HttpError::HttpStatus, 429, false)), "Failed");
    QCOMPARE(outcomeName(githubOutcome(GithubCall::Index, HttpError::TooLarge, 200, false)), "TooLarge");
}
QTEST_APPLESS_MAIN(GithubUrlTest)
#include "test_T11_github_url.moc"
