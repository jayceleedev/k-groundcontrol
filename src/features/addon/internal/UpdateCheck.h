// [0.8.0 7.10] specs/features/0.8.0-addon-code.md
#pragma once
#include "GithubClient.h"
#include "SourceRecord.h"
#include "Versions.h"
#include <QByteArray>
#include <QDateTime>
#include <QHash>
#include <QObject>
#include <QString>
#include <optional>
namespace kgc::addon {
// 업데이트 확인이 다음에 할 호출이에요(Done = 결과를 낼 때).
enum class CheckCall { Latest, Repo, BranchHead, RawManifest, Done };
struct CheckReplies {                        // 지금까지 받은 답
    std::optional<GithubOutcome> latest; QString latestTag;
    std::optional<GithubOutcome> repo; QString defaultBranch;
    std::optional<GithubOutcome> head; QString headSha;
    std::optional<GithubOutcome> raw; QByteArray manifest;
};
enum class UpdateVerdict { UpToDate, Available, Failed, FailedId, Limited };
// 확인의 결과예요. kind·ref·commit: 찾은 새 출처(commit은 가지일 때 SHA)
struct UpdateFound { UpdateVerdict verdict = UpdateVerdict::Failed; QString version; bool compatible = false;
                     QString kind; QString ref; QString commit; bool sourceChanges = false; };
CheckCall nextCheckCall(const SourceRecord& installed, const CheckReplies& replies);
QString checkRef(const SourceRecord& installed, const CheckReplies& replies);   // RawManifest의 ref
UpdateFound checkResult(const SourceRecord& installed, const QString& id, const QString& version,
                        const CheckReplies& replies, ApiVersion app);
// 업데이트 확인 하나를 돌려요: nextCheckCall이 고른 호출을 차례로 하고 끝나면 checkResult를 내요(플러그인마다 하나).
class UpdateCheck : public QObject {
    Q_OBJECT
public:
    UpdateCheck(GithubClient& client, QObject* parent);
    void start(const QString& id, const QString& version, const SourceRecord& installed, ApiVersion app);
    bool running(const QString& id) const;
signals:
    void finished(const QString& id, const kgc::addon::UpdateFound& found, const QDateTime& limitedUntil);
private:
    // 확인 하나가 쥔 것이에요(답은 running_에 둬요).
    struct Asked { QString version; SourceRecord installed; ApiVersion app{}; QDateTime limitedUntil; };
    void ask(const QString& id);                                        // 다음 호출을 보내거나 끝내요
    void answered(const QString& id, CheckCall call, const GithubReply& reply);
    GithubClient& client_;
    QHash<QString, CheckReplies> running_;
    QHash<QString, Asked> asked_;
};
}
