// [0.8.0 3.2 3.3 5.2] specs/features/0.8.0-addon-code.md
#pragma once
#include <QObject>
#include <QPointer>
#include <QQmlEngine>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
namespace kgc::vehicle::registry { class Vehicle; }
namespace kgc::addon {
class AddonHost;
/** 플러그인이 보는 기체 하나예요(플러그인 API 1.0, 읽기만 해요).
 * 입력: Addon(AddonApi)이 등록부의 기체마다 만들어요(부모 = 그 플러그인의 Addon, C++ 소유).
 * 출력: sysid·active·firmware·firmwareVersion·vehicleClass와 상태 여덟 묶음(link·arming·attitude·position·gps·battery·flight·navTarget),
 *       components예요. 값은 읽을 때마다 기체 상태에서 만들고(담아 두지 않아요) 묶음이 바뀌면 그 …Changed가 와요.
 * 실패: 기체가 사라지면 이 객체는 지워져(deleteLater) 플러그인 쪽 참조가 null이 돼요. 지워지기 전에 읽으면 기체의 마지막 상태 값이에요
 *       (Addon이 vehicleRemoved 안에서 이 객체의 deleteLater를 기체의 것보다 먼저 걸어, 이 객체가 늘 먼저 지워져요).
 */
class AddonVehicle : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("AddonVehicle comes from Addon.vehicles")
    Q_PROPERTY(int sysid READ sysid CONSTANT)
    Q_PROPERTY(bool active READ active NOTIFY activeChanged)
    Q_PROPERTY(QString firmware READ firmware NOTIFY firmwareChanged)
    Q_PROPERTY(QString firmwareVersion READ firmwareVersion NOTIFY firmwareVersionChanged)
    Q_PROPERTY(QString vehicleClass READ vehicleClass NOTIFY vehicleClassChanged)
    Q_PROPERTY(QVariantMap link READ link NOTIFY linkChanged)
    Q_PROPERTY(QVariantMap arming READ arming NOTIFY armingChanged)
    Q_PROPERTY(QVariantMap attitude READ attitude NOTIFY attitudeChanged)
    Q_PROPERTY(QVariantMap position READ position NOTIFY positionChanged)
    Q_PROPERTY(QVariantMap gps READ gps NOTIFY gpsChanged)
    Q_PROPERTY(QVariantMap battery READ battery NOTIFY batteryChanged)
    Q_PROPERTY(QVariantMap flight READ flight NOTIFY flightChanged)
    Q_PROPERTY(QVariantMap navTarget READ navTarget NOTIFY navTargetChanged)
    Q_PROPERTY(QVariantList components READ components NOTIFY componentsChanged)
public:
    /** 기체 하나를 플러그인 하나에 보여 줄 객체를 만들고 그 기체 상태의 신호에 이어요.
     * 입력: 호스트(감시 touch), 플러그인 이름, 기체, 부모(그 플러그인의 Addon)예요.
     * 출력: 상태 묶음이 바뀌면 같은 이름의 …Changed를 내는 객체예요.
     * 실패: 없어요.
     */
    AddonVehicle(AddonHost& host, const QString& pluginId, kgc::vehicle::registry::Vehicle& vehicle, QObject* parent);
    int sysid() const;
    bool active() const;
    QString firmware() const;
    QString firmwareVersion() const;
    QString vehicleClass() const;
    QVariantMap link() const;
    QVariantMap arming() const;
    QVariantMap attitude() const;
    QVariantMap position() const;
    QVariantMap gps() const;
    QVariantMap battery() const;
    QVariantMap flight() const;
    QVariantMap navTarget() const;
    QVariantList components() const;
signals:
    void activeChanged();
    void firmwareChanged();
    void firmwareVersionChanged();
    void vehicleClassChanged();
    void linkChanged();
    void armingChanged();
    void attitudeChanged();
    void positionChanged();
    void gpsChanged();
    void batteryChanged();
    void flightChanged();
    void navTargetChanged();
    void componentsChanged();
private:
    void touchPlugin() const;            // 플러그인 JS가 돌기 직전 감시에 알려요(§4.7)
    void followClass();                  // 종류가 바뀌었을 때만 vehicleClassChanged(5.2-3)
    AddonHost& host_;
    QString pluginId_;
    QPointer<kgc::vehicle::registry::Vehicle> vehicle_;
    int sysid_ = 0;
    QString announcedClass_;             // 마지막으로 알린 종류 — 알릴지 가르는 데만 써요
};
}
