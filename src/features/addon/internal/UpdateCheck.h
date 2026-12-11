// [0.8.0 7.10] specs/features/0.8.0-addon-code.md
#pragma once
#include "GithubClient.h"
#include "SourceRecord.h"
#include "Versions.h"
#include <QByteArray>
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
}
