// [0.8.0 3.2 3.3 5.8] specs/features/0.8.0-addon-code.md
// [0.8.0 3.2 4.12 5.12] specs/features/0.8.0-addon-code.md
// [0.8.0 5.2 6.6] specs/features/0.8.0-addon-code.md
// [0.8.0 3.2 3.3] specs/features/0.8.0-addon-code.md
#pragma once
#include "AddonVehicle.h"
#include <QElapsedTimer>
#include <QList>
#include <QMap>
#include <QObject>
#include <QQmlEngine>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QVariant>
namespace kgc::addon {
class AddonHost;
/** 플러그인 엔진마다 하나씩 있는 Addon 싱글턴이에요(플러그인 API 1.0, notify는 1.1).
 * 입력: AddonUiLink가 그 엔진의 QML이 돌기 전에 만들어 엔진 속성 "kgcAddonApi"에 둬요(부모 = 그 플러그인 엔진).
 * 출력: id·version·apiVersion(plugin.json 그대로), appApiVersion(앱의 플러그인 API), folder(플러그인 폴더의 file: 주소, /로 끝남),
 *       language(앱 언어 "ko"·"en")와 languageChanged, 기체(vehicles·activeVehicle·vehicle(sysid)),
 *       자기 설정(setting·setSetting·removeSetting·settingKeys·settingChanged)이에요.
 * 실패: 앱 엔진에서는 쓸 수 없어요(Qt가 "… is not available because the callback function returns a null pointer" 경고를 내요).
 *       plugin.json을 찾지 못하면 이름표는 빈 글이에요. 그 플러그인이 멈추면(close) 앱 신호를 더 옮기지 않아요.
 */
class AddonApi : public QObject {
    Q_OBJECT
    QML_NAMED_ELEMENT(Addon)
    QML_SINGLETON
    Q_PROPERTY(QString id READ id CONSTANT)
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(QString apiVersion READ apiVersion CONSTANT)
    Q_PROPERTY(QString appApiVersion READ appApiVersion CONSTANT)
    Q_PROPERTY(QUrl folder READ folder CONSTANT)
    Q_PROPERTY(QString language READ language NOTIFY languageChanged)
    Q_PROPERTY(QList<kgc::addon::AddonVehicle*> vehicles READ vehicles NOTIFY vehiclesChanged)
    Q_PROPERTY(kgc::addon::AddonVehicle* activeVehicle READ activeVehicle NOTIFY activeVehicleChanged)
public:
    /** 그 플러그인의 이름표를 읽어 둬요.
     * 입력: 호스트, 플러그인 이름(폴더 이름 = plugin.json id), 그 플러그인의 엔진(부모)이에요.
     * 출력: 엔진과 함께 지워지는 객체예요. 등록부의 기체마다 AddonVehicle을 만들고 등록부·자기 설정의 바뀜을 따라가요.
     * 실패: 목록에 그 이름이 없으면 이름표가 빈 글이에요.
     */
    AddonApi(AddonHost& host, const QString& pluginId, QQmlEngine* engine);   // parent = that plugin's engine
    /** Qt가 그 엔진의 Addon을 얻을 때 불러요.
     * 입력: Qt가 넘긴 엔진이에요.
     * 출력: 플러그인 엔진이면 엔진 속성 "kgcAddonApi"의 객체(C++ 소유)예요.
     * 실패: 앱 엔진이거나 그 속성이 없으면 nullptr이라 그 엔진의 QML은 Addon을 쓸 수 없어요(Qt의 "… returns a null pointer" 경고).
     */
    static AddonApi* create(QQmlEngine* engine, QJSEngine* scriptEngine);
    QString id() const;
    QString version() const;
    QString apiVersion() const;
    QString appApiVersion() const;
    QUrl folder() const;
    QString language() const;
    QList<AddonVehicle*> vehicles() const;        // sysid 차례
    AddonVehicle* activeVehicle() const;          // 앱의 활성 기체, 없으면 null
    /** sysid로 기체를 찾아요.
     * 입력: sysid예요.
     * 출력: 그 기체의 AddonVehicle이에요.
     * 실패: 그 sysid의 기체가 없으면 null이에요.
     */
    Q_INVOKABLE kgc::addon::AddonVehicle* vehicle(int sysid) const;
    /** 자기 설정 값을 읽어요(plugin-records/<id>/settings.json).
     * 입력: 키와 없을 때의 값이에요.
     * 출력: 저장한 값(정수는 정수, 배열은 목록)이에요.
     * 실패: 키가 없거나 키 꼴이 틀리면 fallback이에요.
     */
    Q_INVOKABLE QVariant setting(const QString& key, const QVariant& fallback = {}) const;
    /** 자기 설정 값을 써요. 처음 바뀐 뒤 0.5초 안에 파일에 들어가요.
     * 입력: 키(^[A-Za-z0-9._-]{1,64}$)와 JSON으로 쓸 수 있는 값이에요.
     * 출력: 썼으면 참이고 settingChanged(key)가 와요.
     * 실패: 키 꼴·JSON으로 못 쓰는 값·한도(256키, 64 KiB)면 거짓이에요. 한도면 문제 settings "Settings limit reached: %1"도 남아요.
     */
    Q_INVOKABLE bool setSetting(const QString& key, const QVariant& value);
    /** 자기 설정 키 하나를 지워요.
     * 입력: 키예요.
     * 출력: 있던 키면 settingChanged(key)가 와요.
     * 실패: 없는 키는 아무 일도 없어요.
     */
    Q_INVOKABLE void removeSetting(const QString& key);
    /** 자기 설정의 키 목록을 줘요.
     * 입력: 없어요.
     * 출력: 가나다순 키 목록이에요.
     * 실패: 없어요.
     */
    Q_INVOKABLE QStringList settingKeys() const;
    /** 지도 위 띠에 "<플러그인 이름>: <글>" 토스트를 6초 띄워요(API 1.1).
     * 입력: 글과 수준("info" 기본, "warning"은 글 앞에 주황 점)이에요. 글의 제어·서식 문자와 줄·문단 구분(Cc·Cf·Zl·Zp)은 하나마다
     *       빈칸으로 바꾸고 앞뒤 빈칸을 떼요(줄바꿈으로 이름 없는 둘째 줄을 만들지 못하게).
     * 출력: 띄우면 참이에요(로그 Plugin notification: <id>, <수준>, <글>). 떠 있는 토스트는 새 알림이 바꿔요.
     * 실패: 모르는 수준이나 바꾼 뒤 빈 글은 거짓(문제 없음)이에요. 이 플러그인이 마지막으로 띄운 뒤 2초가 안 됐으면 거짓과
     *       문제 runtime "Notification dropped: more than one per 2 s"(같은 것은 합쳐요)예요. 멈춘 플러그인(close 뒤)은 늘 거짓이에요.
     * 흐름:
     * 1. 글 고치기·수준·빈 글·2초 한도를 봐요.
     * 2. AddonHost::notify — notified를 내요.
     * 3. AddonController가 지금 언어의 플러그인 이름으로 pluginToast를 내고 로그를 남겨요(그리기는 AddonToastLayer).
     */
    Q_INVOKABLE bool notify(const QString& text, const QString& level = QStringLiteral("info"));
    /** C++에서만 써요: 표면 객체가 이 플러그인의 호스트에 닿는 길이에요.
     * 입력: 없음.
     * 출력: 호스트예요.
     * 실패: 없음.
     */
    AddonHost& host() const;
    /** C++에서만 써요: 그 플러그인이 멈췄어요(§4.12, 엔진을 지우거나 붙잡기 직전).
     * 입력: 없음.
     * 출력: 그 뒤 이 엔진의 표면은 보내기(sendCommand·setMode·writeParam)를 하지 않고 sendRaw는 {ok: false, reason: "no link"},
     *       늦은 done은 부르지 않아요. 등록부·자기 설정·기체 상태의 신호도 끊어, 붙잡은 엔진과 앱 끝에 남긴 엔진에서도 앱 신호로
     *       플러그인 JS가 돌지 않아요.
     * 실패: 두 번째 부름은 아무 일도 하지 않아요.
     */
    void close();
    /** C++에서만 써요: close() 뒤면 참이에요.
     * 입력: 없음.
     * 출력: 닫혔는지예요.
     * 실패: 없음.
     */
    bool closed() const;
signals:
    void languageChanged();
    void vehiclesChanged();
    void activeVehicleChanged();
    void settingChanged(const QString& key);
private:
    friend class AddonVehicle;          // 보내기 결과의 콜백 오류를 addProblem으로 남겨요
    friend class MessageSubscription;   // 모르는 이름·구독 한도를 addProblem으로 남겨요
    // 표면이 남기는 문제 한 줄이에요(판은 plugin.json, 앱 판은 빌드의 것, 파일은 플러그인 폴더 기준).
    void addProblem(const QString& kind, const QString& text, const QString& file = {}, int line = 0) const;
    void addVehicle(kgc::vehicle::registry::Vehicle* vehicle);
    void removeVehicle(kgc::vehicle::registry::Vehicle* vehicle);
    void followActive();                           // 활성이 바뀌면 옛·새 activeChanged와 activeVehicleChanged
    void touchPlugin() const;                      // 플러그인 JS가 돌기 직전 감시에 알려요(§4.7)
    AddonHost& host_;
    QString id_;
    QString version_;
    QString apiVersion_;
    QUrl folder_;
    QMap<int, AddonVehicle*> vehicles_;            // sysid → 이 플러그인의 기체(자식)
    int activeSysid_ = 0;                          // activeVehicle로 내놓은 기체, 0 = 없음
    bool closed_ = false;
    QElapsedTimer notifiedAt_;                     // 마지막으로 띄운 알림(2초 한도), 아직 없으면 시작하지 않은 시계
};
}
