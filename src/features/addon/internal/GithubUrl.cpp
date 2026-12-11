// [0.8.0 7.4] specs/features/0.8.0-addon-code.md
#include "GithubUrl.h"
#include <QRegularExpression>
#include <QStringList>
#include <QUrl>
namespace kgc::addon {
namespace {
const QString kGitSuffix = QStringLiteral(".git");

// 이름 규칙은 GitHub 문서가 아니라 커뮤니티 목록에서 왔어요(주인 39자, 저장소 100자).
bool githubOwnerOk(const QString& owner)
{
    static const QRegularExpression rule(QRegularExpression::anchoredPattern(QStringLiteral("[A-Za-z0-9][A-Za-z0-9-]{0,38}")));
    return rule.match(owner).hasMatch();
}

bool githubRepoOk(const QString& repo)
{
    static const QRegularExpression rule(QRegularExpression::anchoredPattern(QStringLiteral("[A-Za-z0-9._-]{1,100}")));
    return rule.match(repo).hasMatch() && repo != u"." && repo != u"..";
}

// scp 꼴(git@host:path)은 QUrl이 읽지 못해서 ssh:// 꼴로 바꿔요.
QString scpAsUrl(const QString& text)
{
    static const QRegularExpression scp(QRegularExpression::anchoredPattern(QStringLiteral("git@([^:/\\s]+):(.*)")));
    const auto match = scp.match(text);
    return match.hasMatch() ? QStringLiteral("ssh://git@%1/%2").arg(match.captured(1), match.captured(2)) : text;
}

// 주인·저장소 두 조각을 마지막 규칙(§7.4 8)으로 봐요: 퍼센트 글자, 끝 ".git" 하나, 이름 규칙.
std::expected<RepoRef, UrlFailure> namedRepo(const QString& owner, QString repo, const QString& pastedRef)
{
    // %가 남았으면 QUrl이 풀지 않은 예약 글자(%2F 따위)라 그 이름은 나뉘어 읽힐 수 있어요.
    if (owner.contains(u'%')) return std::unexpected(UrlFailure::BadOwner);
    if (repo.contains(u'%')) return std::unexpected(UrlFailure::BadRepo);
    if (repo.endsWith(kGitSuffix)) repo.chop(kGitSuffix.size());
    if (!githubOwnerOk(owner)) return std::unexpected(UrlFailure::BadOwner);
    if (!githubRepoOk(repo)) return std::unexpected(UrlFailure::BadRepo);
    return RepoRef{owner, repo, pastedRef};
}

// 셋째 조각부터의 꼴: 없음, tree/<가지…>, releases[/latest], releases/tag/<태그>만 받아요.
std::expected<QString, UrlFailure> pastedRefOf(const QStringList& rest)
{
    if (rest.isEmpty()) return QString();
    if (rest.first() == u"tree" && rest.size() >= 2)
        return QUrl::fromPercentEncoding(rest.mid(1).join(u'/').toUtf8());
    if (rest.first() == u"releases") {
        if (rest.size() == 1 || (rest.size() == 2 && rest.at(1) == u"latest")) return QString();
        // 태그는 적힌 그대로 둬요(§7.4 7은 tree/… 만 퍼센트를 풀어요).
        if (rest.size() == 3 && rest.at(1) == u"tag") return rest.at(2);
    }
    return std::unexpected(UrlFailure::BadPath);
}

// 주소 꼴(scheme://…)을 §7.4의 4~7 차례로 봐요.
std::expected<RepoRef, UrlFailure> fromUrl(const QString& text)
{
    const QUrl url(text, QUrl::StrictMode);
    if (!url.isValid()) return std::unexpected(UrlFailure::NotGithub);
    const QString scheme = url.scheme().toLower();
    if (scheme != u"https" && scheme != u"http" && scheme != u"ssh" && scheme != u"git")
        return std::unexpected(UrlFailure::NotGithub);
    const QString host = url.host().toLower();
    if (host != u"github.com" && host != u"www.github.com") return std::unexpected(UrlFailure::NotGithub);
    // 붙여 넣은 토큰을 남기지 않으려고 사용자 정보는 ssh의 git 하나만 받아요.
    const bool sshGit = scheme == u"ssh" && url.userName() == u"git" && url.password().isEmpty();
    if (!url.userInfo().isEmpty() && !sshGit) return std::unexpected(UrlFailure::UserInfo);
    if (url.port() != -1) return std::unexpected(UrlFailure::Port);
    QString path = url.path(QUrl::FullyEncoded);
    if (path.endsWith(u'/')) path.chop(1);
    const QStringList pieces = path.split(u'/');
    if (pieces.size() < 3 || !pieces.first().isEmpty()) return std::unexpected(UrlFailure::BadPath);
    for (qsizetype i = 1; i < pieces.size(); ++i) {
        if (pieces.at(i).isEmpty()) return std::unexpected(UrlFailure::BadPath);
    }
    const auto ref = pastedRefOf(pieces.mid(3));
    if (!ref) return std::unexpected(ref.error());
    return namedRepo(pieces.at(1), pieces.at(2), *ref);
}
}

std::expected<RepoRef, UrlFailure> parseGithubUrl(const QString& text)
{
    QString address = text.trimmed();
    if (address.isEmpty()) return std::unexpected(UrlFailure::Empty);
    address = scpAsUrl(address);
    if (!address.contains(QStringLiteral("://"))) {
        const QString lower = address.toLower();
        if (lower.startsWith(QStringLiteral("github.com/")) || lower.startsWith(QStringLiteral("www.github.com/"))) {
            address.prepend(QStringLiteral("https://"));
        } else {
            static const QRegularExpression shortForm(
                QRegularExpression::anchoredPattern(QStringLiteral("([^/\\s:@?#]+)/([^/\\s:@?#]+)/?")));
            const auto match = shortForm.match(address);
            if (!match.hasMatch()) return std::unexpected(UrlFailure::NotGithub);
            return namedRepo(match.captured(1), match.captured(2), QString());
        }
    }
    return fromUrl(address);
}

bool githubNamesAllowed(const QString& owner, const QString& repo) { return githubOwnerOk(owner) && githubRepoOk(repo); }
}
