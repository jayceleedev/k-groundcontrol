// [0.8.0 7.6] specs/features/0.8.0-addon-code.md
#pragma once
#include "ZipRules.h"
#include <kgc/app/errors/ErrorCode.h>
#include <QByteArray>
#include <QObject>
#include <QString>
#include <QThread>
#include <atomic>
#include <functional>
#include <memory>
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
// 받은 zip을 일꾼 스레드 하나에서 스테이징 폴더로 풀어요. 결과는 GUI 스레드로 큐를 거쳐 와요.
class ZipExtract : public QObject {
    Q_OBJECT
public:
    explicit ZipExtract(QObject* parent);
    ~ZipExtract() override;           // 멈춤을 알리고 일꾼을 기다려요
    void extract(const QString& zipPath, const QString& stagingDir);
    void cancel();                    // 다음 항목 앞에서 멈춰요
signals:
    void progressed(int done, int total);
    void finished(std::optional<kgc::app::errors::ErrorCode> error, const QString& detail, const QByteArray& commit);
private:
    QThread thread_;
    QObject* worker_ = nullptr;                    // thread_에 사는 문맥(일을 그 스레드에서 돌려요)
    std::shared_ptr<std::atomic<bool>> stop_;      // 지금 풀기의 멈춤 표시(풀기마다 새것)
};
}
