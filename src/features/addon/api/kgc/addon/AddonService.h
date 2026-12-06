// [0.8.0 3.1] specs/features/0.8.0-addon-code.md
#pragma once
#include <QObject>
#include <QString>
#include <memory>
namespace kgc::vehicle::registry { class VehicleRegistry; }
namespace kgc::vehicle::safety { class ArmedPolicy; }
namespace kgc::app::net { class Http; }
namespace kgc::app::scheduler { class Scheduler; }
namespace kgc::app::i18n { class Translator; }
namespace kgc::addon {
class AddonHost;
/** 플러그인 서비스가 앱에서 받아 쓰는 것을 한데 묶어요.
 * 입력: Composition이 만든 등록부·시동 정책·HTTP·작업 예약·번역기와 --no-plugins 여부, --github-host 주소(시험용, 비면 진짜 GitHub)예요.
 * 출력: AddonService가 생성자에서 AddonHost에 그대로 넘겨요.
 * 실패: 없어요. 참조는 서비스보다 오래 살아야 해요(Composition의 지우는 차례가 지켜요).
 */
struct AddonDeps {
    kgc::vehicle::registry::VehicleRegistry& vehicles;
    kgc::vehicle::safety::ArmedPolicy& policy;
    kgc::app::net::Http& http;
    kgc::app::scheduler::Scheduler& scheduler;
    kgc::app::i18n::Translator& translator;
    bool pluginsEnabled = true;   // false: --no-plugins
    QString githubHost;           // [0.8.2] empty = real GitHub
};
/** 사용자가 데이터 폴더의 plugins/에 넣은 플러그인을 읽고 돌리는 전역 서비스예요.
 * 입력: AddonDeps예요. 생성자는 AddonHost만 만들고(기록 폴더 잠금, 감시), 플러그인 코드는 돌리지 않아요.
 * 출력: registerUi가 host()로 화면을 잇고, start()가 폴더를 읽어 목록을 채워요.
 * 실패: --no-plugins이거나 같은 데이터 폴더의 다른 앱이 기록 폴더를 잠갔으면 목록만 읽고 엔진을 만들지 않아요.
 * 흐름:
 * 1. AddonHost 생성 — 기록 폴더 잠금을 잡고, 플러그인을 켰으면 응답 없음 감시를 시작해요.
 * 2. start — 폴더 읽기·아이콘 그리기·order.json 합치기·문제와 자기 설정 읽기 뒤 목록을 채워요.
 * 3. 첫 맥박 — 백그라운드가 있는 플러그인의 엔진과 부분을 만들어요(AddonHost::startParts).
 * 4. 소멸 — AddonHost::shutdown으로 모든 플러그인을 멈추고 기록을 써요.
 */
class AddonService : public QObject {
    Q_OBJECT
public:
    /** AddonHost를 만들어요.
     * 입력: 앱의 의존 묶음과 부모(Composition의 addonLifetime)예요.
     * 출력: 아직 폴더를 읽지 않은 서비스예요.
     * 실패: 없어요.
     */
    AddonService(const AddonDeps& deps, QObject* parent);
    /** 모든 플러그인을 멈추고 기록을 파일에 쓴 뒤 지워요.
     * 입력: 없어요.
     * 출력: 없어요.
     * 실패: 없어요. 일꾼이 아직 도는 붙잡은 엔진은 지우지 않고 로그만 남겨요.
     */
    ~AddonService() override;
    /** 플러그인 폴더를 읽어 목록과 좌 메뉴 항목을 채워요. QML은 돌리지 않아요.
     * 입력: 없어요(registerUi 뒤에 Composition이 한 번 불러요).
     * 출력: 목록이 채워지고 INFO Plugins scanned가 남아요.
     * 실패: 플러그인 폴더를 못 만들면 빈 목록이에요.
     * 흐름:
     * 1. AddonHost::start — scanFolder·IconRaster::renderIcons·mergeOrder·ProblemLog::load·SettingsStore::load·PluginCatalog::reset이에요.
     */
    void start();
    /** 화면 쪽(registerUi·AddonUiLink·컨트롤러)이 쓰는 지휘자를 내줘요.
     * 입력: 없어요.
     * 출력: 서비스가 가진 AddonHost예요.
     * 실패: 없어요.
     */
    AddonHost& host() const;
    /** 받은 번역기를 내줘요(registerUi가 컨트롤러와 AddonUiLink에 넘겨요).
     * 입력: 없어요.
     * 출력: AddonDeps의 번역기예요.
     * 실패: 없어요.
     */
    kgc::app::i18n::Translator& translator() const;
private:
    std::unique_ptr<AddonHost> d_;
};
}
