// [0.8.0 5.2 6.6] specs/features/0.8.0-addon-code.md
// [0.8.0 3.2 3.3] specs/features/0.8.0-addon-code.md
#pragma once
#include "AddonVehicle.h"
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
/** 플러그인 엔진마다 하나씩 있는 Addon 싱글턴이에요(플러그인 API 1.0).
 * 입력: AddonUiLink가 그 엔진의 QML이 돌기 전에 만들어 엔진 속성 "kgcAddonApi"에 둬요(부모 = 그 플러그인 엔진).
 * 출력: id·version·apiVersion(plugin.json 그대로), appApiVersion(앱의 플러그인 API), folder(플러그인 폴더의 file: 주소, /로 끝남),
 *       language(앱 언어 "ko"·"en")와 languageChanged, 기체(vehicles·activeVehicle·vehicle(sysid)),
 *       자기 설정(setting·setSetting·removeSetting·settingKeys·settingChanged)이에요.
 * 실패: 앱 엔진에서는 null이에요. plugin.json을 찾지 못하면 이름표는 빈 글이에요.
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
     * 실패: 앱 엔진이거나 그 속성이 없으면 null이에요.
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
    /** C++에서만 써요: 표면 객체가 이 플러그인의 호스트에 닿는 길이에요.
     * 입력: 없음.
     * 출력: 호스트예요.
     * 실패: 없음.
     */
    AddonHost& host() const;
signals:
    void languageChanged();
    void vehiclesChanged();
    void activeVehicleChanged();
    void settingChanged(const QString& key);
private:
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
};
}
