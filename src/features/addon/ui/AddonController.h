// [0.8.0 8.4] specs/features/0.8.0-addon-code.md
#pragma once
#include <QObject>
#include <QPointer>
#include <QQmlEngine>
namespace kgc::app::i18n { class Translator; }
namespace kgc::addon {
class AddonHost;
/** 좌 메뉴 플러그인 쪽의 머리줄·빈 쪽이 쓰는 값과 동작을 앱 엔진에 내줘요.
 * 입력: AddonHost(플러그인을 켰는지, 기록 폴더 잠금을 못 잡았는지, 다시 읽기)와 Translator예요.
 * 출력: pluginsEnabled·pluginsLocked, 폴더 열기·다시 읽기예요.
 * 실패: 플러그인 엔진에서는 null이에요(appEngineOnly).
 */
class AddonController : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool pluginsEnabled READ pluginsEnabled CONSTANT)
    Q_PROPERTY(bool pluginsLocked READ pluginsLocked CONSTANT)
public:
    /** 컨트롤러를 하나 만들어 QML 싱글턴으로 둬요.
     * 입력: 호스트, 번역기, 부모(AddonService)예요.
     * 출력: 앱 엔진의 AddonController예요.
     * 실패: 두 번 만들면 프로그래밍 오류로 멈춰요(Q_ASSERT).
     */
    AddonController(AddonHost& host, kgc::app::i18n::Translator& translator, QObject* parent);
    static AddonController* create(QQmlEngine* engine, QJSEngine* scriptEngine);
    bool pluginsEnabled() const;
    bool pluginsLocked() const;
    /** 플러그인 폴더를 파일 관리자에서 열어요.
     * 입력: 없음.
     * 출력: 없음.
     * 실패: 플러그인 폴더를 못 만들었으면 아무것도 하지 않아요.
     * 흐름:
     * 1. Paths::plugins — 폴더 경로를 읽어요.
     * 2. QDesktopServices::openUrl — 그 폴더를 파일 관리자에서 열어요.
     */
    Q_INVOKABLE void openFolder();
    /** 폴더를 다시 읽고 모든 플러그인을 새 엔진으로 다시 시작해요(--no-plugins면 목록만).
     * 입력: 없음.
     * 출력: 없음.
     * 실패: 없음. 불러오기 문제는 그 플러그인의 문제로 남아요.
     * 흐름:
     * 1. AddonHost::reload — 모든 플러그인을 멈추고 기록을 쓴 뒤 폴더를 다시 읽고 부분을 다시 시작해요.
     */
    Q_INVOKABLE void reload();
private:
    AddonHost& host_;
    kgc::app::i18n::Translator& translator_;
    inline static QPointer<AddonController> instance_;   // 지워지면 저절로 비어요
};
}
