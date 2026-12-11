// [0.8.0 7.9 7.10 7.11] specs/features/0.8.0-addon-code.md
#include "Installer.h"
#include "Constants.h"
#include "Events.h"
#include "PluginCatalog.h"
#include "ProblemLog.h"
#include "SettingsStore.h"
#include "ZipExtract.h"
#include <kgc/addon/ModuleId.h>
#include <kgc/app/i18n/Translator.h>
#include <kgc/app/log/Log.h>
#include <kgc/app/net/Http.h>
#include <kgc/vehicle/registry/Vehicle.h>
#include <kgc/vehicle/registry/VehicleRegistry.h>
#include <kgc/vehicle/safety/ArmedPolicy.h>
#include <kgc/vehicle/states/VehicleStates.h>
#include <QDir>
#include <QHash>
#include <QStorageInfo>
#include <algorithm>
namespace kgc::addon {
namespace {
using kgc::app::errors::ErrorCode;
using kgc::app::errors::Result;
constexpr ApiVersion kInstallerApi{kApiMajor, kApiMinor};
using JobState = kgc::app::job::Job::State;

// 아직 끝나지 않은 작업이에요(대기 또는 도는 중).
bool jobOpen(const kgc::app::job::Job* job) { return job && (job->state() == JobState::Pending || job->state() == JobState::Running); }

// 로그의 오류 열거 이름이에요(설치 작업이 낼 수 있는 것).
QString installErrorName(ErrorCode error)
{
    if (error.module != kModuleId) return QStringLiteral("%1:%2").arg(error.module.value).arg(error.code);
    static const QHash<int, QString> names{
        {int(AddonError::BadManifest), QStringLiteral("BadManifest")}, {int(AddonError::MissingFile), QStringLiteral("MissingFile")},
        {int(AddonError::RecordFailed), QStringLiteral("RecordFailed")}, {int(AddonError::Armed), QStringLiteral("Armed")},
        {int(AddonError::BadAddress), QStringLiteral("BadAddress")}, {int(AddonError::RepoNotFound), QStringLiteral("RepoNotFound")},
        {int(AddonError::GithubLimited), QStringLiteral("GithubLimited")}, {int(AddonError::DownloadFailed), QStringLiteral("DownloadFailed")},
        {int(AddonError::DownloadTooLarge), QStringLiteral("DownloadTooLarge")}, {int(AddonError::ZipUnsafe), QStringLiteral("ZipUnsafe")},
        {int(AddonError::ZipNoManifest), QStringLiteral("ZipNoManifest")}, {int(AddonError::ApiOutdated), QStringLiteral("ApiOutdated")},
        {int(AddonError::SwapFailed), QStringLiteral("SwapFailed")}, {int(AddonError::IdMismatch), QStringLiteral("IdMismatch")},
        {int(AddonError::NotFromGithub), QStringLiteral("NotFromGithub")}, {int(AddonError::NoPrevious), QStringLiteral("NoPrevious")},
        {int(AddonError::JobRunning), QStringLiteral("JobRunning")}, {int(AddonError::AlreadyInstalled), QStringLiteral("AlreadyInstalled")},
        {int(AddonError::PreviousIncompatible), QStringLiteral("PreviousIncompatible")},
        {int(AddonError::PluginsDisabled), QStringLiteral("PluginsDisabled")}};
    return names.value(error.code, QString::number(error.code));
}

// 확인 결과를 목록의 상태와 로그 낱말로 바꿔요(§7.10).
std::pair<UpdateState, QString> checkVerdictOf(const UpdateFound& found)
{
    switch (found.verdict) {
    case UpdateVerdict::Available: return {UpdateState::Available, QStringLiteral("available ") + found.version};
    case UpdateVerdict::UpToDate: return {UpdateState::UpToDate, QStringLiteral("up to date")};
    case UpdateVerdict::FailedId: return {UpdateState::DifferentId, QStringLiteral("failed id")};
    case UpdateVerdict::Limited: return {UpdateState::Failed, QStringLiteral("limited")};
    case UpdateVerdict::Failed: break;
    }
    return {UpdateState::Failed, QStringLiteral("failed")};
}
}

Installer::Installer(AddonHost& host, const AddonDeps& deps, QString pluginsDir, QString recordsDir, QObject* parent)
    : QObject(parent), host_(host), deps_(deps), pluginsDir_(std::move(pluginsDir)), recordsDir_(std::move(recordsDir))
{
    client_ = new GithubClient(deps_.http, deps_.githubHost, this);
    check_ = new UpdateCheck(*client_, this);
    extract_ = new ZipExtract(this);
    // 빈 경로의 journal.json·.staging은 앱의 작업 폴더가 되므로 두 폴더가 모두 있을 때만 교체 기록을 둬요(§7.11).
    if (!pluginsDir_.isEmpty() && !recordsDir_.isEmpty()) journal_ = new InstallJournal(pluginsDir_, recordsDir_, this);
    connect(check_, &UpdateCheck::finished, this, &Installer::checkFinished);
    connect(extract_, &ZipExtract::finished, this, &Installer::extracted);
    // 일꾼은 맡긴 차례로 풀어요. 맡긴 것이 지금 작업의 하나뿐일 때만 진행을 넘겨요: 취소한 앞 작업의 진행은 그 끝보다 먼저 와서
    // 그 끝(extracted)이 목록에서 빠진 뒤에는 남지 않아요.
    connect(extract_, &ZipExtract::progressed, this, [this](int done, int total) {
        if (live(work_.serial) && extracting_.size() == 1 && extracting_.constFirst().first == work_.serial && total > 0)
            job_->setProgress(double(done) / total);
    });
    using kgc::vehicle::registry::VehicleRegistry;
    connect(&deps_.vehicles, &VehicleRegistry::vehicleAdded, this, &Installer::watchVehicle);
    connect(&deps_.vehicles, &VehicleRegistry::vehicleRemoved, this, &Installer::updateArmed);
    for (const auto& vehicle : deps_.vehicles.vehicles()) {
        if (vehicle) watchVehicle(vehicle);
    }
    armed_ = armed();
}

kgc::app::job::Job* Installer::job() const { return job_; }
std::optional<InstallPreview> Installer::preview() const { return preview_; }

bool Installer::armed() const
{
    using kgc::vehicle::safety::Decision;
    return deps_.policy.check(kgc::app::job::OperationKind::AddonInstall, kgc::vehicle::safety::VehicleScope::Any()) == Decision::Deny;
}

void Installer::watchVehicle(kgc::vehicle::registry::Vehicle* vehicle)
{
    connect(vehicle->states(), &kgc::vehicle::states::VehicleStates::armingChanged, this, &Installer::updateArmed);
    updateArmed();
}

void Installer::updateArmed()
{
    const bool now = armed();
    if (now == armed_) return;
    armed_ = now;
    emit armedChanged();
}

void Installer::recoverAtStart()
{
    // 폴더 읽기 앞이에요. 마치지 못했으면(NotDone) 그 S·T를 남겨 다음 시작이 마치게 해요.
    if (!host_.pluginsEnabled() || !journal_) return;
    if (journal_->recover() != Recovered::NotDone) journal_->clean();
}

bool Installer::recoverBeforeJob()
{
    Journal recovered;
    const Recovered result = journal_->recover(&recovered);
    if (result == Recovered::Finished || result == Recovered::Undone) {
        // 마친 지우기의 이름은 메모리에서도 빼고, 그 밖은 디스크의 판으로 다시 읽어요(목록에서 빠졌던 것도 곧바로 돌아와요).
        if (recovered.op == JournalOp::Remove && result == Recovered::Finished) {
            host_.forgetOrder(recovered.id);
            host_.problems().forget(recovered.id);
            host_.settings().forget(recovered.id);
            host_.catalog().remove(recovered.id);
        } else {
            host_.reloadOne(recovered.id);
        }
        // journal.json이 없어졌으니 그 교체의 S·T는 남은 것이에요.
        if (!recovered.staging.isEmpty()) removeTree(QDir(recordsDir_).filePath(recovered.staging));
        removeTree(QDir(recordsDir_).filePath(recovered.trash));
    }
    return !journal_->pending();
}

bool Installer::volumesDiffer() const
{
    const QStorageInfo plugins(pluginsDir_);
    const QStorageInfo records(recordsDir_);
    return plugins.device() != records.device() || plugins.rootPath() != records.rootPath();
}

std::optional<AddonError> Installer::refusal(Act act, const QString& id)
{
    // 곧바로 거부의 차례예요(§7.9 표). 업데이트 확인은 작업이 아니라 작업 중과 출처만 봐요.
    const bool asJob = act != Act::Check;
    if (asJob && !host_.pluginsEnabled()) return AddonError::PluginsDisabled;
    if (jobOpen(job_)) return AddonError::JobRunning;
    if (asJob && !journal_) return AddonError::RecordFailed;
    if (asJob && !recoverBeforeJob()) return AddonError::JobRunning;
    if (asJob && volumesDiffer()) {
        KGC_LOG_WARN(kCategory, AddonEvent::RecordFailed, "Plugin record failed: %1, %2", QStringLiteral("plugins"),
                     QStringLiteral("other volume"));
        return AddonError::RecordFailed;
    }
    if (asJob && armed()) return AddonError::Armed;
    if (act == Act::Fetch) return std::nullopt;
    const PluginRecord* record = host_.catalog().find(id);
    if ((act == Act::FetchUpdate || act == Act::Check) && (!record || !record->install.source)) return AddonError::NotFromGithub;
    if (act != Act::Rollback) return std::nullopt;
    if (!record || !record->install.previous) return AddonError::NoPrevious;
    const auto previousApi = parseApiVersion(record->install.previousApi);
    if (!previousApi || !apiCompatible(*previousApi, kInstallerApi)) return AddonError::PreviousIncompatible;
    return std::nullopt;
}

Result<void> Installer::fetch(const QString& address)
{
    if (const auto refused = refusal(Act::Fetch, {})) return std::unexpected(make(*refused));
    const auto repo = parseGithubUrl(address);
    if (!repo) return std::unexpected(make(AddonError::BadAddress));
    beginFetch(*repo, QStringLiteral("install"), {});
    return {};
}

Result<void> Installer::fetchUpdate(const QString& id)
{
    if (const auto refused = refusal(Act::FetchUpdate, id)) return std::unexpected(make(*refused));
    const SourceRecord source = *host_.catalog().find(id)->install.source;
    beginFetch(RepoRef{source.owner, source.repo, {}}, QStringLiteral("update"), id);
    return {};
}

void Installer::cancel()
{
    // 받기·풀기·창 동안만 취소해요. 교체가 시작되면(설치 중·되돌리는 중·지우는 중) 끝까지 가요.
    if (!jobOpen(job_) || !job_->cancellable()) return;
    extract_->cancel();
    if (work_.request) work_.request->abort();
    if (preview_) {
        preview_.reset();
        emit previewChanged();
    }
    job_->finishCancelled();
}

Result<void> Installer::rollback(const QString& id)
{
    if (const auto refused = refusal(Act::Rollback, id)) return std::unexpected(make(*refused));
    startJob(QStringLiteral("rollback"), QT_TRANSLATE_NOOP("Job", "되돌리는 중"), false);
    work_.id = id;
    work_.name = pluginName(id);
    if (armed()) {
        failJob(make(AddonError::Armed), {});
        return {};
    }
    stopPlugin(StopReason::Update, PluginState::RollingBack);
    swap(JournalOp::Rollback);
    return {};
}

Result<void> Installer::remove(const QString& id)
{
    if (const auto refused = refusal(Act::Remove, id)) return std::unexpected(make(*refused));
    startJob(QStringLiteral("remove"), QT_TRANSLATE_NOOP("Job", "지우는 중"), false);
    work_.id = id;
    work_.name = pluginName(id);
    // ① 시동 ② 엔진 멈춤 ③ 멈출 때 쓴 값까지 파일에 ④ 늦은 문제·설정이 기록 폴더를 다시 만들지 않게 잊기 ⑤·⑥은 swap.
    if (armed()) {
        failJob(make(AddonError::Armed), {});
        return {};
    }
    stopPlugin(StopReason::Removal, PluginState::Removing);
    host_.problems().flush();
    host_.settings().flush();
    host_.problems().forget(id);
    host_.settings().forget(id);
    swap(JournalOp::Remove);
    return {};
}

Result<void> Installer::checkUpdate(const QString& id)
{
    if (const auto refused = refusal(Act::Check, id)) return std::unexpected(make(*refused));
    if (check_->running(id)) return {};
    const PluginRecord* record = host_.catalog().find(id);
    const QString version = record->found.manifest ? record->found.manifest->version : QString();
    host_.catalog().setCheck(id, UpdateState::Checking, {});
    checkVersions_.insert(id, version);
    check_->start(id, version, *record->install.source, kInstallerApi);
    return {};
}

void Installer::checkFinished(const QString& id, const UpdateFound& found, const QDateTime& limitedUntil)
{
    // 확인하는 동안 업데이트·되돌리기·다시 읽기가 있었으면(결과가 지워졌거나 판이 바뀜) 늦은 결과는 버려요(6.6-10).
    const QString started = checkVersions_.take(id);
    const PluginRecord* record = host_.catalog().find(id);
    if (!record || record->check != UpdateState::Checking || !record->found.manifest || record->found.manifest->version != started)
        return;
    const auto [state, word] = checkVerdictOf(found);
    host_.catalog().setCheck(id, state, state == UpdateState::Available ? found.version : QString());
    KGC_LOG_INFO(kCategory, AddonEvent::UpdateChecked, "Plugin update check: %1, %2", id, word);
    emit checked(id, found, limitedUntil);
}

void Installer::startJob(const QString& kind, const char* step, bool cancellable)
{
    // 끝난 앞 작업은 화면이 이미 놓았어요. 새 작업이 그 자리를 이어받아요.
    if (job_) job_->deleteLater();
    work_ = Work{};
    work_.serial = ++serials_;
    work_.kind = kind;
    preview_.reset();
    job_ = new kgc::app::job::Job(kgc::app::job::OperationKind::AddonInstall, this);
    connect(job_, &kgc::app::job::Job::cancelRequested, this, &Installer::cancel);
    connect(job_, &kgc::app::job::Job::finished, this, &Installer::endJob);
    job_->setStep(QString::fromUtf8(step));
    job_->setCancellable(cancellable);
    emit jobChanged();
}

bool Installer::live(quint64 serial) const
{
    return serial == work_.serial && jobOpen(job_);
}

void Installer::failJob(ErrorCode error, const QString& detail)
{
    // 세부는 글에 %1이 있는 오류만 넘겨요(zip 규칙의 영어 세부, 풀리는 시각, id).
    const bool filled = error == make(AddonError::ZipUnsafe) || error == make(AddonError::GithubLimited)
                        || error == make(AddonError::AlreadyInstalled);
    const QString shown = filled ? detail : QString();
    const QString who = work_.id.isEmpty() ? work_.repo.owner + u'/' + work_.repo.repo : work_.id;
    KGC_LOG_WARN(kCategory, AddonEvent::InstallFailed, "Plugin install failed: %1, %2", who, installErrorName(error));
    if (preview_) {
        preview_.reset();
        emit previewChanged();
    }
    job_->fail(error, errorText(error, shown));
    emit failed(error, shown);
}

void Installer::endJob()
{
    // 교체 기록이 남았으면 그 S·받은 파일·T는 다음 recover()가 써요(§7.8).
    if (journal_ && journal_->pending()) return;
    const QDir records(recordsDir_);
    if (!work_.download.isEmpty()) removeTree(work_.download);
    // 일꾼이 아직 풀고 있으면 그 스테이징은 일꾼이 끝난 뒤에 지워요(extracted).
    const bool extracting = std::ranges::any_of(extracting_, [this](const auto& one) { return one.first == work_.serial; });
    if (!work_.staging.isEmpty() && !extracting) removeTree(records.filePath(work_.staging));
    if (!work_.trash.isEmpty()) removeTree(records.filePath(work_.trash));
}

QString Installer::pluginName(const QString& id) const
{
    // 토스트의 이름은 지금 언어로 골라요. plugin.json을 못 읽은 폴더는 폴더 이름이에요.
    const PluginRecord* record = host_.catalog().find(id);
    if (!record || !record->found.manifest) return id;
    return textIn(record->found.manifest->name, deps_.translator.language());
}
}
