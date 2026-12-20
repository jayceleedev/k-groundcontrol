// [0.8.3 F3 8] specs/features/0.8.3-addon-search.md
// [0.8.0 2.3b 7.5] specs/features/0.8.0-addon-code.md
// [0.8.0 7.5] specs/features/0.8.0-addon-code.md
#include "GithubClient.h"
#include "Constants.h"
#include "Events.h"
#include "GithubUrl.h"
#include "Manifest.h"
#include "RateLimit.h"
#include <kgc/addon/ModuleId.h>
#include <kgc/app/log/Log.h>
#include <kgc/app/net/Http.h>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QStringList>
namespace kgc::addon {
namespace {
using kgc::app::net::HttpError;
using kgc::app::net::HttpOptions;
using kgc::app::net::HttpRequest;
const QByteArray kGithubJson = QByteArrayLiteral("application/vnd.github+json");
const QByteArray kGithubSha = QByteArrayLiteral("application/vnd.github.sha");

// REST 조회는 요청 한도를 아끼려고 다시 보내지 않아요(받기·raw는 기본 재시도).
HttpOptions githubRestOptions(const QByteArray& accept)
{
    HttpOptions options;
    options.retries = 0;
    options.headers.insert(QByteArrayLiteral("Accept"), accept);
    options.headers.insert(QByteArrayLiteral("X-GitHub-Api-Version"), QByteArray(kGithubApiVersion));
    return options;
}

// 2xx 본문을 그 호출의 꼴로 읽을 수 없으면 실패예요(받기는 파일이라 본문이 없어요).
bool githubBodyReadable(GithubCall call, const QByteArray& body)
{
    switch (call) {
    case GithubCall::Latest: return parseRelease(body).has_value();
    case GithubCall::Repo: return parseRepo(body).has_value();
    case GithubCall::BranchHead: return parseSha(body).has_value();
    case GithubCall::RawManifest: return parseManifest(body).has_value();
    case GithubCall::Zip: return true;
    // 목록은 parsePluginIndex가 읽어요: 여기서 실패로 바꾸면 "목록 형식 오류"와 "앱 업데이트 필요"를 가릴 수 없어요.
    case GithubCall::Index: return true;
    }
    return false;
}

// HttpStatus 실패(한도 아님)를 상태와 호출로 골라요.
GithubOutcome statusOutcome(GithubCall call, int status)
{
    const bool lookup = call == GithubCall::Latest || call == GithubCall::Repo;
    // 릴리스가 없으면(시험판·초안만 있어도) releases/latest가 404이고, 없는 저장소는 repos 호출이 가려요.
    if (status == kHttpNotFound && call == GithubCall::Latest) return GithubOutcome::NoRelease;
    if (status == kHttpNotFound && call == GithubCall::Repo) return GithubOutcome::NotFound;
    if (status == kHttpGone && (lookup || call == GithubCall::BranchHead)) return GithubOutcome::Outdated;
    if (status == kHttpLegalBlock && lookup) return GithubOutcome::NotFound;
    return GithubOutcome::Failed;
}

// 주소 경로의 이름은 "/"로 나눈 조각마다 퍼센트 인코딩해요(가지 "feature/new ui" → "feature/new%20ui").
QString encodedPieces(const QString& name)
{
    QStringList pieces = name.split(u'/');
    for (QString& piece : pieces) piece = QString::fromLatin1(QUrl::toPercentEncoding(piece));
    return pieces.join(u'/');
}

QString jsonText(const QJsonObject& object, const QString& key)
{
    const auto value = object.value(key);
    return value.isString() ? value.toString() : QString();
}
}

GithubOutcome githubOutcome(GithubCall call, std::optional<HttpError> failure, int status, bool limited)
{
    if (!failure) return GithubOutcome::Ok;
    if (*failure == HttpError::TooLarge) return GithubOutcome::TooLarge;
    if (*failure != HttpError::HttpStatus) return GithubOutcome::Failed;
    if (limited) return GithubOutcome::Limited;
    return statusOutcome(call, status);
}

std::optional<HttpError> githubFailure(std::optional<HttpError> failure, int status)
{
    // 400 이상의 판정은 Http의 것(failureOf)을 그대로 써요.
    const bool statusError = kgc::app::net::failureOf(QNetworkReply::NoError, QVariant(status)) == HttpError::HttpStatus;
    if (failure == HttpError::TooLarge && statusError) return HttpError::HttpStatus;
    return failure;
}

GithubHosts githubHosts(const QString& githubHost)
{
    if (githubHost.isEmpty()) {
        return {QStringLiteral("https://api.github.com"), QStringLiteral("https://codeload.github.com"),
                QStringLiteral("https://raw.githubusercontent.com")};
    }
    return {githubHost + QStringLiteral("/api"), githubHost + QStringLiteral("/codeload"), githubHost + QStringLiteral("/raw")};
}

QUrl githubUrl(const GithubHosts& hosts, GithubCall call, const QString& owner, const QString& repo, const QString& ref)
{
    const QString names = encodedPieces(owner) + u'/' + encodedPieces(repo);
    QString text;
    switch (call) {
    case GithubCall::Latest: text = hosts.api + QStringLiteral("/repos/") + names + QStringLiteral("/releases/latest"); break;
    case GithubCall::Repo: text = hosts.api + QStringLiteral("/repos/") + names; break;
    case GithubCall::BranchHead:
        text = hosts.api + QStringLiteral("/repos/") + names + QStringLiteral("/commits/heads/") + encodedPieces(ref);
        break;
    case GithubCall::Zip: text = hosts.codeload + u'/' + names + QStringLiteral("/zip/refs/heads/") + encodedPieces(ref); break;
    case GithubCall::RawManifest:
        // raw는 가지 이름이 아니라 태그·SHA로 물어요(가지 주소는 5분 캐시예요).
        text = hosts.raw + u'/' + names + u'/'
            + (parseSha(ref.toUtf8()) ? ref : QStringLiteral("refs/tags/") + encodedPieces(ref)) + QStringLiteral("/plugin.json");
        break;
    case GithubCall::Index: text = hosts.raw + u'/' + names + QStringLiteral("/refs/heads/") + encodedPieces(ref) + u'/' + kIndexFile; break;
    }
    return QUrl(text, QUrl::StrictMode);
}

std::optional<Release> parseRelease(const QByteArray& json)
{
    const QJsonObject object = QJsonDocument::fromJson(json).object();
    const QString tag = jsonText(object, QStringLiteral("tag_name"));
    const QUrl zipball(jsonText(object, QStringLiteral("zipball_url")), QUrl::StrictMode);
    if (tag.isEmpty() || !zipball.isValid() || zipball.scheme() != u"https" || zipball.host().isEmpty()) return std::nullopt;
    return Release{tag, zipball};
}

std::optional<RepoInfo> parseRepo(const QByteArray& json)
{
    const QJsonObject object = QJsonDocument::fromJson(json).object();
    const QStringList names = jsonText(object, QStringLiteral("full_name")).split(u'/');
    const QString branch = jsonText(object, QStringLiteral("default_branch"));
    if (names.size() != 2 || !githubNamesAllowed(names.at(0), names.at(1)) || branch.isEmpty()) return std::nullopt;
    return RepoInfo{names.at(0), names.at(1), branch};
}

std::optional<QString> parseSha(const QByteArray& body)
{
    static const QRegularExpression sha(QRegularExpression::anchoredPattern(QStringLiteral("[0-9a-f]{40}")));
    const QString text = QString::fromLatin1(body.trimmed());
    if (!sha.match(text).hasMatch()) return std::nullopt;
    return text;
}

GithubClient::GithubClient(kgc::app::net::Http& http, QString githubHost, QObject* parent)
    : QObject(parent), http_(http), hosts_(githubHosts(githubHost))
{
}

HttpRequest* GithubClient::fetchLatest(const RepoRef& repo, GithubDone done)
{
    return send(GithubCall::Latest, githubUrl(hosts_, GithubCall::Latest, repo.owner, repo.repo, {}), {},
                githubRestOptions(kGithubJson), std::move(done));
}

HttpRequest* GithubClient::repository(const RepoRef& repo, GithubDone done)
{
    return send(GithubCall::Repo, githubUrl(hosts_, GithubCall::Repo, repo.owner, repo.repo, {}), {},
                githubRestOptions(kGithubJson), std::move(done));
}

HttpRequest* GithubClient::branchHead(const RepoRef& repo, const QString& branch, GithubDone done)
{
    return send(GithubCall::BranchHead, githubUrl(hosts_, GithubCall::BranchHead, repo.owner, repo.repo, branch), {},
                githubRestOptions(kGithubSha), std::move(done));
}

HttpRequest* GithubClient::rawManifest(const RepoRef& repo, const QString& ref, GithubDone done)
{
    HttpOptions options;
    options.maxBytes = kManifestMaxBytes;
    return send(GithubCall::RawManifest, githubUrl(hosts_, GithubCall::RawManifest, repo.owner, repo.repo, ref), {}, options,
                std::move(done));
}

HttpRequest* GithubClient::download(const QUrl& url, const QString& path, GithubDone done)
{
    HttpOptions options;
    options.maxBytes = kDownloadMaxBytes;
    return send(GithubCall::Zip, url, path, options, std::move(done));
}

HttpRequest* GithubClient::pluginIndex(GithubDone done)
{
    HttpOptions options;
    options.maxBytes = kIndexMaxBytes;
    return send(GithubCall::Index, githubUrl(hosts_, GithubCall::Index, kIndexOwner, kIndexRepo, kIndexBranch), {}, options,
                std::move(done));
}

QUrl GithubClient::branchZip(const RepoRef& repo, const QString& branch) const
{
    return githubUrl(hosts_, GithubCall::Zip, repo.owner, repo.repo, branch);
}

HttpRequest* GithubClient::send(GithubCall call, const QUrl& url, const QString& path, const HttpOptions& options, GithubDone done)
{
    HttpRequest* request = path.isEmpty() ? http_.get(url, options) : http_.download(url, path, options);
    // 문맥이 이 객체라 GithubClient가 먼저 지워지면 늦은 답은 아무도 부르지 않아요.
    connect(request, &HttpRequest::finished, this, [call, request, done = std::move(done)](const kgc::app::errors::Result<QByteArray>& result) {
        std::optional<HttpError> failure;
        if (!result) {
            // 취소한 쪽이 작업을 끝내요. 다른 모듈의 오류는 없지만 오면 네트워크 실패로 봐요.
            if (result.error() == kgc::app::net::make(HttpError::Aborted)) return;
            failure = result.error().module == kgc::app::net::kModuleId ? static_cast<HttpError>(result.error().code)
                                                                        : HttpError::NetworkFailed;
        }
        const int status = request->status();
        const auto until = rateLimitedUntil(status, request->responseHeader(QByteArrayLiteral("x-ratelimit-remaining")),
                                            request->responseHeader(QByteArrayLiteral("x-ratelimit-reset")));
        GithubReply reply;
        reply.outcome = githubOutcome(call, githubFailure(failure, status), status, until.has_value());
        if (reply.outcome == GithubOutcome::Ok) {
            reply.body = result.value_or(QByteArray());
            if (!githubBodyReadable(call, reply.body)) reply.outcome = GithubOutcome::Failed;
        }
        if (reply.outcome == GithubOutcome::Limited) {
            reply.limitedUntil = *until;
            KGC_LOG_WARN(kCategory, AddonEvent::GithubLimited, "GitHub rate limited, reset at %1", until->toString(Qt::ISODate));
        }
        done(reply);
    });
    return request;
}
}
