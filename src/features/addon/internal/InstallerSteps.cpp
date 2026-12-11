// [0.8.0 7.5 7.6 7.8 7.9] specs/features/0.8.0-addon-code.md
#include "Installer.h"
#include "Constants.h"
#include "Events.h"
#include "FolderScan.h"
#include "PluginCatalog.h"
#include "ProblemLog.h"
#include "SettingsStore.h"
#include "ZipExtract.h"
#include <kgc/addon/ModuleId.h>
#include <kgc/app/i18n/Translator.h>
#include <kgc/app/job/Errors.h>
#include <kgc/app/log/Log.h>
#include <kgc/app/net/Http.h>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QUuid>
namespace kgc::addon {
namespace {
using kgc::app::errors::ErrorCode;
using kgc::app::errors::Result;
constexpr ApiVersion kStagingApi{kApiMajor, kApiMinor};

// GitHub 호출의 결과를 설치 쪽 오류로 바꿔요(§7.5).
AddonError installOutcomeError(GithubOutcome outcome)
{
    switch (outcome) {
    case GithubOutcome::NotFound: return AddonError::RepoNotFound;
    case GithubOutcome::Limited: return AddonError::GithubLimited;
    case GithubOutcome::TooLarge: return AddonError::DownloadTooLarge;
    case GithubOutcome::Outdated: return AddonError::ApiOutdated;
    default: return AddonError::DownloadFailed;
    }
}

QString freshUuid() { return QUuid::createUuid().toString(QUuid::Id128); }

// 교체 기록에 넣을 새 source.json이에요. url은 --github-host가 있어도 github.com의 주소예요(보이는 글).
QJsonObject installSource(const RepoRef& repo, bool release, const QString& ref, const QString& commit, const QString& version)
{
    SourceRecord record;
    record.url = QStringLiteral("https://github.com/") + repo.owner + u'/' + repo.repo;
    record.owner = repo.owner;
    record.repo = repo.repo;
    record.kind = release ? QStringLiteral("release") : QStringLiteral("branch");
    record.ref = ref;
    record.commit = commit;
    record.installedAt = QDateTime::currentDateTime();
    record.pluginVersion = version;
    return QJsonDocument::fromJson(writeSource(record)).object();
}
}

void Installer::beginFetch(const RepoRef& repo, const QString& kind, const QString& id)
{
    // 흐름: 1. 릴리스 정보(releases/latest, 없으면 repos로 기본 가지) 2. 받기 3. 풀기·검사 4. 창을 기다림(confirm·cancel).
    startJob(kind, QT_TRANSLATE_NOOP("Job", "릴리스 정보 받는 중"), true);
    work_.repo = repo;
    work_.id = id;
    KGC_LOG_INFO(kCategory, AddonEvent::InstallStarted, "Plugin install started: %1", repo.owner + u'/' + repo.repo);
    const quint64 serial = work_.serial;
    work_.request = client_->fetchLatest(repo, [this, serial](const GithubReply& reply) {
        if (live(serial)) releaseFetched(reply);
    });
}

void Installer::failOutcome(const GithubReply& reply)
{
    const QString until = reply.outcome == GithubOutcome::Limited ? reply.limitedUntil.toLocalTime().toString(QStringLiteral("HH:mm")) : QString();
    failJob(make(installOutcomeError(reply.outcome)), until);
}

void Installer::releaseFetched(const GithubReply& reply)
{
    if (reply.outcome == GithubOutcome::Ok) {
        const auto release = parseRelease(reply.body);
        work_.release = true;
        work_.ref = release->tag;
        startDownload(release->zipball);
        return;
    }
    if (reply.outcome != GithubOutcome::NoRelease) {
        failOutcome(reply);
        return;
    }
    // 릴리스가 없거나(404) 저장소가 없어요: 둘째 호출이 가려요.
    const quint64 serial = work_.serial;
    work_.request = client_->repository(work_.repo, [this, serial](const GithubReply& next) {
        if (live(serial)) repositoryFetched(next);
    });
}

void Installer::repositoryFetched(const GithubReply& reply)
{
    if (reply.outcome != GithubOutcome::Ok) {
        failOutcome(reply);
        return;
    }
    const auto info = parseRepo(reply.body);
    work_.repo.owner = info->owner;
    work_.repo.repo = info->repo;
    work_.release = false;
    work_.ref = info->defaultBranch;
    startDownload(client_->branchZip(work_.repo, work_.ref));
}

void Installer::startDownload(const QUrl& url)
{
    job_->setStep(QString::fromUtf8(QT_TRANSLATE_NOOP("Job", "받는 중")));
    job_->setProgress(-1);
    const QDir records(recordsDir_);
    records.mkpath(QStringLiteral(".download"));
    work_.download = records.filePath(QStringLiteral(".download/") + freshUuid() + QStringLiteral(".zip"));
    const quint64 serial = work_.serial;
    work_.request = client_->download(url, work_.download, [this, serial](const GithubReply& reply) {
        if (live(serial)) downloaded(reply);
    });
    connect(work_.request, &kgc::app::net::HttpRequest::progress, this, [this, serial](qint64 received, qint64 total) {
        if (live(serial)) job_->setProgress(total > 0 ? double(received) / double(total) : -1.0);
    });
}

void Installer::downloaded(const GithubReply& reply)
{
    if (reply.outcome != GithubOutcome::Ok) {
        failOutcome(reply);
        return;
    }
    job_->setStep(QString::fromUtf8(QT_TRANSLATE_NOOP("Job", "파일 확인 중")));
    job_->setProgress(-1);
    work_.staging = QStringLiteral(".staging/") + freshUuid();
    const QString staging = QDir(recordsDir_).filePath(work_.staging);
    extracting_.append({work_.serial, staging});
    extract_->extract(work_.download, staging);
}

void Installer::extracted(std::optional<ErrorCode> error, const QString& detail, const QByteArray& commit)
{
    if (extracting_.isEmpty()) return;
    const auto [serial, staging] = extracting_.takeFirst();
    // 그 작업이 이미 끝났어요(취소): 일꾼이 다 쓴 뒤라 이제 그 스테이징을 지워요.
    if (!live(serial)) {
        removeTree(staging);
        return;
    }
    if (error == kgc::app::job::make(kgc::app::job::JobError::Cancelled)) return;
    if (error) {
        failJob(*error, detail);
        return;
    }
    work_.commit = QString::fromLatin1(commit);
    checkStaging();
}

void Installer::checkStaging()
{
    // GUI 스레드에서 스테이징을 폴더 읽기와 같은 규칙으로 봐요: plugin.json → 네이티브 코드 → 선언한 파일.
    const QString staging = QDir(recordsDir_).filePath(work_.staging);
    QFile file(staging + QStringLiteral("/plugin.json"));
    const auto manifest = file.open(QIODevice::ReadOnly) ? parseManifest(file.read(kManifestMaxBytes + 1))
                                                         : std::unexpected(ManifestProblem{ManifestFailure::NotJson, {}});
    if (!manifest) {
        failJob(make(AddonError::BadManifest), {});
        return;
    }
    if (hasNativeCode(staging)) {
        const QFileInfo folder(staging);
        const Found found = scanOne(folder.absolutePath(), folder.fileName(), kStagingApi);
        failJob(make(AddonError::ZipUnsafe), zipFaultText(ZipFault{ZipRule::Native, found.detail}));
        return;
    }
    if (missingFile(*manifest, staging)) {
        failJob(make(AddonError::MissingFile), {});
        return;
    }
    work_.manifest = *manifest;
    if (const auto refused = sameIdRefusal()) {
        failJob(make(*refused), work_.manifest->id);
        return;
    }
    fillPreview();
}

std::optional<AddonError> Installer::sameIdRefusal()
{
    const QString fresh = work_.manifest->id;
    if (work_.kind == u"update") return fresh == work_.id ? std::nullopt : std::optional(AddonError::IdMismatch);
    work_.id = fresh;
    const QFileInfo live(QDir(pluginsDir_).filePath(fresh));
    if (!live.exists() && !live.isSymLink()) return std::nullopt;
    // 같은 저장소에서 설치한 것이면 설치가 업데이트가 돼요(6.6-9). 손으로 넣은 것·다른 저장소는 거부예요.
    const PluginRecord* record = host_.catalog().find(fresh);
    const bool sameRepo = record && record->install.source
        && record->install.source->owner.compare(work_.repo.owner, Qt::CaseInsensitive) == 0
        && record->install.source->repo.compare(work_.repo.repo, Qt::CaseInsensitive) == 0;
    if (!sameRepo) return AddonError::AlreadyInstalled;
    work_.kind = QStringLiteral("update");
    return std::nullopt;
}

void Installer::fillPreview()
{
    const Manifest& manifest = *work_.manifest;
    InstallPreview preview;
    preview.kind = work_.kind;
    preview.id = work_.id;
    preview.name = manifest.name;
    preview.version = manifest.version;
    preview.author = manifest.author;
    preview.owner = work_.repo.owner;
    preview.repo = work_.repo.repo;
    preview.release = work_.release;
    preview.ref = work_.ref;
    preview.needs = manifest.apiVersion;
    preview.app = QStringLiteral("%1.%2").arg(kApiMajor).arg(kApiMinor);
    const auto needs = parseApiVersion(manifest.apiVersion);
    preview.compatible = needs && apiCompatible(*needs, kStagingApi);
    preview.refIgnored = !work_.repo.pastedRef.isEmpty();
    if (work_.kind == u"update") {
        // 판이 낮거나 같아도 창 ⑧로 가요(지금 판은 보관돼요). newerVersion은 업데이트 확인만 봐요.
        const PluginRecord* record = host_.catalog().find(work_.id);
        if (record && record->found.manifest) preview.keptVersion = record->found.manifest->version;
        if (record && record->install.source && record->install.source->kind == u"branch" && work_.release)
            preview.newRelease = work_.ref;
    }
    preview_ = preview;
    emit previewChanged();
}

Result<void> Installer::confirm()
{
    // 창 ⑥·⑧의 확인이에요. 미리 보기가 없거나 호환 안 됨(⑦, 닫기만)이면 아무것도 하지 않아요.
    if (!preview_ || !preview_->compatible || !live(work_.serial)) return {};
    if (armed()) {
        failJob(make(AddonError::Armed), {});
        return {};
    }
    const bool update = work_.kind == u"update";
    job_->setStep(QString::fromUtf8(QT_TRANSLATE_NOOP("Job", "설치 중")));
    job_->setProgress(-1);
    job_->setCancellable(false);
    work_.name = textIn(work_.manifest->name, deps_.translator.language());
    preview_.reset();
    emit previewChanged();
    if (update) {
        stopPlugin(StopReason::Update, PluginState::Updating);
    } else {
        // 손으로 뺀 같은 이름의 폴더가 남긴 보관 판·자리·끄기 표시를 새 플러그인이 이어받지 않게 해요(6.6-8).
        const QString records = QDir(recordsDir_).filePath(work_.id);
        removeTree(records + QStringLiteral("/previous"));
        QFile::remove(records + QStringLiteral("/previous.json"));
        host_.forgetOrder(work_.id);
    }
    swap(update ? JournalOp::Update : JournalOp::Install);
    return {};
}

void Installer::stopPlugin(StopReason reason, PluginState state)
{
    host_.stop(work_.id, reason);
    host_.catalog().setState(work_.id, state);
}

void Installer::swap(JournalOp op)
{
    // 첫 이름 바꾸기 바로 앞의 시동 검사예요(JobArmWatch가 아직 없어 걸음마다 봐요). 아무것도 옮기지 않아요.
    if (armed()) {
        swapFailed(make(AddonError::Armed));
        return;
    }
    Journal journal;
    journal.op = op;
    journal.id = work_.id;
    journal.trash = QStringLiteral(".trash/") + freshUuid();
    work_.trash = journal.trash;
    if (op == JournalOp::Install || op == JournalOp::Update) {
        journal.staging = work_.staging;
        journal.source = installSource(work_.repo, work_.release, work_.ref, work_.commit, work_.manifest->version);
    }
    const quint64 serial = work_.serial;
    journal_->run(journal, [this, serial](const Result<void>& result) { swapped(serial, result); });
}

void Installer::swapFailed(ErrorCode error)
{
    failJob(error, error == make(AddonError::AlreadyInstalled) ? work_.id : QString());
    const QFileInfo live(QDir(pluginsDir_).filePath(work_.id));
    if (work_.kind == u"remove") {
        // ③에서 쓴 파일을 다시 읽어요: 아무것도 잃지 않아요.
        host_.problems().load({work_.id});
        host_.settings().load({work_.id});
        host_.reloadOne(work_.id);
    } else if (work_.kind != u"install" || (error == make(AddonError::RecordFailed) && (live.exists() || live.isSymLink()))) {
        // 그때 디스크에 있는 판이 다시 돌아요(마치지 못했으면 폴더가 없어 목록에서 빠지고 다음 recover()가 마쳐요).
        host_.reloadOne(work_.id);
    }
}

void Installer::swapped(quint64 serial, Result<void> result)
{
    if (!live(serial)) return;
    if (!result) {
        swapFailed(result.error());
        return;
    }
    const QString id = work_.id;
    const QString kind = work_.kind;
    if (kind == u"remove") {
        // 교체 기록이 파일에서 뺀 이름을 메모리에서도 빼요(그러지 않으면 다음 ▲▼가 옛 기록을 다시 써요).
        host_.forgetOrder(id);
        host_.catalog().remove(id);
        KGC_LOG_INFO(kCategory, AddonEvent::Removed, "Plugin removed: %1", id);
        job_->succeed();
        emit succeeded(kind, work_.name, {});
        return;
    }
    host_.reloadOne(id);
    QString version;
    if (kind == u"rollback") {
        const PluginRecord* record = host_.catalog().find(id);
        version = record && record->found.manifest ? record->found.manifest->version : QString();
        KGC_LOG_INFO(kCategory, AddonEvent::RolledBack, "Plugin rolled back: %1 %2", id, version);
    } else {
        version = work_.manifest->version;
        const QString source = work_.repo.owner + u'/' + work_.repo.repo + (work_.release ? QStringLiteral(" release ") : QStringLiteral(" branch "))
                               + work_.ref;
        KGC_LOG_INFO(kCategory, AddonEvent::Installed, "Plugin installed: %1 %2, %3 at %4", id, version, source, work_.commit);
    }
    job_->succeed();
    emit succeeded(kind, work_.name, version);
}
}
