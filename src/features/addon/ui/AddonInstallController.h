// [0.8.0 8.13] specs/features/0.8.0-addon-code.md
#pragma once
#include <kgc/app/errors/Result.h>
#include <kgc/app/job/Job.h>
#include <QDateTime>
#include <QObject>
#include <QPointer>
#include <QQmlEngine>
#include <QString>
#include <QVariantMap>
#include <optional>
namespace kgc::app::i18n { class Translator; }
namespace kgc::addon {
class AddonHost;
class Installer;
struct UpdateFound;
/** 앱 설정 → 플러그인의 GitHub 설치 줄·확인 창·줄의 업데이트·되돌리기·지우기를 Installer에 잇는 앱 엔진 싱글턴이에요.
 * 입력: AddonHost(목록과 기록), Installer(받기·검사·교체, §7.9), Translator(언어 바뀜)예요.
 * 출력: 도는 작업(job), 시동(armed), 확인 창의 글(preview), 설치 줄의 오류 글(errorText), 성공·실패 토스트(toast)예요.
 *       글은 저장하지 않고 사실(InstallPreview, 오류 번호와 세부)만 두었다가 읽을 때마다 지금 언어로 만들어요.
 * 실패: 플러그인 엔진에서는 쓸 수 없어요(appEngineOnly). 설치·업데이트의 실패는 errorText 하나로, 되돌리기·지우기의 실패는 토스트
 *       하나로 보여요(한 실패에 글 하나).
 */
class AddonInstallController : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(kgc::app::job::Job* job READ job NOTIFY jobChanged)
    Q_PROPERTY(bool armed READ armed NOTIFY armedChanged)
    Q_PROPERTY(QVariantMap preview READ preview NOTIFY previewChanged)
    Q_PROPERTY(QString errorText READ errorText NOTIFY errorTextChanged)
public:
    /** 컨트롤러를 하나 만들어 QML 싱글턴으로 둬요.
     * 입력: 호스트, 그 호스트가 쥔 설치기, 번역기, 부모(AddonService)예요.
     * 출력: 앱 엔진의 AddonInstallController예요. 설치기의 신호를 따라가요.
     * 실패: 두 번 만들면 프로그래밍 오류로 멈춰요(Q_ASSERT).
     */
    AddonInstallController(AddonHost& host, Installer& installer, kgc::app::i18n::Translator& translator, QObject* parent);
    static AddonInstallController* create(QQmlEngine* engine, QJSEngine* scriptEngine);
    // 도는 설치·업데이트·되돌리기·지우기 Job이에요. 끝나면(성공·실패·취소) 곧바로 null이 돼요.
    kgc::app::job::Job* job() const;
    // 아무 기체라도 시동이 걸려 설치 일을 할 수 없는지예요(Installer::armed).
    bool armed() const;
    /** 확인 창(⑥⑦⑧, 쓸 수 없는 보관 버전의 ⑦ 모양)의 글이에요.
     * 입력: 없어요(설치기의 미리 보기 또는 previewRollback으로 연 플러그인의 기록을 봐요).
     * 출력: 지금 언어로 만든 title name author source compat verdict verdictOk note confirm dismiss와 kind예요. 창이 없으면 빈 맵이에요.
     * 실패: 없어요.
     */
    QVariantMap preview() const;
    /** 주소 칸 아래의 마지막 실패 글이에요.
     * 입력: 없어요.
     * 출력: 지금 언어로 만든 errorText(오류, 세부), 없으면 빈 글이에요.
     * 실패: 없어요.
     */
    QString errorText() const;
    /** 주소 칸의 GitHub 저장소에서 플러그인을 받아 검사하고 확인 창을 기다려요(설치 단추·주소 칸의 Enter).
     * 입력: 주소 칸의 글이에요(앞뒤 공백은 QML이 뗌).
     * 출력: 없어요. 작업이 시작되면 job, 검사가 끝나면 preview(⑥·⑦·⑧)가 바뀌어요.
     * 실패: 곧바로 거부(플러그인 없이 시작·작업 중·시동·주소가 아님 …)와 작업의 실패는 errorText예요.
     * 흐름:
     * 1. 오류 글을 비워요.
     * 2. Installer::fetch — 곧바로 거부면 그 오류 글이에요.
     * 3. Installer::jobChanged — 받기 Job을 job으로 내줘요(단계 "릴리스 정보 받는 중" → "받는 중" → "파일 확인 중").
     * 4. Installer::previewChanged — 확인 창의 사실이 생겨요. 실패면 Installer::failed → 오류 글이에요.
     */
    Q_INVOKABLE void fetch(const QString& address);
    /** GitHub에서 설치한 플러그인의 새 판을 다시 받아 업데이트 창(⑧)을 기다려요(줄의 업데이트 단추).
     * 입력: 플러그인 폴더 이름이에요.
     * 출력: 없어요. fetch와 같고 창은 업데이트 꼴이에요.
     * 실패: fetch와 같아요(새 id가 다르면 "플러그인 id 불일치").
     * 흐름:
     * 1. 오류 글을 비워요.
     * 2. Installer::fetchUpdate — 곧바로 거부면 그 오류 글이에요.
     * 3. 받기 Job과 미리 보기는 fetch의 3·4와 같아요.
     */
    Q_INVOKABLE void fetchUpdate(const QString& id);
    /** 확인 창의 설치·업데이트로 폴더를 바꿔 넣어요.
     * 입력: 없어요(기다리는 미리 보기).
     * 출력: 없어요. 성공하면 토스트 "설치 완료: …"·"업데이트 완료: …"예요.
     * 실패: 시동·폴더 사용 중·기록 실패는 작업의 실패라 Installer::failed로만 오고 오류 글 하나예요.
     * 흐름:
     * 1. Installer::confirm — 시동을 한 번 더 보고 Job "설치 중"으로 교체해요(미리 보기는 설치기가 지워요).
     * 2. Installer::succeeded → toast, 또는 Installer::failed → 오류 글이에요.
     */
    Q_INVOKABLE void confirm();
    /** 확인 창의 취소·닫기, Esc, 앱 설정을 닫음이에요.
     * 입력: 없어요.
     * 출력: 없어요. 쓸 수 없는 보관 버전 창이면 그 창만 닫아요. 아니면 받기·검사·창을 기다리는 작업을 취소해요(받은 것은 지워져요).
     * 실패: 교체가 시작된 뒤(설치 중·되돌리는 중·지우는 중)면 설치기가 아무것도 하지 않아요.
     * 흐름:
     * 1. previewRollback으로 연 창이면 그 표시만 지우고 previewChanged예요.
     * 2. 아니면 Installer::cancel이에요.
     */
    Q_INVOKABLE void cancel();
    /** GitHub에서 설치한 플러그인에 새 판이 있는지 한 번 물어요(줄의 업데이트 확인).
     * 입력: 플러그인 폴더 이름이에요.
     * 출력: 없어요. 그 줄의 칩·결과 글이 바뀌어요("… 있음"·"최신"·"확인 실패"·"확인 실패: id 불일치").
     * 실패: 요청 한도에 걸리면 주소 칸 아래에도 "GitHub 요청 한도 도달. … 이후 재시도"예요.
     * 흐름:
     * 1. Installer::checkUpdate — 그 줄이 "확인 중"이 되고 GitHub에 물어요.
     * 2. Installer::checked — 결과는 목록에 있고, 한도면 오류 글이에요.
     */
    Q_INVOKABLE void checkUpdate(const QString& id);
    /** 보관 버전을 이 앱에서 쓸 수 없을 때 그 까닭 창(⑦ 모양, 닫기만)을 열어요.
     * 입력: 플러그인 폴더 이름이에요.
     * 출력: 없어요. preview가 되돌리기 꼴이 돼요.
     * 실패: 그 플러그인이나 보관 버전이 없으면 아무것도 하지 않아요.
     */
    Q_INVOKABLE void previewRollback(const QString& id);
    /** 보관한 이전 버전으로 되돌려요(되돌릴지 물음에서 확인한 뒤).
     * 입력: 플러그인 폴더 이름이에요.
     * 출력: 없어요. 성공하면 토스트 "이전 버전으로 되돌리기 완료: …"예요.
     * 실패: 곧바로 거부(시동 따위)와 작업의 실패 모두 토스트 하나예요. 오류 글은 건드리지 않아요.
     * 흐름:
     * 1. Installer::rollback — 시동을 보고 Job "되돌리는 중"으로 교체해요.
     * 2. Installer::succeeded → toast, 또는 Installer::failed → toast예요.
     */
    Q_INVOKABLE void rollback(const QString& id);
    /** 플러그인 폴더와 그 기록을 지워요(지울지 물음에서 확인한 뒤).
     * 입력: 플러그인 폴더 이름이에요.
     * 출력: 없어요. 성공하면 토스트 "지우기 완료: …"예요.
     * 실패: 곧바로 거부(시동 따위)와 작업의 실패 모두 토스트 하나예요. 오류 글은 건드리지 않아요.
     * 흐름:
     * 1. Installer::remove — 시동을 보고 Job "지우는 중"으로 교체해요.
     * 2. Installer::succeeded → toast, 또는 Installer::failed → toast예요.
     */
    Q_INVOKABLE void remove(const QString& id);
signals:
    void jobChanged();
    void armedChanged();
    void previewChanged();
    void errorTextChanged();
    void toast(const QString& text);
private:
    void setError(kgc::app::errors::ErrorCode error, const QString& detail);
    void clearError();
    void jobTaken();                                          // 설치기의 새 작업을 받아 둬요(끝나면 곧바로 놓아요)
    void jobSucceeded(const QString& kind, const QString& name, const QString& version);
    void jobFailed(kgc::app::errors::ErrorCode error, const QString& detail);
    void checkDone(const QString& id, const kgc::addon::UpdateFound& found, const QDateTime& limitedUntil);
    QVariantMap rollbackPreview() const;                      // rollbackId_의 ⑦ 모양 창의 글
    AddonHost& host_;
    Installer& installer_;
    kgc::app::i18n::Translator& translator_;
    QPointer<kgc::app::job::Job> job_;                       // 도는 작업만(끝나면 곧바로 비움)
    QString rollbackId_;                                     // previewRollback으로 연 ⑦ 모양 창의 플러그인, 빈 값 = 없음
    std::optional<kgc::app::errors::ErrorCode> error_;       // 마지막 실패, 빈 값 = 없음
    QString errorDetail_;                                    // 그 오류 글의 %1(영어 세부·HH:mm·id; 언어와 상관없음)
    bool rowJob_ = false;                                    // 지금 작업이 되돌리기·지우기라 실패를 토스트로 보여요
    inline static QPointer<AddonInstallController> instance_;
};
}
