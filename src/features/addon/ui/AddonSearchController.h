// [0.8.3 F4 F5 F6 F7 F8 F9 F10 F12 8] specs/features/0.8.3-addon-search.md
#pragma once
#include <QObject>
#include <QPointer>
#include <QQmlEngine>
#include <QString>
#include <QVariantList>
namespace kgc::app::i18n { class Translator; }
namespace kgc::addon {
class AddonHost;
class PluginIndex;
/** 앱 설정 → 플러그인의 찾기(등록된 플러그인 목록·검색)를 PluginIndex에 잇는 앱 엔진 싱글턴이에요.
 * 입력: AddonHost(등록 목록 index와 설치된 플러그인 목록 catalog)와 Translator(언어 바뀜)예요.
 * 출력: 검색 글(query)에 맞는 줄(results)과 받기의 상태(loading·loaded·empty·failed·failureReason)예요.
 *       설치는 AddonInstallController.fetch(repo)가 하고, 여기서는 그 줄이 설치되었는지만 알려요.
 * 실패: 플러그인 엔진에서는 쓸 수 없어요(appEngineOnly). 받기의 실패는 failed와 failureReason이에요.
 */
class AddonSearchController : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QString query READ query WRITE setQuery NOTIFY queryChanged)
    Q_PROPERTY(QVariantList results READ results NOTIFY resultsChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY stateChanged)
    Q_PROPERTY(bool loaded READ loaded NOTIFY stateChanged)
    Q_PROPERTY(bool empty READ empty NOTIFY stateChanged)
    Q_PROPERTY(bool failed READ failed NOTIFY stateChanged)
    Q_PROPERTY(QString failureReason READ failureReason NOTIFY stateChanged)
public:
    /** 컨트롤러를 하나 만들어 QML 싱글턴으로 둬요.
     * 입력: 호스트, 번역기, 부모(AddonService)예요.
     * 출력: 앱 엔진의 AddonSearchController예요. 목록은 아직 받지 않아요(open이 받아요).
     * 실패: 두 번 만들면 프로그래밍 오류로 멈춰요(Q_ASSERT).
     */
    AddonSearchController(AddonHost& host, kgc::app::i18n::Translator& translator, QObject* parent);
    static AddonSearchController* create(QQmlEngine* engine, QJSEngine* scriptEngine);
    QString query() const;
    /** 검색 칸의 글을 바꾸고 받은 목록을 곧바로 다시 걸러요(네트워크를 쓰지 않아요).
     * 입력: 검색 칸의 글 그대로예요. 공백으로 나눈 낱말이 모두 든 항목만 남고, 빈 글이면 모두예요.
     * 출력: queryChanged, 줄이 달라졌으면 resultsChanged예요.
     * 실패: 없어요.
     */
    void setQuery(const QString& query);
    // 보일 줄이에요: {id, repo("주인/저장소"), name, description, author, installed}. 이름·설명과 차례는 지금 언어예요.
    QVariantList results() const;
    bool loading() const;
    bool loaded() const;                          // 이 실행에서 한 번이라도 목록을 받아 읽음
    bool empty() const;                           // 받은 목록에 항목이 없음(받기 전에는 거짓)
    bool failed() const;                          // 마지막 받기가 실패함(다음 받기를 시작하면 거짓)
    /** 마지막 받기가 실패한 까닭이에요(F6).
     * 입력: 없어요.
     * 출력: 지금 언어로 만든 글이에요. 까닭을 따로 보이지 않는 실패(네트워크·HTTP 오류)와 실패가 없을 때는 빈 글이에요.
     * 실패: 없어요.
     */
    QString failureReason() const;
    /** 찾기 화면을 열 때 불러요: 이 실행에서 처음이면 목록을 받아요.
     * 입력: 없어요.
     * 출력: 받는 동안 loading, 끝나면 loaded·results 또는 failed가 바뀌어요.
     * 실패: 앞의 받기가 실패했으면 다시 받지 않고 그 실패를 그대로 둬요.
     * 흐름:
     * 1. PluginIndex::open — 받은 적도, 받는 중도, 실패도 없으면 목록을 받아요.
     * 2. PluginIndex::changed → 줄을 다시 만들어 resultsChanged, 그다음 stateChanged예요.
     */
    Q_INVOKABLE void open();
    /** 목록을 새로 받아요(새로 고침·다시 시도 단추).
     * 입력: 없어요.
     * 출력: open과 같아요. 앞의 실패 글은 받기를 시작할 때 사라지고, 앞서 받은 목록은 새 목록이 올 때까지 남아요.
     * 실패: 받는 중이면 아무것도 하지 않아요. 받기에 실패하면 failed예요.
     * 흐름:
     * 1. PluginIndex::refresh — GitHub에서 plugins.json을 받아 읽어요.
     * 2. PluginIndex::changed → open의 2와 같아요.
     */
    Q_INVOKABLE void refresh();
    /** 그 플러그인의 GitHub 저장소를 브라우저로 열어요(줄의 "GitHub에서 보기").
     * 입력: 줄의 repo("주인/저장소")예요.
     * 출력: 없어요.
     * 실패: 열 브라우저가 없으면 아무 일도 일어나지 않아요.
     * 흐름:
     * 1. QDesktopServices::openUrl("https://github.com/<주인>/<저장소>")이에요.
     */
    Q_INVOKABLE void openRepository(const QString& repo);
signals:
    void queryChanged();
    void resultsChanged();
    void stateChanged();
private:
    void rebuildResults();                        // 줄을 다시 만들고, 달라졌을 때만 resultsChanged
    AddonHost& host_;
    PluginIndex& index_;
    kgc::app::i18n::Translator& translator_;
    QString query_;
    QVariantList results_;
    inline static QPointer<AddonSearchController> instance_;
};
}
