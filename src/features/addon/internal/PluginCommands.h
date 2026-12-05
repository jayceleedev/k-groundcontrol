// [0.8.0 5.4 5.6] specs/features/0.8.0-addon-code.md
#pragma once
#include <QObject>
#include <QString>
#include <QVariant>
#include <QVariantMap>
#include <functional>
#include <memory>
namespace kgc::vehicle::registry { class Vehicle; }
namespace kgc::vehicle::safety { class ArmedPolicy; }
namespace kgc::addon {
class ModeGate;
// 플러그인의 명령과 원시 메시지를 앱의 보내기 길로 내보내요: 플러그인·기체마다의 큐, 기체의 큐(511·512), 바이트 몫, 바꾼 스트림 되돌리기.
class PluginCommands : public QObject {
    Q_OBJECT
public:
    using ProblemFn = std::function<void(const QString& plugin, const QString& text)>;   // 문제 kind send
    PluginCommands(kgc::vehicle::safety::ArmedPolicy& policy, const ModeGate& modes, ProblemFn problem, QObject* parent);   // modes: appModeHeld(5.4-6)
    ~PluginCommands() override;                             // 앱 끝: 기체의 큐에 남은 스트림 되돌림을 곧바로 보냄(5.4-16)
    void send(const QString& plugin, kgc::vehicle::registry::Vehicle& vehicle, const QVariantMap& command, QObject* context,
              std::function<void(const QVariantMap& status)> done);
    QVariantMap sendRaw(const QString& plugin, kgc::vehicle::registry::Vehicle& vehicle, const QString& name,
                        const QVariantMap& fields, const QVariant& targetCompid);      // {ok, reason}
    void stop(const QString& plugin, bool exiting = false); // 그 플러그인의 큐를 멈추고 결과는 버림, 바꾼 스트림을 되돌림(5.4.6)
    void forget(kgc::vehicle::registry::Vehicle& vehicle);  // 기체가 사라짐: 남은 명령은 vehicle gone
private:
    struct Private;
    std::unique_ptr<Private> d_;
};
}
