// [0.7.0 5.3 5.10 5.11] specs/features/0.7.0-mission-code.md
#include "MissionServicePrivate.h"
#include "Constants.h"
#include "Events.h"
#include "MissionEdits.h"
#include "MissionRows.h"
#include "MissionText.h"
#include <kgc/app/log/Log.h>
#include <kgc/app/scheduler/Timeout.h>
#include <kgc/mission/Errors.h>
#include <QCoreApplication>
namespace kgc::mission {
namespace {
using kgc::app::job::Job;
bool rowError(const std::optional<kgc::app::errors::ErrorCode>& error)
{
    return error == make(MissionError::Unsupported) || error == make(MissionError::BadItem);
}
QString errorName(const std::optional<kgc::app::errors::ErrorCode>& error)
{
    return error ? missionErrorName(*error) : QString();
}
}
void MissionService::Private::transferEnded(const TransferResult& result)
{
    switch (result.kind) {
    case MissionTransferKind::Upload: uploadEnded(result); break;
    case MissionTransferKind::Download: checking ? confirmEnded(result) : readEnded(result); break;
    case MissionTransferKind::Clear: clearEnded(result); break;
    }
}
void MissionService::Private::uploadEnded(const TransferResult& result)
{
    switch (result.end) {
    case ProtocolEnd::Done: {
        watch.uploaded(result.missionId);
        rejectRunning = true;
        reject->start(kRejectWindow);
        if (needsReadBack(rules, vehicleClass, plan.entries)) {
            confirm(false);
            return;
        }
        const bool changed = replaceList(decodeMission(rules, result.items).entries, true);
        state = MissionListState::Known;
        KGC_LOG_INFO(kCategory, MissionEvent::UploadFinished, "Mission upload finished: %1 items", plan.entries.size());
        finish({MissionTransferKind::Upload, TransferEnd::Done, std::nullopt, 0, false}, QList<MissionReadBack>{}, changed);
        return;
    }
    case ProtocolEnd::Unknown:
        KGC_LOG_WARN(kCategory, MissionEvent::UploadUnknown, "Mission upload end unknown, reading back");
        confirm(true);
        return;
    case ProtocolEnd::Failed: case ProtocolEnd::Cancelled: {
        const int row = rowError(result.error) ? rowOfSeq(rules.homeIsItem(), result.lastSeq, int(plan.entries.size())) : 0;
        writeFailed(result, row, lastItemOut);
        return;
    }
    }
}
// 보내기(와 그 확인)가 실패하거나 취소되면 기체에 무엇이 남았는지 몰라 다시 받아요(§5.10 Writing).
// forgetWatch는 마지막 항목이 나간 뒤의 보내기 끝이에요(그 보내기의 거부 글과 닿은 항목을 지워요).
void MissionService::Private::writeFailed(const TransferResult& result, int row, bool forgetWatch)
{
    if (forgetWatch) watch.forget();
    state = rules.keepsOldOnFailure() ? MissionListState::Unknown : MissionListState::Mixed;
    pendingRead = ReadCause::ReadBack;
    if (result.end == ProtocolEnd::Cancelled) {
        KGC_LOG_INFO(kCategory, MissionEvent::TransferCancelled, "Mission transfer cancelled: %1", QStringLiteral("upload"));
        finish({MissionTransferKind::Upload, TransferEnd::Cancelled, std::nullopt, 0, false}, std::nullopt, false);
        return;
    }
    KGC_LOG_WARN(kCategory, MissionEvent::UploadFailed, "Mission upload failed: %1, item %2", errorName(result.error), row);
    finish({MissionTransferKind::Upload, TransferEnd::Failed, result.error, row, false}, std::nullopt, false);
}
void MissionService::Private::confirm(bool unknownEnd)
{
    fromUnknown = unknownEnd;
    checking = true;
    job->setCancellable(false);
    job->setStep(QString::fromUtf8(QT_TRANSLATE_NOOP("Job", "미션 확인 중")));
    job->setProgress(-1);
    done = 0;
    total = 0;
    writeStep = MissionWriteStep::Checking;
    emit q.syncChanged();
    transfer->start(MissionProtocol::download(), MissionTransferKind::Download, job);
}
void MissionService::Private::confirmEnded(const TransferResult& result)
{
    if (result.end != ProtocolEnd::Done) {
        writeFailed({MissionTransferKind::Upload, ProtocolEnd::Failed, result.error, {}, 0, -1}, 0, false);
        return;
    }
    auto decoded = decodeMission(rules, result.items);
    listHome = decoded.home;
    if (!sameMission(rules, vehicleClass, plan, decoded.entries, true)) {
        watch.forget();
        const bool changed = replaceList(decoded.entries, false);
        state = MissionListState::Known;
        watch.looked(result.missionId);
        const auto error = make(MissionError::DifferentAfterSend);
        KGC_LOG_WARN(kCategory, MissionEvent::UploadFailed, "Mission upload failed: %1, item %2", missionErrorName(error), 0);
        finish({MissionTransferKind::Upload, TransferEnd::Failed, error, 0, false}, std::nullopt, changed);
        return;
    }
    if (fromUnknown) {
        watch.uploaded(result.missionId, true);
        rejectRunning = true;
        reject->start(kRejectWindow);
    } else {
        watch.looked(result.missionId);
    }
    // 기체가 값을 바꿔 저장할 수 있는 줄(Q1)은 저장한 값을 초안에 돌려줘요.
    QList<MissionReadBack> rows;
    for (qsizetype index = 0; index < plan.entries.size(); ++index) {
        const MissionEntry& entry = plan.entries.at(index);
        if (needsReadBack(rules, vehicleClass, {entry})) rows << MissionReadBack{entry.id, entry.item, decoded.entries.at(index).item};
    }
    const bool changed = replaceList(decoded.entries, true);
    state = MissionListState::Known;
    KGC_LOG_INFO(kCategory, MissionEvent::UploadFinished, "Mission upload finished: %1 items", plan.entries.size());
    finish({MissionTransferKind::Upload, TransferEnd::Done, std::nullopt, 0, false}, rows, changed);
}
void MissionService::Private::readEnded(const TransferResult& result)
{
    if (result.end == ProtocolEnd::Done) {
        auto decoded = decodeMission(rules, result.items);
        listHome = decoded.home;
        watch.looked(result.missionId);
        const int count = int(decoded.entries.size());
        const bool changed = replaceList(std::move(decoded.entries), false);
        state = MissionListState::Known;
        KGC_LOG_INFO(kCategory, MissionEvent::DownloadFinished, "Mission download finished: %1 items", count);
        finish({MissionTransferKind::Download, TransferEnd::Done, std::nullopt, 0, false}, std::nullopt, changed);
        return;
    }
    const bool cancelled = result.end == ProtocolEnd::Cancelled;
    // 앞 목록을 쓰던 받기가 끊겨 잘렸거나 취소되면 앞 목록을 그대로 아는 것으로 둬요(§5.10 Reading).
    const bool keep = listKnown() && (cancelled || !linkOk() || pendingRead == ReadCause::Regained);
    if (readFrom == MissionListState::Mixed) state = MissionListState::Mixed;
    else state = keep ? MissionListState::Known : MissionListState::Failed;
    if (cancelled) {
        pendingRead.reset();
        KGC_LOG_INFO(kCategory, MissionEvent::TransferCancelled, "Mission transfer cancelled: %1", QStringLiteral("download"));
        finish({MissionTransferKind::Download, TransferEnd::Cancelled, std::nullopt, 0, false}, std::nullopt, false);
        return;
    }
    KGC_LOG_WARN(kCategory, MissionEvent::DownloadFailed, "Mission download failed: %1", errorName(result.error));
    finish({MissionTransferKind::Download, TransferEnd::Failed, result.error, 0, false}, std::nullopt, false);
}
void MissionService::Private::clearEnded(const TransferResult& result)
{
    if (result.end == ProtocolEnd::Done) {
        const bool changed = replaceList({}, false);
        watch.looked(result.missionId);
        state = MissionListState::Known;
        KGC_LOG_INFO(kCategory, MissionEvent::ClearFinished, "Mission clear finished");
        finish({MissionTransferKind::Clear, TransferEnd::Done, std::nullopt, 0, false}, std::nullopt, changed);
        return;
    }
    state = MissionListState::Unknown;
    pendingRead = ReadCause::ReadBack;
    KGC_LOG_WARN(kCategory, MissionEvent::ClearFailed, "Mission clear failed: %1", errorName(result.error));
    finish({MissionTransferKind::Clear, TransferEnd::Failed, result.error, 0, false}, std::nullopt, false);
}
// 같은 내용이면 목록·id·판 번호를 그대로 두어 듣는 쪽이 따라가지 않게 해요.
bool MissionService::Private::replaceList(QList<MissionEntry> entries, bool keepTexts)
{
    if (sameEntries(entries, list)) return false;
    list = std::move(entries);
    ++listRevision;
    watch.forget(keepTexts);
    return true;
}
void MissionService::Private::finish(TransferOutcome outcome, std::optional<QList<MissionReadBack>> rows, bool listChanged)
{
    outcome.automatic = automatic;
    if (!automatic) lastOutcome = outcome;
    const bool stepChanged = writeStep != MissionWriteStep::None;
    writeStep = MissionWriteStep::None;
    checking = false;
    lastItemOut = false;
    if (rows) emit q.sent(*rows);
    if (!refill() && stepChanged) emit q.syncChanged();
    if (listChanged) emit q.listChanged();
    emit q.transferFinished(outcome);
    if (!job) return;
    switch (outcome.end) {
    case TransferEnd::Done: job->succeed(); break;
    case TransferEnd::Failed: job->fail(*outcome.error, failureText(*outcome.error, outcome.row)); break;
    case TransferEnd::Cancelled: job->finishCancelled(); break;
    }
}
void MissionService::Private::jobEnded(Job* ended)
{
    if (job == ended) job = nullptr;
    ended->deleteLater();
    emit q.jobChanged();
    emit q.readinessChanged();
    maybeRead();
}
}
