// [0.8.0 8.13] specs/features/0.8.0-addon-code.md
#include "AddonInstallController.h"
#include "AddonHost.h"
#include "AddonLook.h"
#include "Constants.h"
#include "Installer.h"
#include "Manifest.h"
#include "PluginCatalog.h"
#include "UpdateCheck.h"
#include <kgc/addon/Errors.h>
#include <kgc/app/i18n/Translator.h>
#include <kgc/ui/EngineGuard.h>
#include <QCoreApplication>
namespace kgc::addon {
AddonInstallController::AddonInstallController(AddonHost& host, Installer& installer, kgc::app::i18n::Translator& translator,
                                               QObject* parent)
    : QObject(parent), host_(host), installer_(installer), translator_(translator)
{
    Q_ASSERT(!instance_);
    instance_ = this;
    connect(&installer_, &Installer::jobChanged, this, &AddonInstallController::jobTaken);
    connect(&installer_, &Installer::armedChanged, this, &AddonInstallController::armedChanged);
    connect(&installer_, &Installer::previewChanged, this, &AddonInstallController::previewChanged);
    connect(&installer_, &Installer::succeeded, this, &AddonInstallController::jobSucceeded);
    connect(&installer_, &Installer::failed, this, &AddonInstallController::jobFailed);
    connect(&installer_, &Installer::checked, this, &AddonInstallController::checkDone);
    // 창의 글과 오류 글은 읽을 때 지금 언어로 만들어요: 열린 창도 언어를 바꾸면 곧바로 바뀌어요.
    connect(&translator_, &kgc::app::i18n::Translator::languageChanged, this, [this] {
        emit previewChanged();
        emit errorTextChanged();
    });
}

AddonInstallController* AddonInstallController::create(QQmlEngine* engine, QJSEngine*)
{
    return kgc::ui::appEngineOnly(engine, instance_.data());
}

kgc::app::job::Job* AddonInstallController::job() const { return job_.data(); }

bool AddonInstallController::armed() const { return installer_.armed(); }

QVariantMap AddonInstallController::preview() const
{
    if (!rollbackId_.isEmpty()) return rollbackPreview();
    const auto facts = installer_.preview();
    if (!facts) return {};
    PreviewFacts look;
    look.kind = facts->kind;
    look.name = textIn(facts->name, translator_.language());
    look.version = facts->version;
    look.fromVersion = facts->keptVersion;
    look.author = facts->author;
    look.sourceText = sourceText(SourceView{{}, facts->owner, facts->repo, facts->release, facts->ref, {}, {}});
    look.needs = facts->needs;
    look.app = facts->app;
    look.compatible = facts->compatible;
    look.refIgnored = facts->refIgnored;
    look.sourceChangesTag = facts->newRelease;
    QVariantMap texts = previewTexts(look);
    texts.insert(QStringLiteral("kind"), facts->kind);
    return texts;
}

QVariantMap AddonInstallController::rollbackPreview() const
{
    // 쓸 수 없는 보관 버전의 까닭 창이에요: 사실은 그 플러그인의 기록(previous.json, previous/plugin.json)이에요.
    const PluginRecord* record = host_.catalog().find(rollbackId_);
    if (!record || !record->install.previous) return {};
    const SourceRecord& kept = *record->install.previous;
    const QString name = record->found.manifest ? textIn(record->found.manifest->name, translator_.language()) : QString();
    PreviewFacts look;
    look.kind = QStringLiteral("rollback");
    look.name = name.isEmpty() ? rollbackId_ : name;
    look.version = kept.pluginVersion;
    look.sourceText = sourceText(SourceView{kept.url, kept.owner, kept.repo, kept.kind == u"release", kept.ref, kept.commit,
                                            kept.installedAt});
    look.needs = record->install.previousApi;
    look.app = apiText({kApiMajor, kApiMinor});
    look.compatible = false;
    QVariantMap texts = previewTexts(look);
    texts.insert(QStringLiteral("kind"), look.kind);
    return texts;
}

QString AddonInstallController::errorText() const { return error_ ? kgc::addon::errorText(*error_, errorDetail_) : QString(); }

void AddonInstallController::fetch(const QString& address)
{
    clearError();
    rowJob_ = false;
    const auto started = installer_.fetch(address);
    if (!started) setError(started.error(), {});
}

void AddonInstallController::fetchUpdate(const QString& id)
{
    clearError();
    rowJob_ = false;
    const auto started = installer_.fetchUpdate(id);
    if (!started) setError(started.error(), {});
}

void AddonInstallController::confirm()
{
    // 만든 작업의 끝(시동 포함)은 succeeded·failed로만 와요. 돌려받는 값은 곧바로 거부뿐이고 그때는 창이 없으니 보이지 않아요.
    static_cast<void>(installer_.confirm());
}

void AddonInstallController::cancel()
{
    if (!rollbackId_.isEmpty()) {
        rollbackId_.clear();
        emit previewChanged();
        return;
    }
    installer_.cancel();
}

void AddonInstallController::checkUpdate(const QString& id)
{
    // 거부(작업 중·GitHub에서 설치하지 않음)는 그 단추가 흐리거나 없는 때라 화면에 따로 보이지 않아요.
    static_cast<void>(installer_.checkUpdate(id));
}

void AddonInstallController::previewRollback(const QString& id)
{
    const PluginRecord* record = host_.catalog().find(id);
    if (!record || !record->install.previous) return;
    rollbackId_ = id;
    emit previewChanged();
}

void AddonInstallController::rollback(const QString& id)
{
    rowJob_ = true;
    const auto started = installer_.rollback(id);
    if (!started) emit toast(kgc::addon::errorText(started.error()));
}

void AddonInstallController::remove(const QString& id)
{
    rowJob_ = true;
    const auto started = installer_.remove(id);
    if (!started) emit toast(kgc::addon::errorText(started.error()));
}

void AddonInstallController::setError(kgc::app::errors::ErrorCode error, const QString& detail)
{
    error_ = error;
    errorDetail_ = detail;
    emit errorTextChanged();
}

void AddonInstallController::clearError()
{
    if (!error_) return;
    error_.reset();
    errorDetail_.clear();
    emit errorTextChanged();
}

void AddonInstallController::jobTaken()
{
    // 끝난 작업은 JobView에 남기지 않아요: 실패 글은 오류 글이나 토스트 하나로만 보여요.
    using State = kgc::app::job::Job::State;
    auto* job = installer_.job();
    if (job && job->state() != State::Pending && job->state() != State::Running) job = nullptr;
    job_ = job;
    if (job) {
        connect(job, &kgc::app::job::Job::finished, this, [this, job] {
            if (job_ != job) return;
            job_.clear();
            emit jobChanged();
        });
    }
    emit jobChanged();
}

void AddonInstallController::jobSucceeded(const QString& kind, const QString& name, const QString& version)
{
    // 이름·판은 플러그인 글이라 한 번에 채워요(이름에 든 %1이 판을 먹지 않게).
    const auto text = [](const char* source) { return QCoreApplication::translate("Addon", source); };
    if (kind == u"install") emit toast(text(QT_TRANSLATE_NOOP("Addon", "설치 완료: %1 %2")).arg(name, version));
    else if (kind == u"update") emit toast(text(QT_TRANSLATE_NOOP("Addon", "업데이트 완료: %1 %2")).arg(name, version));
    else if (kind == u"rollback") emit toast(text(QT_TRANSLATE_NOOP("Addon", "이전 버전으로 되돌리기 완료: %1 %2")).arg(name, version));
    else if (kind == u"remove") emit toast(text(QT_TRANSLATE_NOOP("Addon", "지우기 완료: %1")).arg(name));
}

void AddonInstallController::jobFailed(kgc::app::errors::ErrorCode error, const QString& detail)
{
    // 한 실패에 글 하나예요: 설치·업데이트는 주소 칸 아래, 되돌리기·지우기는 토스트예요.
    if (rowJob_) emit toast(kgc::addon::errorText(error, detail));
    else setError(error, detail);
}

void AddonInstallController::checkDone(const QString&, const UpdateFound& found, const QDateTime& limitedUntil)
{
    // 줄의 짧은 글("확인 실패")에는 까닭이 없어서 요청 한도는 주소 칸 아래에도 풀리는 지역 시각과 함께 보여요.
    if (found.verdict != UpdateVerdict::Limited) return;
    setError(make(AddonError::GithubLimited), limitedUntil.toLocalTime().toString(QStringLiteral("HH:mm")));
}
}
