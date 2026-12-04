// [0.8.0 3.2 3.3 5.3] specs/features/0.8.0-addon-code.md
#pragma once
#include <QJSValue>
#include <QObject>
#include <QPointer>
#include <QQmlEngine>
#include <QQmlParserStatus>
#include <QString>
namespace kgc::addon {
class AddonApi;
class MessageHub;
/** 플러그인 QML이 MAVLink 메시지 하나를 받겠다고 적는 객체예요(플러그인 API 1.0).
 * 입력: name(ardupilotmega 방언의 대문자 이름), sysid(0 = 활성 기체, −1 = 모든 기체), compid(1 = 자동조종기, −1 = 모두),
 *       every(참이면 모두, 거짓이면 열쇠마다 최신 값만), enabled예요.
 * 출력: 맞는 메시지가 오면 이벤트 고리에서 received({name, sysid, compid, time, fields})를 내요.
 * 실패: 모르는 이름은 문제 "Unknown message: %1", 65번째 구독은 문제 "Subscription limit reached: %1"이고 둘 다 구독이 없어요.
 *       앱 엔진에서 만들면 아무것도 받지 않아요.
 */
class MessageSubscription : public QObject, public QQmlParserStatus {
    Q_OBJECT
    Q_INTERFACES(QQmlParserStatus)
    QML_ELEMENT
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY nameChanged)
    Q_PROPERTY(int sysid READ sysid WRITE setSysid NOTIFY sysidChanged)
    Q_PROPERTY(int compid READ compid WRITE setCompid NOTIFY compidChanged)
    Q_PROPERTY(bool every READ every WRITE setEvery NOTIFY everyChanged)
    Q_PROPERTY(bool enabled READ enabled WRITE setEnabled NOTIFY enabledChanged)
public:
    /** 빈 구독을 만들어요. QML이 속성을 다 넣은 뒤(componentComplete) 구독해요.
     * 입력: 부모예요.
     * 출력: 아직 구독하지 않은 객체예요.
     * 실패: 없어요.
     */
    explicit MessageSubscription(QObject* parent = nullptr);
    /** 구독을 내리고 지워져요. 예약된 전달은 Qt가 버려요.
     * 입력: 없어요.
     * 출력: 없어요.
     * 실패: 없어요.
     */
    ~MessageSubscription() override;
    QString name() const;
    void setName(const QString& value);
    int sysid() const;
    void setSysid(int value);
    int compid() const;
    void setCompid(int value);
    bool every() const;
    void setEvery(bool value);
    bool enabled() const;
    void setEnabled(bool value);
    void classBegin() override;
    void componentComplete() override;
signals:
    void nameChanged();
    void sysidChanged();
    void compidChanged();
    void everyChanged();
    void enabledChanged();
    void received(const QJSValue& message);
private:
    void resubscribe();                      // 앞 구독을 내리고 지금 값으로 다시(5.3-1)
    bool live();                             // 이 객체의 엔진이 아직 그 플러그인의 돌고 있는 엔진인지, 아니면 구독을 내려요(5.3-11)
    void dropSubscription();
    void deliver(int generation, const QVariantMap& header, const QVariantMap& fields);
    QString name_;
    int sysid_ = 0;
    int compid_ = 1;
    bool every_ = false;
    bool enabled_ = true;
    bool complete_ = false;
    int handle_ = -1;
    int generation_ = 0;                     // 다시 구독할 때마다 늘어요: 앞 구독의 늦은 전달을 버려요
    QPointer<MessageHub> hub_;
    QPointer<AddonApi> api_;
};
}
