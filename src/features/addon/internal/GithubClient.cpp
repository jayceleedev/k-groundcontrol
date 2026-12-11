// [0.8.0 7.5] specs/features/0.8.0-addon-code.md
#include "GithubClient.h"
#include "Constants.h"
#include "GithubUrl.h"
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QStringList>
namespace kgc::addon {
namespace {
using kgc::app::net::HttpError;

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
}
