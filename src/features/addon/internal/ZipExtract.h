// [0.8.0 7.6] specs/features/0.8.0-addon-code.md
#pragma once
#include "ZipRules.h"
#include <QByteArray>
#include <QString>
#include <atomic>
#include <functional>
#include <optional>
namespace kgc::addon {
// 풀기 하나의 결과예요(일꾼이 오류로 바꿔요).
struct ZipOutcome {
    std::optional<ZipFault> fault;     // 어긴 규칙(→ ZipUnsafe, NoManifest면 ZipNoManifest)
    QString writeFailed;               // 비지 않으면 쓰지 못한 경로(→ DownloadFailed, detail = 이 경로)
    bool cancelled = false;            // cancel이 참이 되어 멈춤(→ JobError::Cancelled)
    QByteArray commit;                 // parseSha(zipComment(zip))의 40자, 없으면 빈 값
};
// 파일은 stagingDir 아래에만 써요. 일꾼과 T12가 같은 함수를 불러요.
ZipOutcome extractZip(const QByteArray& zip, const QString& stagingDir, const std::atomic<bool>& cancel,
                      const std::function<void(int done, int total)>& progress = {});
}
