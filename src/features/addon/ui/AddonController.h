// [0.8.0 6.5 8.4] specs/features/0.8.0-addon-code.md
// [0.8.0 5.8 5.9 8.4] specs/features/0.8.0-addon-code.md
// [0.8.0 6.7-1 6.7-15] specs/features/0.8.0-addon.md
// [0.8.0 6.4] specs/features/0.8.0-addon.md
// [0.8.0 8.4] specs/features/0.8.0-addon-code.md
#pragma once
#include "Shapes.h"
#include <QAbstractItemModel>
#include <QHash>
#include <QObject>
#include <QPointer>
#include <QQmlEngine>
#include <QSet>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
namespace kgc::app::i18n { class Translator; }
namespace kgc::app::scheduler { class Timeout; }
namespace kgc::addon {
class AddonHost;
class AddonListModel;
class ProblemModel;
/** 좌 메뉴 플러그인 쪽과 앱 설정 → 플러그인이 쓰는 값과 동작을 앱 엔진에 내줘요.
 * 입력: AddonHost(목록·문제·켰는지·잠금·순서·끄기·다시 읽기)와 Translator(언어 바뀜)예요.
 * 출력: 줄 목록(plugins)·펼친 줄의 문제(problems)·자세히(details), 앱의 플러그인 API 판, ▲▼·켜기/끄기·문제 복사·지우기·폴더·다시 읽기와
 *       앱 설정 토스트(toast)예요. 지도 레이어에는 켜진 플러그인들의 검사한 도형(mapCircles·mapLines·mapPolygons·mapMarkers)과
 *       플러그인 알림(pluginToast)을 내줘요.
 * 실패: 플러그인 엔진에서는 쓸 수 없어요(appEngineOnly): Qt가 "… returns a null pointer" 경고를 내고(그 플러그인의 문제예요) 이름은 앱 값이
 *       없는 빈 객체예요. 사용자가 누른 동작의 기록 쓰기 실패는 토스트 "플러그인 기록 저장 안 됨"이에요.
 */
class AddonController : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(QAbstractItemModel* plugins READ plugins CONSTANT)
    Q_PROPERTY(QAbstractItemModel* problems READ problems CONSTANT)
    Q_PROPERTY(QString appApiVersion READ appApiVersion CONSTANT)
    Q_PROPERTY(bool pluginsEnabled READ pluginsEnabled CONSTANT)
    Q_PROPERTY(bool pluginsLocked READ pluginsLocked CONSTANT)
    Q_PROPERTY(bool jobRunning READ jobRunning NOTIFY jobRunningChanged)
    Q_PROPERTY(QString expandedId READ expandedId WRITE setExpandedId NOTIFY expandedChanged)
    Q_PROPERTY(QVariantMap details READ details NOTIFY detailsChanged)
    Q_PROPERTY(QVariantList mapCircles READ mapCircles NOTIFY mapShapesChanged)
    Q_PROPERTY(QVariantList mapLines READ mapLines NOTIFY mapShapesChanged)
    Q_PROPERTY(QVariantList mapPolygons READ mapPolygons NOTIFY mapShapesChanged)
    Q_PROPERTY(QVariantList mapMarkers READ mapMarkers NOTIFY mapShapesChanged)
public:
    /** 컨트롤러와 두 모델을 하나 만들어 QML 싱글턴으로 둬요.
     * 입력: 호스트, 번역기, 부모(AddonService)예요.
     * 출력: 앱 엔진의 AddonController예요. 목록은 곧바로 지금 목록으로 채워요.
     * 실패: 두 번 만들면 프로그래밍 오류로 멈춰요(Q_ASSERT).
     */
    AddonController(AddonHost& host, kgc::app::i18n::Translator& translator, QObject* parent);
    static AddonController* create(QQmlEngine* engine, QJSEngine* scriptEngine);
    QAbstractItemModel* plugins() const;
    QAbstractItemModel* problems() const;
    QString appApiVersion() const;
    bool pluginsEnabled() const;
    bool pluginsLocked() const;
    // 설치·업데이트·되돌리기·지우기 Job이 아직 끝나지 않았는지예요(다시 읽기·설치 단추가 흐려요).
    bool jobRunning() const;
    QString expandedId() const;
    /** 펼친 줄을 바꿔요. 빈 글이면 모두 접어요. 그 플러그인이 사라져도 값은 남고 details는 빈 맵이에요.
     * 입력: 플러그인 폴더 이름이에요.
     * 출력: expandedChanged·detailsChanged, 문제 목록이 그 플러그인 것으로 바뀌어요.
     * 실패: 없어요.
     */
    void setExpandedId(const QString& id);
    QVariantMap details() const;
    // 도형 넷의 꼴(색은 받은 글 그대로 — 레이어가 #글은 그대로, 이름은 Theme으로 읽어요):
    // 원 {center, radiusM, color, fill, width}, 선 {path, color, width}, 다각형 {path, color, fill, width}, 표식 {at, icon, text, color}.
    QVariantList mapCircles() const;
    QVariantList mapLines() const;
    QVariantList mapPolygons() const;
    QVariantList mapMarkers() const;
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
     * 실패: 설치 작업이 도는 동안은 아무것도 하지 않아요. 불러오기 문제는 그 플러그인의 문제로 남아요.
     * 흐름:
     * 1. AddonHost::reload → stop(…, Reload) — 모든 플러그인을 멈춰요(열린 패널은 셸이 먼저 떼어 내요). 멈출 때마다 지우며 돈 QML이
     *    큐에 넣은 console·요청·가로채기 보고를 엔진 객체를 지우기 전에 받아 앞 불러오기의 문제로 남겨요.
     * 2. ProblemLog·SettingsStore::flush — 문제·자기 설정을 파일에 쓰고, 멈춤 표시를 지우고, 일꾼이 끝난 붙잡은 엔진을 지워요.
     * 3. 폴더 읽기(readFolder) — 플러그인마다 "오류"를 0부터 세요(문제 기록은 남아요). 그 목록으로 reset → AddonUiLink가 addon: 항목을
     *    모두 빼고 다시 넣어요.
     * 4. startParts — 새 엔진으로 부분을 다시 시작해요.
     */
    Q_INVOKABLE void reload();
    /** 플러그인을 한 칸 위로 옮겨요(왼쪽 플러그인 쪽의 차례도 같이 바뀌어요). 시동 중에도 돼요.
     * 입력: 플러그인 폴더 이름이에요.
     * 출력: 없음. 두 목록의 차례가 바뀌어요.
     * 실패: 맨 위 줄이면 아무것도 하지 않아요. order.json을 쓰지 못하면 차례는 바뀌고 토스트 "플러그인 기록 저장 안 됨"이에요.
     * 흐름:
     * 1. AddonHost::move(id, −1) — order.json을 쓰고 목록 기록을 새 차례로 놓아요(AddonUiLink가 등록부 setOrder).
     * 2. AddonListModel::moved — 앱 설정 줄을 옮겨요.
     */
    Q_INVOKABLE void moveUp(const QString& id);
    /** 플러그인을 한 칸 아래로 옮겨요. moveUp과 같고 방향만 달라요.
     * 입력: 플러그인 폴더 이름이에요.
     * 출력: 없음.
     * 실패: 맨 아래 줄이면 아무것도 하지 않아요. order.json을 쓰지 못하면 토스트예요.
     * 흐름:
     * 1. AddonHost::move(id, +1) — order.json, 목록 기록의 차례.
     * 2. AddonListModel::moved — 앱 설정 줄을 옮겨요.
     */
    Q_INVOKABLE void moveDown(const QString& id);
    /** 플러그인을 켜거나 꺼요. 시동 중에도 되고, --no-plugins면 기록만 바뀌어요.
     * 입력: 플러그인 폴더 이름과 켤지(on)예요.
     * 출력: 없음. 끄면 곧바로 멈추고(로그 Plugin stopped: <id>, off), 켜면 다시 읽어 시작해요.
     * 실패: order.json을 쓰지 못하면 메모리의 끄기 표시대로 움직이고 토스트 "플러그인 기록 저장 안 됨"이에요.
     * 흐름:
     * 1. AddonHost::setOff(id, !on) — order.json의 끈 목록을 쓰고, 끄면 stop(Off), 켜면 reloadOne(id)이에요.
     */
    Q_INVOKABLE void setOn(const QString& id, bool on);
    /** 그 플러그인의 문제를 보고용 글(영어)로 클립보드에 넣어요.
     * 입력: 플러그인 폴더 이름이에요.
     * 출력: 클립보드 글과 토스트 "문제 복사 완료"예요.
     * 실패: 없어요. plugin.json을 못 읽은 플러그인의 판과 API는 "?"예요.
     * 흐름:
     * 1. copySourceText — source.json이 있으면 GitHub 출처의 영어 줄, 없으면 "folder"를 만들어요.
     * 2. ProblemLog::copyText — 플러그인·앱의 판과 출처, 문제 줄을 이어요.
     * 3. QGuiApplication::clipboard()->setText — 클립보드에 넣어요.
     * 4. toast — "문제 복사 완료"예요.
     */
    Q_INVOKABLE void copyProblems(const QString& id);
    /** 그 플러그인의 문제를 모두 지워요(칩과 왼쪽 "오류"가 사라져요).
     * 입력: 플러그인 폴더 이름이에요.
     * 출력: 없음. problems.json이 빈 목록이 돼요.
     * 실패: problems.json을 쓰지 못하면 메모리에서는 지우고 토스트 "플러그인 기록 저장 안 됨"이에요.
     * 흐름:
     * 1. ProblemLog::clear — 메모리와 problems.json을 비우고 changed를 내요(목록·문제 모델이 다시 읽어요).
     */
    Q_INVOKABLE void clearProblems(const QString& id);
signals:
    void jobRunningChanged();
    void expandedChanged();
    void detailsChanged();
    void mapShapesChanged();
    void toast(const QString& text);
    void pluginToast(const QString& text, const QString& level);   // 이름까지 채운 글(pluginToastText), 수준 "info"·"warning"
private:
    void recordWritten(bool written);   // 사용자가 누른 동작의 기록 쓰기가 실패했으면 토스트를 내요
    void jobTouched();                  // 설치 작업이 생기거나 끝났어요: jobRunning과 목록의 단추를 다시 봐요
    void rebuildShapes();               // 바뀐 플러그인의 도형을 다시 읽고(문제는 첫 하나) 네 목록을 플러그인 차례로 다시 만들어요
    void shapesTouched(const QString& name);   // 도형 다시 읽기를 걸어 둬요(이미 걸려 있으면 그대로, ≤ 10 Hz)
    QVariantMap shapeValue(const QString& name, const Shape& shape);   // 레이어가 읽는 맵 하나(표식 그림은 markerUrl)
    AddonHost& host_;
    kgc::app::i18n::Translator& translator_;
    AddonListModel* list_ = nullptr;
    ProblemModel* problems_ = nullptr;
    QString expandedId_;
    bool jobRunning_ = false;
    QVariantList circles_, lines_, polygons_, markers_;
    kgc::app::scheduler::Timeout* shapesTimeout_ = nullptr;   // "addonShapes"(kShapesPeriod)
    bool shapesPending_ = false;
    QSet<QString> shapesDirty_;                     // 다음 다시 읽기에 parseShapes로 다시 볼 플러그인
    QHash<QString, QList<Shape>> shapesKept_;       // 플러그인마다 마지막으로 받은 도형
    inline static QPointer<AddonController> instance_;   // 지워지면 저절로 비어요
};
}
