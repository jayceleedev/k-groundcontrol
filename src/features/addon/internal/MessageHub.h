// [0.8.0 5.3] specs/features/0.8.0-addon-code.md
#pragma once
#include <QObject>
#include <QString>
#include <QVariantMap>
#include <functional>
#include <memory>
#include <optional>
namespace kgc::app::scheduler { class Scheduler; }
namespace kgc::vehicle::registry { class VehicleRegistry; }
namespace kgc::addon {
std::optional<quint32> messageIdOf(const QString& name);   // 고정 방언의 대문자 이름 그대로, 없으면 없음
// 플러그인의 메시지 구독을 모아 알려진 기체의 메시지를 한 번만 풀고, 플러그인마다 묶어(최신 값·every 몫) 이벤트 고리로 전해요(GUI 스레드).
// 이 헤더는 ui/surface가 include하므로 MAVLink 형을 쓰지 않아요.
class MessageHub : public QObject {
    Q_OBJECT
public:
    using Deliver = std::function<void(const QVariantMap& header, const QVariantMap& fields)>;
    using ProblemFn = std::function<void(const QString& plugin, const QString& text)>;   // 문제 kind runtime
    MessageHub(kgc::vehicle::registry::VehicleRegistry& vehicles, kgc::app::scheduler::Scheduler& scheduler,
               ProblemFn problem, QObject* parent);
    ~MessageHub() override;
    int subscribe(QObject* owner, const QString& plugin, quint32 msgid, int sysid, int compid, bool every, Deliver deliver);   // −1: 한도
    void unsubscribe(int handle);
    void forget(const QString& plugin);                  // 플러그인 멈춤: 그 구독과 Coalescer를 모두 지움
private:
    struct Private;
    std::unique_ptr<Private> d_;
};
}
