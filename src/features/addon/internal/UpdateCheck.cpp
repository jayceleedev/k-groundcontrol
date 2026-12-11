// [0.8.0 7.10] specs/features/0.8.0-addon-code.md
#include "UpdateCheck.h"
#include "Manifest.h"
#include <QPointer>
namespace kgc::addon {
namespace {
bool replyOk(const std::optional<GithubOutcome>& reply) { return reply == GithubOutcome::Ok; }

// 가지 설치가 기본 가지의 마지막 커밋까지 물어 새 커밋을 찾았는지예요(릴리스가 없을 때의 길).
bool newBranchCommit(const SourceRecord& installed, const CheckReplies& replies)
{
    return installed.kind == u"branch" && replies.latest == GithubOutcome::NoRelease && replyOk(replies.repo)
        && replyOk(replies.head) && replies.headSha != installed.commit;
}

// 새 판 후보를 찾았는지예요: 릴리스가 있고 그 태그가 설치한 것과 다르거나, 가지에 새 커밋이 있어요.
bool candidateFound(const SourceRecord& installed, const CheckReplies& replies)
{
    if (replyOk(replies.latest)) return !(installed.kind == u"release" && replies.latestTag == installed.ref);
    return newBranchCommit(installed, replies);
}

bool anyLimited(const CheckReplies& replies)
{
    for (const auto& reply : {replies.latest, replies.repo, replies.head, replies.raw}) {
        if (reply == GithubOutcome::Limited) return true;
    }
    return false;
}
}

CheckCall nextCheckCall(const SourceRecord& installed, const CheckReplies& replies)
{
    if (!replies.latest) return CheckCall::Latest;
    // 가지로 설치했고 릴리스가 없으면 저장소 → 기본 가지(이름이 바뀌었으면 새 이름)의 마지막 커밋을 물어요.
    if (installed.kind == u"branch" && replies.latest == GithubOutcome::NoRelease) {
        if (!replies.repo) return CheckCall::Repo;
        if (replyOk(replies.repo) && !replies.head) return CheckCall::BranchHead;
    }
    if (candidateFound(installed, replies) && !replies.raw) return CheckCall::RawManifest;
    return CheckCall::Done;
}

QString checkRef(const SourceRecord&, const CheckReplies& replies)
{
    // raw는 가지 이름이 아니라 태그·SHA로 물어요.
    return replyOk(replies.latest) ? replies.latestTag : replies.headSha;
}

UpdateFound checkResult(const SourceRecord& installed, const QString& id, const QString& version,
                        const CheckReplies& replies, ApiVersion app)
{
    UpdateFound found;
    if (anyLimited(replies)) {
        found.verdict = UpdateVerdict::Limited;
        return found;
    }
    const bool release = replyOk(replies.latest);
    // 릴리스 설치인데 릴리스가 없어졌거나 실패, 가지 길의 저장소·커밋 조회 실패는 확인하지 못한 것이에요.
    if (!release && !(installed.kind == u"branch" && replies.latest == GithubOutcome::NoRelease && replyOk(replies.repo)
                      && replyOk(replies.head))) {
        return found;
    }
    if (!candidateFound(installed, replies)) {
        found.verdict = UpdateVerdict::UpToDate;
        return found;
    }
    if (!replyOk(replies.raw)) return found;
    const auto manifest = parseManifest(replies.manifest);
    if (!manifest) return found;
    if (manifest->id != id) {
        found.verdict = UpdateVerdict::FailedId;
        return found;
    }
    // 태그가 바뀌어도 판이 같거나 낮으면 새 판이 아니에요.
    if (!newerVersion(manifest->version, version)) {
        found.verdict = UpdateVerdict::UpToDate;
        return found;
    }
    const auto api = parseApiVersion(manifest->apiVersion);
    found = {UpdateVerdict::Available, manifest->version, api && apiCompatible(*api, app),
             release ? QStringLiteral("release") : QStringLiteral("branch"), release ? replies.latestTag : replies.defaultBranch,
             release ? QString() : replies.headSha, installed.kind == u"branch" && release};
    return found;
}

UpdateCheck::UpdateCheck(GithubClient& client, QObject* parent) : QObject(parent), client_(client) {}

void UpdateCheck::start(const QString& id, const QString& version, const SourceRecord& installed, ApiVersion app)
{
    if (running(id)) return;
    running_.insert(id, {});
    asked_.insert(id, {version, installed, app, {}});
    ask(id);
}

bool UpdateCheck::running(const QString& id) const { return running_.contains(id); }

void UpdateCheck::ask(const QString& id)
{
    const Asked& asked = asked_[id];
    const CheckReplies& replies = running_[id];
    const CheckCall call = nextCheckCall(asked.installed, replies);
    const RepoRef repo{asked.installed.owner, asked.installed.repo, {}};
    // 답이 오기 전에 이 객체가 지워지면 늦은 답은 버려요.
    const auto done = [self = QPointer<UpdateCheck>(this), id, call](const GithubReply& reply) {
        if (self) self->answered(id, call, reply);
    };
    switch (call) {
    case CheckCall::Latest: client_.fetchLatest(repo, done); return;
    case CheckCall::Repo: client_.repository(repo, done); return;
    // 기본 가지 이름이 바뀌었으면 저장소 답의 새 이름을 따라가요.
    case CheckCall::BranchHead: client_.branchHead(repo, replies.defaultBranch, done); return;
    case CheckCall::RawManifest: client_.rawManifest(repo, checkRef(asked.installed, replies), done); return;
    case CheckCall::Done: break;
    }
    const Asked ended = asked_.take(id);
    const UpdateFound found = checkResult(ended.installed, id, ended.version, running_.take(id), ended.app);
    emit finished(id, found, ended.limitedUntil);
}

void UpdateCheck::answered(const QString& id, CheckCall call, const GithubReply& reply)
{
    if (!running_.contains(id)) return;
    CheckReplies& replies = running_[id];
    if (reply.outcome == GithubOutcome::Limited) asked_[id].limitedUntil = reply.limitedUntil;
    switch (call) {
    case CheckCall::Latest:
        replies.latest = reply.outcome;
        if (const auto release = parseRelease(reply.body)) replies.latestTag = release->tag;
        break;
    case CheckCall::Repo:
        replies.repo = reply.outcome;
        if (const auto info = parseRepo(reply.body)) replies.defaultBranch = info->defaultBranch;
        break;
    case CheckCall::BranchHead:
        replies.head = reply.outcome;
        replies.headSha = parseSha(reply.body).value_or(QString());
        break;
    case CheckCall::RawManifest:
        replies.raw = reply.outcome;
        replies.manifest = reply.body;
        break;
    case CheckCall::Done: break;
    }
    ask(id);
}
}
