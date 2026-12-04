// [0.8.0 4.7] specs/features/0.8.0-addon-code.md
#pragma once
#include <QObject>
#include <QString>
#include <memory>
class QQmlEngine;
namespace kgc::app::scheduler { class Scheduler; }
namespace kgc::addon {
// 플러그인 JS가 GUI 스레드를 오래 붙잡으면 감시 스레드가 엔진을 하나씩 끊어 보고, 맥박이 돌아온 엔진을 탓해요.
// GUI 스레드는 100 ms마다 맥박(addonPulse)을 남기고, 감시 스레드(addonWatchdog)가 25 ms마다 그것을 봐요.
// 끊는 차례는 맥박이 멈출 때 사건을 받던 엔진(창 지킴의 표시)이 먼저예요.
class Watchdog : public QObject {
    Q_OBJECT
public:
    Watchdog(kgc::app::scheduler::Scheduler& scheduler, QObject* parent);
    ~Watchdog() override;
    void add(const QString& id, QQmlEngine* engine);   // 엔진은 QML이 한 줄 돌기 전에 감시에 들어요
    void remove(const QString& id);                     // 돌아온 뒤 감시 스레드는 그 엔진을 만지지 않아요
    void touch(const QString& id);                      // 플러그인 코드를 부르기 직전마다(끊는 차례의 근거)
    void noteDelivery(const QQmlEngine* engine);        // GUI 스레드, 사건마다(§4.5 G0); 플러그인 엔진이 아니면 nullptr
    static qint64 nowMs();
signals:
    void started();
    void pulsed();
    void blamed(const QString& id, qint64 stallMs);
    void uninterruptible(const QString& id, qint64 stallStartMs);   // 끊어도 안 돌아왔고 표시된 플러그인이 있음
    void unattributed(qint64 stallMs);
    void guiBusy(int sharePercent);
private:
    struct Private;
    std::unique_ptr<Private> d_;
};
}
