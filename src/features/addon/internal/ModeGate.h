// [0.8.0 5.5] specs/features/0.8.0-addon-code.md
#pragma once
#include <kgc/app/errors/Result.h>
#include <kgc/vehicle/safety/ArmedPolicy.h>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>
#include <functional>
#include <memory>
namespace kgc::vehicle::registry { class Vehicle; }
namespace kgc::addon {
struct ModeCheck {
    bool known = false;                     // 이름이 flightModes(종류)에 있음
    bool choosable = false;                 // modeChoosable(모드, landedState)
    kgc::vehicle::safety::Decision decision = kgc::vehicle::safety::Decision::Allow;   // FlyAction
    bool running = false;                   // steps()->running()
    qint64 nowMs = 0;
    qint64 lastStartMs = -1;                // 이 플러그인이 이 기체에 마지막으로 시작한 때, 없으면 −1
    qint64 appEndMs = -1;                   // 이 기체에서 앱의 실행이 마지막으로 끝난 때, 없으면 −1
    bool appModeHeld = false;               // 앱의 마지막 실행이 끝날 때의 모드와 지금 모드가 둘 다 RTL·착륙 단계의 확인 모드(5.5-7)
};
QString modeRefusal(const ModeCheck& check);                                       // 빈 글 = 시작
QVariantMap modeStatus(const kgc::app::errors::Result<void>& result, const QString& vehicleReason);   // {status, reason}
// 플러그인의 모드 바꾸기를 기체의 StepRunner에서 양보 실행으로 돌리고, 앱 실행이 끝난 뒤에는 막아요.
class ModeGate : public QObject {
    Q_OBJECT
public:
    using ProblemFn = std::function<void(const QString& plugin, const QString& text)>;   // 문제 kind send
    ModeGate(kgc::vehicle::safety::ArmedPolicy& policy, ProblemFn problem, QObject* parent);
    ~ModeGate() override;
    void setMode(const QString& plugin, kgc::vehicle::registry::Vehicle& vehicle, const QString& name, QObject* context,
                 std::function<void(const QVariantMap&)> done);
    QStringList modes(const kgc::vehicle::registry::Vehicle& vehicle) const;           // flightModes(종류)의 이름
    bool appModeHeld(const kgc::vehicle::registry::Vehicle& vehicle) const;            // 지금 그 기체의 appModeHeld(5.5-7), PluginCommands가 씀(5.4-6)
    void watch(kgc::vehicle::registry::Vehicle& vehicle);   // 기체가 나타남: 앱 실행의 끝(busyChanged)을 적기 시작
    void forget(kgc::vehicle::registry::Vehicle& vehicle);  // 기체가 사라짐: 도는 모드 바꾸기는 failed/vehicle gone
private:
    struct Private;
    std::unique_ptr<Private> d_;
};
}
