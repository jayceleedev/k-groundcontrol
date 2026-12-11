// [0.8.0 7.9] specs/features/0.8.0-addon-code.md
#pragma once
#include "AddonHost.h"
#include "AddonLook.h"
#include "InstallJournal.h"
#include "UpdateCheck.h"
#include <kgc/addon/AddonService.h>
#include <kgc/addon/Errors.h>
#include <kgc/app/errors/Result.h>
#include <kgc/app/job/Job.h>
#include <QHash>
#include <QJsonValue>
#include <QList>
#include <QObject>
#include <QPointer>
#include <QString>
#include <QUrl>
#include <optional>
#include <utility>
namespace kgc::app::net { class HttpRequest; }
namespace kgc::vehicle::registry { class Vehicle; }
namespace kgc::addon {
class ZipExtract;
// 설치·업데이트 확인 창이 보일 사실이에요(글은 화면이 읽을 때마다 그때 언어로 만들어요).
struct InstallPreview {
    QString kind;              // "install" | "update"
    QString id;
    QJsonValue name;           // 새 plugin.json의 name 그대로(글 또는 언어 → 글 객체)
    QString version; QString author;
    QString owner; QString repo;  // 받은 저장소(full_name의 꼴)
    bool release = true;       // 릴리스에서 받음(거짓 = 기본 가지)
    QString ref;               // 태그 또는 가지 이름
    QString needs; QString app;   // plugin.json apiVersion, 이 앱의 API
    bool compatible = false;
    QString keptVersion;       // 업데이트: 되돌리기용으로 남길 지금 버전(창의 fromVersion)
    bool refIgnored = false;   // 주소의 /tree/·/releases/tag/를 쓰지 않음
    QString newRelease;        // 가지 설치가 릴리스로 바뀜: 그 태그(창의 sourceChangesTag)
};
// GitHub 설치·업데이트·되돌리기·지우기를 Job(AddonInstall) 하나로 지휘하고 업데이트 확인을 돌려요.
// 돌려주는 Result는 곧바로 거부(작업을 만들지 않음)만이고, 만든 작업의 끝은 succeeded·failed로 알려요.
class Installer : public QObject {
    Q_OBJECT
public:
    /** 설치 일을 맡을 준비를 해요: GitHub 호출, 업데이트 확인, zip 일꾼, (두 폴더가 있으면) 교체 기록을 자식으로 만들어요.
     * 입력: 지휘자 host(이름·목록·멈춤·다시 읽기), 앱 의존 deps(Http·ArmedPolicy·등록부·번역기·--github-host),
     *       플러그인 폴더 pluginsDir와 기록 폴더 recordsDir(못 만들었거나 잠금을 못 잡았으면 ""), 부모 parent(AddonHost)예요.
     * 출력: 작업이 없는 설치기예요. 기체가 생기고 없어지거나 시동이 바뀔 때마다 armed()를 다시 봐요.
     * 실패: 없어요. 폴더 하나라도 ""이면 교체 기록이 없어 작업은 모두 RecordFailed로 곧바로 거부돼요(§7.11).
     */
    Installer(AddonHost& host, const AddonDeps& deps, QString pluginsDir, QString recordsDir, QObject* parent);
    /** 지금 또는 마지막 설치 작업을 알려 줘요.
     * 입력: 없어요.
     * 출력: 마지막으로 만든 Job(끝났어도 다음 작업이 생길 때까지 남아요), 없으면 nullptr예요.
     * 실패: 없어요.
     */
    kgc::app::job::Job* job() const;
    /** 확인 창(⑥·⑦·⑧)이 보일 사실이에요.
     * 입력: 없어요.
     * 출력: 받기·검사가 끝나 창을 기다리는 동안의 InstallPreview예요. 그 밖에는 빈 값이에요.
     * 실패: 없어요.
     */
    std::optional<InstallPreview> preview() const;
    /** 아무 기체라도 시동이 걸려 설치 일을 할 수 없는지 알려 줘요.
     * 입력: 없어요.
     * 출력: ArmedPolicy::check(AddonInstall, Any)가 Deny면 참이에요.
     * 실패: 없어요.
     */
    bool armed() const;
    /** 붙여 넣은 GitHub 주소에서 플러그인을 받고 검사해 확인 창을 기다려요.
     * 입력: 주소 칸의 글 address예요.
     * 출력: 곧바로 거부가 없으면 빈 값이고 작업이 시작돼요. 검사가 끝나면 previewChanged, 실패하면 failed예요.
     * 실패: PluginsDisabled·JobRunning·RecordFailed·Armed·BadAddress를 곧바로 돌려줘요(§7.9 표의 차례).
     * 흐름:
     * 1. refusal — host.pluginsEnabled, 작업 중, InstallJournal 있음, InstallJournal::recover·pending, QStorageInfo 볼륨, ArmedPolicy::check.
     * 2. parseGithubUrl — 주소를 저장소로 읽어요.
     * 3. Job(AddonInstall) "릴리스 정보 받는 중" → GithubClient::fetchLatest(404면 GithubClient::repository로 기본 가지).
     * 4. "받는 중" — GithubClient::download(.download/<uuid>.zip, 32 MiB까지).
     * 5. "파일 확인 중" — ZipExtract::extract(.staging/<uuid>) → parseManifest·hasNativeCode·missingFile → 같은 id면 업데이트로 바꾸거나 AlreadyInstalled.
     * 6. preview를 채우고 previewChanged — confirm이나 cancel을 기다려요.
     */
    kgc::app::errors::Result<void> fetch(const QString& address);
    /** GitHub에서 설치한 플러그인의 새 판을 처음부터 다시 받아 확인 창(⑧)을 기다려요.
     * 입력: 플러그인 이름 id예요.
     * 출력: fetch와 같아요(같은 id여야 해요).
     * 실패: fetch의 거부와 NotFromGithub(출처 기록이 없거나 판이 다름)를 곧바로 돌려줘요. 새 id가 다르면 작업이 IdMismatch로 끝나요.
     * 흐름:
     * 1. refusal — fetch의 1과, PluginRecord::install.source가 있는지예요.
     * 2. 그 출처의 주인·저장소로 fetch의 3~6이에요.
     */
    kgc::app::errors::Result<void> fetchUpdate(const QString& id);
    /** 확인 창(⑥·⑧)의 "설치"·"업데이트"로 폴더를 바꿔 넣어요.
     * 입력: 없어요(기다리는 미리 보기와 받은 스테이징을 써요).
     * 출력: 빈 값이에요. 끝은 succeeded(그 플러그인이 다시 돎) 또는 failed로 알려요.
     * 실패: 미리 보기가 없거나 호환 안 됨이면 아무것도 하지 않아요. 시동이면 작업이 Armed로 끝나요(failed).
     * 흐름:
     * 1. ArmedPolicy::check — 시동이면 Job::fail(Armed).
     * 2. Job "설치 중", 취소 끔, 미리 보기 지움.
     * 3. 업데이트면 AddonHost::stop(Update)·PluginCatalog::setState(Updating), 새 설치면 removeTree(남은 previous/)·previous.json 지우기·AddonHost::forgetOrder.
     * 4. ArmedPolicy::check(첫 이름 바꾸기 바로 앞) → InstallJournal::run(install·update, source.json = 새 출처).
     * 5. 성공이면 AddonHost::reloadOne·INFO Plugin installed·Job::succeed·succeeded, 실패면 Job::fail·failed와 (업데이트면) AddonHost::reloadOne.
     */
    kgc::app::errors::Result<void> confirm();
    /** 받기·검사·창을 기다리는 작업을 멈춰요(창의 취소·닫기, JobView의 취소).
     * 입력: 없어요.
     * 출력: 받기·풀기를 멈추고 미리 보기를 지운 뒤 작업을 취소로 끝내요. 받은 파일과 스테이징은 작업 끝의 치우기가 지워요.
     * 실패: 작업이 없거나 취소할 수 없는 단계(설치 중·되돌리는 중·지우는 중)면 아무것도 하지 않아요.
     */
    void cancel();
    /** 보관한 이전 버전으로 되돌려요(물음 창에서 확인한 뒤).
     * 입력: 플러그인 이름 id예요.
     * 출력: 곧바로 거부가 없으면 빈 값이고, 끝은 succeeded("rollback", 이름, 되돌린 판) 또는 failed예요.
     * 실패: fetch의 1의 거부와 NoPrevious·PreviousIncompatible을 곧바로 돌려줘요. 시동·폴더 사용 중·기록 실패는 작업의 failed예요.
     * 흐름:
     * 1. refusal — fetch의 1과, PluginRecord::install.previous·previousApi(apiCompatible)예요.
     * 2. Job "되돌리는 중" → ArmedPolicy::check → AddonHost::stop(Update)·PluginCatalog::setState(RollingBack).
     * 3. ArmedPolicy::check(첫 이름 바꾸기 바로 앞) → InstallJournal::run(rollback).
     * 4. 성공이든 실패든 AddonHost::reloadOne — 그때 디스크의 판이 다시 돌아요. 성공이면 INFO Plugin rolled back·succeeded.
     */
    kgc::app::errors::Result<void> rollback(const QString& id);
    /** 플러그인 폴더와 그 기록(보관 판·자기 설정·문제·출처)을 지우고 순서·끄기 표시에서도 빼요(물음 창에서 확인한 뒤).
     * 입력: 플러그인 이름 id예요(plugin.json을 못 읽은 폴더는 폴더 이름).
     * 출력: 곧바로 거부가 없으면 빈 값이고, 끝은 succeeded("remove", 이름, "") 또는 failed예요.
     * 실패: fetch의 1의 거부를 곧바로 돌려줘요. 시동·폴더 사용 중·기록 실패면 아무것도 잃지 않고 그 플러그인이 다시 돌아요.
     * 흐름:
     * 1. refusal — fetch의 1이에요.
     * 2. Job "지우는 중" → ArmedPolicy::check → AddonHost::stop(Removal)·PluginCatalog::setState(Removing).
     * 3. ProblemLog::flush·SettingsStore::flush → ProblemLog::forget·SettingsStore::forget.
     * 4. ArmedPolicy::check(첫 이름 바꾸기 바로 앞) → InstallJournal::run(remove).
     * 5. 성공이면 AddonHost::forgetOrder·PluginCatalog::remove·INFO Plugin removed·succeeded, 실패면 ProblemLog::load·SettingsStore::load·AddonHost::reloadOne.
     */
    kgc::app::errors::Result<void> remove(const QString& id);
    /** GitHub에서 설치한 플러그인에 새 판이 있는지 한 번 물어요(누를 때만; 작업이 아니에요).
     * 입력: 플러그인 이름 id예요.
     * 출력: 빈 값이고 그 줄의 check가 Checking이 돼요. 끝나면 PluginCatalog::setCheck로 결과를 두고 checked를 내요.
     * 실패: JobRunning·NotFromGithub를 곧바로 돌려줘요(--no-plugins·시동과는 상관없어요). 이미 확인 중이면 아무것도 하지 않아요.
     *       확인하는 동안 그 플러그인이 업데이트·되돌리기·다시 읽기되었으면 늦은 결과는 버려요.
     * 흐름:
     * 1. refusal — 작업 중, PluginRecord::install.source예요.
     * 2. PluginCatalog::setCheck(Checking) → UpdateCheck::start — GithubClient::fetchLatest(·repository·branchHead)·rawManifest(REST 셋까지).
     * 3. UpdateCheck::finished → 그 줄이 아직 Checking이고 판이 같으면 PluginCatalog::setCheck(결과)·INFO Plugin update check·checked.
     */
    kgc::app::errors::Result<void> checkUpdate(const QString& id);
signals:
    /** 새 설치 작업이 생겼음을 알려요.
     * 입력: 없어요. 출력: job()을 다시 읽게 해요. 실패: 없어요.
     */
    void jobChanged();
    /** armed()가 바뀌었음을 알려요(기체가 생기고 없어지거나 시동이 바뀔 때 다시 봐요).
     * 입력: 없어요. 출력: armed()를 다시 읽게 해요. 실패: 없어요.
     */
    void armedChanged();
    /** 확인 창의 사실이 생기거나 사라졌음을 알려요.
     * 입력: 없어요. 출력: preview()를 다시 읽게 해요. 실패: 없어요.
     */
    void previewChanged();
    /** 작업이 성공으로 끝났음을 알려요(Job::succeed 바로 뒤).
     * 입력: kind(install·update·rollback·remove), 지금 언어의 이름 name, 들어간 판 version(지우기는 "")이에요.
     * 출력: 화면이 토스트 하나를 띄워요. 실패: 없어요.
     */
    void succeeded(const QString& kind, const QString& name, const QString& version);
    /** 작업이 실패로 끝났음을 알려요(받기·검사·교체 어느 단계든, Job::fail 바로 뒤).
     * 입력: 오류 error와, 그 오류 글의 %1을 채울 detail(zip 규칙의 영어 세부·풀리는 시각 HH:mm·id; 없으면 "")이에요.
     * 출력: 화면이 설치 줄의 오류 글이나 토스트 하나로 보여요. 실패: 없어요.
     */
    void failed(kgc::app::errors::ErrorCode error, const QString& detail);
    /** 업데이트 확인 하나가 끝났음을 알려요(그 결과를 목록에 둔 뒤).
     * 입력: 플러그인 id, 결과 found, 요청 한도에 걸렸으면 풀리는 시각 limitedUntil(UTC, 아니면 무효)이에요.
     * 출력: 한도면 화면이 설치 줄 아래에도 글을 보여요. 실패: 버린 늦은 결과에는 나오지 않아요.
     */
    void checked(const QString& id, const kgc::addon::UpdateFound& found, const QDateTime& limitedUntil);
private:
    friend class AddonHost;    // 시작 때 폴더 읽기 앞에서 recoverAtStart를 불러요(§1.6 4)
    enum class Act { Fetch, FetchUpdate, Rollback, Remove, Check };
    // 도는 작업 하나의 사실이에요(작업마다 새로 채워요).
    struct Work {
        quint64 serial = 0;            // 늦게 온 답이 다음 작업에 닿지 않게 하는 번호
        QString kind;                  // install update rollback remove
        QString id;                    // 플러그인 이름(설치는 확인 뒤에 정해져요)
        RepoRef repo;                  // 받는 저장소(둘째 호출을 했으면 full_name의 꼴)
        bool release = true;
        QString ref;                   // 태그 또는 가지 이름
        QString download;              // .download/<uuid>.zip의 절대 경로
        QString staging;               // ".staging/<uuid>"(기록 폴더 기준)
        QString trash;                 // ".trash/<uuid>"(기록 폴더 기준)
        QString commit;                // zip 주석의 40자
        std::optional<Manifest> manifest;   // 받은 plugin.json
        QString name;                  // 토스트에 쓰는 이름(지금 언어)
        QPointer<kgc::app::net::HttpRequest> request;
    };
    void recoverAtStart();
    std::optional<AddonError> refusal(Act act, const QString& id);
    bool recoverBeforeJob();
    bool volumesDiffer() const;
    void startJob(const QString& kind, const char* step, bool cancellable);
    bool live(quint64 serial) const;
    void failJob(kgc::app::errors::ErrorCode error, const QString& detail);
    void endJob();
    void beginFetch(const RepoRef& repo, const QString& kind, const QString& id);
    void failOutcome(const GithubReply& reply);
    void releaseFetched(const GithubReply& reply);
    void repositoryFetched(const GithubReply& reply);
    void startDownload(const QUrl& url);
    void downloaded(const GithubReply& reply);
    void extracted(std::optional<kgc::app::errors::ErrorCode> error, const QString& detail, const QByteArray& commit);
    void checkStaging();
    std::optional<AddonError> sameIdRefusal();
    void fillPreview();
    void swap(JournalOp op);
    void swapped(quint64 serial, kgc::app::errors::Result<void> result);
    void swapFailed(kgc::app::errors::ErrorCode error);
    void stopPlugin(StopReason reason, PluginState state);
    void checkFinished(const QString& id, const UpdateFound& found, const QDateTime& limitedUntil);
    void watchVehicle(kgc::vehicle::registry::Vehicle* vehicle);
    void updateArmed();
    QString pluginName(const QString& id) const;
    AddonHost& host_;
    AddonDeps deps_;
    QString pluginsDir_;
    QString recordsDir_;
    GithubClient* client_ = nullptr;
    UpdateCheck* check_ = nullptr;
    ZipExtract* extract_ = nullptr;
    InstallJournal* journal_ = nullptr;   // 두 폴더가 모두 있을 때만(§7.11)
    Work work_;
    quint64 serials_ = 0;
    QList<std::pair<quint64, QString>> extracting_;   // 일꾼에 맡긴 풀기(작업 번호, 스테이징 절대 경로), 맡긴 차례
    std::optional<InstallPreview> preview_;
    QHash<QString, QString> checkVersions_;   // 업데이트 확인을 시작할 때의 플러그인 판(늦은 결과를 거를 때)
    bool armed_ = false;
    QPointer<kgc::app::job::Job> job_;
};
}
