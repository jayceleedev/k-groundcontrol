// [0.8.3 8] specs/features/0.8.3-addon-search.md
// [0.8.0 2.3b 7.5] specs/features/0.8.0-addon-code.md
// [0.8.0 7.5] specs/features/0.8.0-addon-code.md
#pragma once
#include "GithubUrl.h"
#include <kgc/app/net/Errors.h>
#include <QByteArray>
#include <QDateTime>
#include <QObject>
#include <QString>
#include <QUrl>
#include <functional>
#include <optional>
namespace kgc::app::net {
class Http;
class HttpRequest;
struct HttpOptions;
}
namespace kgc::addon {
// GitHub에 하는 호출의 종류예요(주소와 결과 판정이 호출마다 달라요).
enum class GithubCall { Latest, Repo, BranchHead, Zip, RawManifest, Index };
// 호출의 결과를 설치 쪽 낱말로 고른 것이에요(§7.5 표).
enum class GithubOutcome { Ok, NoRelease, NotFound, Limited, Outdated, TooLarge, Failed };
// failure: nullopt = 성공. Aborted는 넘기지 않아요(취소한 쪽이 끝내요). limited: rateLimitedUntil이 시각을 냄.
GithubOutcome githubOutcome(GithubCall call, std::optional<kgc::app::net::HttpError> failure, int status, bool limited);
// 앱이 만드는 GitHub 주소의 세 뿌리예요.
struct GithubHosts { QString api; QString codeload; QString raw; };
GithubHosts githubHosts(const QString& githubHost);   // "" = 진짜 GitHub, 아니면 --github-host 아래 /api·/codeload·/raw
QUrl githubUrl(const GithubHosts& hosts, GithubCall call, const QString& owner, const QString& repo, const QString& ref);
// 최신 릴리스의 태그와 소스 zip 주소예요.
struct Release { QString tag; QUrl zipball; };
std::optional<Release> parseRelease(const QByteArray& json);
// 저장소의 이름(full_name의 대소문자)과 기본 가지예요.
struct RepoInfo { QString owner; QString repo; QString defaultBranch; };
std::optional<RepoInfo> parseRepo(const QByteArray& json);
std::optional<QString> parseSha(const QByteArray& body);   // 앞뒤 공백을 뺀 40자리 소문자 16진수
// Http가 TooLarge로 끝냈어도 마지막 응답이 HTTP 오류(400 이상)면 HttpStatus로 봐요: 큰 오류 쪽(404 따위)이 "받기 용량 초과"가 되지 않게요.
// 그 밖의 실패는 그대로예요. githubOutcome에 넘길 실패예요.
std::optional<kgc::app::net::HttpError> githubFailure(std::optional<kgc::app::net::HttpError> failure, int status);
// 호출 하나의 결과예요. body: 2xx의 본문(받기는 빈 값), limitedUntil: Limited일 때 풀리는 시각(UTC)
struct GithubReply { GithubOutcome outcome = GithubOutcome::Failed; QByteArray body; QDateTime limitedUntil; };
using GithubDone = std::function<void(const GithubReply& reply)>;
// GitHub의 REST·codeload·raw를 Http로 불러 결과를 GithubOutcome으로 골라 줘요(토큰 없이, 앱 이름과 판만 보내요).
class GithubClient : public QObject {
    Q_OBJECT
public:
    GithubClient(kgc::app::net::Http& http, QString githubHost, QObject* parent);
    kgc::app::net::HttpRequest* fetchLatest(const RepoRef& repo, GithubDone done);
    kgc::app::net::HttpRequest* repository(const RepoRef& repo, GithubDone done);
    kgc::app::net::HttpRequest* branchHead(const RepoRef& repo, const QString& branch, GithubDone done);
    kgc::app::net::HttpRequest* rawManifest(const RepoRef& repo, const QString& ref, GithubDone done);
    kgc::app::net::HttpRequest* download(const QUrl& url, const QString& path, GithubDone done);   // 진행은 돌려준 요청의 progress
    // 등록된 플러그인 목록(plugins.json)을 받아요. 본문의 꼴은 보지 않아요: 새 형식·형식 오류는 parsePluginIndex가 가려요.
    kgc::app::net::HttpRequest* pluginIndex(GithubDone done);
    QUrl branchZip(const RepoRef& repo, const QString& branch) const;
private:
    // 요청 하나를 보내고 끝나면 판정해 done을 불러요(path가 비면 메모리로, 아니면 파일로). 취소(Aborted)면 부르지 않아요.
    kgc::app::net::HttpRequest* send(GithubCall call, const QUrl& url, const QString& path,
                                     const kgc::app::net::HttpOptions& options, GithubDone done);
    kgc::app::net::Http& http_;
    GithubHosts hosts_;
};
}
