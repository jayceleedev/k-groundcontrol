// [0.8.0 3.2 3.3 5.4 5.5 5.6 5.7 5.12] specs/features/0.8.0-addon-code.md
// [0.8.0 3.2 3.3 5.2] specs/features/0.8.0-addon-code.md
#pragma once
#include <QJSValue>
#include <QObject>
#include <QPointer>
#include <QQmlEngine>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>
namespace kgc::vehicle::registry { class Vehicle; }
namespace kgc::addon {
class AddonHost;
class AddonApi;
/** 플러그인이 보는 기체 하나예요(플러그인 API 1.0 읽기, 1.1 보내기).
 * 입력: Addon(AddonApi)이 등록부의 기체마다 만들어요(부모 = 그 플러그인의 Addon, C++ 소유).
 * 출력: sysid·active·firmware·firmwareVersion·vehicleClass와 상태 여덟 묶음(link·arming·attitude·position·gps·battery·flight·navTarget),
 *       components예요. 값은 읽을 때마다 기체 상태에서 만들고(담아 두지 않아요) 묶음이 바뀌면 그 …Changed가 와요.
 *       [1.1] modes·paramsReady·param 읽기와 setMode·sendCommand·sendRaw·writeParam 보내기예요. 보내기는 앱의 보내기 길과 시동 정책을
 *       지나고, 결과(done)는 늘 이벤트 고리에서 불려요.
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
    Q_PROPERTY(QStringList modes READ modes NOTIFY modesChanged)                    // [0.8.1]
    Q_PROPERTY(bool paramsReady READ paramsReady NOTIFY paramsReadyChanged)         // [0.8.1]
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
    QStringList modes() const;                    // 그 종류의 모드 이름(앱의 모드 내림 목록과 같은 차례), 종류를 모르면 빈 목록
    bool paramsReady() const;                     // 앱이 파라미터를 다 받았음
    /** 이름으로 모드를 바꿔요(앱에 양보하는 실행이에요).
     * 입력: modes에 있는 이름 name과 결과를 받을 함수 done이에요.
     * 출력: done({status, reason}) — accepted·denied·failed·timedOut·cancelled(앱의 동작이 끼어들면 reason "app action").
     * 실패: 보내기 전에 거절하면 status "refused"와 reason(mode unknown·mode needs landed vehicle·armed·busy·app action·rate limit)이에요.
     * 흐름:
     * 1. ModeGate::setMode — modeRefusal로 거절을 보고 StepRunner::start(…, yielding)로 모드 단계를 재시도 없이 보내요.
     * 2. 끝을 이벤트 고리로 받아 done을 불러요(멈춘 플러그인이면 버려요).
     */
    Q_INVOKABLE void setMode(const QString& name, const QJSValue& done);                               // [0.8.1]
    /** COMMAND_LONG(기본)이나 COMMAND_INT(form "int")를 보내요.
     * 입력: 명령 객체 command({command, param1…param7, targetCompid, form, frame, x, y, z})와 결과를 받을 함수 done이에요.
     * 출력: done({status, result, reason}) — result는 기체의 MAV_RESULT, 답이 없으면 −1이에요.
     * 실패: 앱이 보내기 전에 거절하면 status "refused"와 reason(거부 표의 글, field …, component unknown, busy, rate limit …)이에요.
     * 흐름:
     * 1. PluginCommands::send — parseCommand·sendRefusal·바이트 몫을 봐요.
     * 2. 자동조종기로 가는 511·512는 기체의 큐, 그 밖은 플러그인·기체마다의 큐로 보내고 ACK를 기다려요.
     * 3. commandStatus로 옮긴 결과를 이벤트 고리에서 done으로 넘겨요.
     */
    Q_INVOKABLE void sendCommand(const QVariantMap& command, const QJSValue& done);                    // [0.8.1]
    /** 허용 목록의 MAVLink 메시지 하나를 보내요(GPS_RTCM_DATA는 온전한 RTCM3만, 조각은 모아서).
     * 입력: 대문자 메시지 이름 name, 필드 fields, 대상 컴포넌트 targetCompid(기본 1, 0~255의 정수)예요.
     * 출력: {ok, reason}이에요. 대상 칸은 앱이 이 기체와 targetCompid로 채워요.
     * 실패: {ok: false, reason}(not allowed·field …·armed·rate limit·no link·vehicle gone)이에요.
     */
    Q_INVOKABLE QVariantMap sendRaw(const QString& name, const QVariantMap& fields, const QVariant& targetCompid = 1);   // [0.8.1] 정수가 아니면 field targetCompid: …(§5.6-2 ②)
    /** 앱이 이미 받아 둔 파라미터 값을 읽어요(기체에 다시 묻지 않아요).
     * 입력: 파라미터 이름 name이에요.
     * 출력: {known: true, value, type(MAV_PARAM_TYPE)}이에요.
     * 실패: 모르는 이름이면 {known: false}예요.
     */
    Q_INVOKABLE QVariantMap param(const QString& name) const;                                          // [0.8.1]
    /** 파라미터 하나를 써요(파라미터 화면의 쓰기와 따로, 백업 없음).
     * 입력: 이름 name, 값 value, 결과를 받을 함수 done이에요.
     * 출력: done({status, reason}) — accepted·timedOut·failed예요.
     * 실패: status "refused"와 reason(parameter unknown·read-only parameter·armed·busy·rate limit·bad parameter)이에요.
     * 흐름:
     * 1. ParamGate::write — paramRefusal로 거절을 봐요.
     * 2. ParamService::writeSingle — PARAM_SET을 보내고 돌아온 값을 확인해요.
     * 3. 끝을 이벤트 고리에서 done으로 넘겨요.
     */
    Q_INVOKABLE void writeParam(const QString& name, double value, const QJSValue& done);              // [0.8.1]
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
    void modesChanged();                       // [0.8.1] 종류가 바뀌어 모드 목록이 바뀜
    void paramsReadyChanged();                 // [0.8.1]
    void paramChanged(const QString& name);    // [0.8.1]
private:
    friend class AddonApi;               // close()가 cutRelays를 불러요
    AddonApi* api() const;               // 부모(그 플러그인의 Addon)
    bool closed() const;                 // 그 플러그인이 멈춰 표면이 닫혔음(§4.12 4)
    void followParams();                 // 파라미터 값 바뀜·다 받음을 이어요(5.7-2, 5.7-3)
    void cutRelays();                    // 앱 신호의 다리를 모두 끊어요(Addon::close)
    void answer(const QJSValue& done, const QVariantMap& status);   // 결과를 플러그인 함수에 넘기고 오류면 Callback error
    void touchPlugin() const;            // 플러그인 JS가 돌기 직전 감시에 알려요(§4.7)
    void followClass();                  // 종류가 바뀌었을 때만 vehicleClassChanged(5.2-3)
    AddonHost& host_;
    QString pluginId_;
    QPointer<kgc::vehicle::registry::Vehicle> vehicle_;
    int sysid_ = 0;
    QString announcedClass_;             // 마지막으로 알린 종류 — 알릴지 가르는 데만 써요
};
}
