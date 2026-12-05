// [0.8.0 5.4 5.6] specs/features/0.8.0-addon-code.md
#pragma once
#include "CommandGate.h"
#include "Constants.h"
#include "PluginCommands.h"
#include "RawGate.h"
#include <kgc/vehicle/registry/Vehicle.h>
#include <QElapsedTimer>
#include <QHash>
#include <QList>
#include <QMetaObject>
#include <QPointer>
#include <QString>
#include <cstdint>
#include <map>
#include <memory>
namespace kgc::addon {
// PluginCommands.cpp(명령·큐), PluginCommandsRaw.cpp(원시 메시지), PluginStreams.cpp(바꾼 스트림 되돌리기)가 함께 쓰는 상태예요.
struct PluginCommands::Private {
    struct Waiting { quint64 id = 0; HeadCommand head; };               // 넣고 done이 아직 오지 않은 명령
    struct PluginQueue {                                                  // 플러그인·기체마다의 큐
        kgc::vehicle::command::CommandQueue* queue = nullptr;
        std::shared_ptr<bool> appAction = std::make_shared<bool>(false);  // 앱 실행이 멈춘 큐: 그 Gone은 app action이에요
        QList<Waiting> waiting;                                           // 넣은 차례(머리가 지금 ACK를 기다려요)
    };
    struct Stream { int target = 1; std::uint32_t id = 0; bool operator==(const Stream&) const = default; };
    struct Restore {
        QString plugin;
        Stream stream;
        std::shared_ptr<bool> settled = std::make_shared<bool>(false);   // 답을 받았거나 앱 끝에 곧바로 보냈음(로그 줄은 한 번이에요)
    };
    struct Craft {                                                        // 기체 하나의 것
        QPointer<kgc::vehicle::registry::Vehicle> vehicle;
        QList<QMetaObject::Connection> connections;                       // ACK·busyChanged(첫 플러그인 큐 때 한 번)
        int waitingApp = 0;                                               // 기체의 큐의 플러그인 쪽 511·512(되돌림 포함)
        QHash<QString, PluginQueue> queues;
        QHash<QString, QList<Stream>> streams;                            // 플러그인마다 바꾼 자동조종기 스트림(대상 0·1, id)
        QHash<QString, RtcmAssembler> rtcm;
        QList<Restore> restores;                                          // 기체의 큐 자리가 비기를 기다리는 되돌림
        QList<Restore> restoring;                                         // 기체의 큐에 넣고 답을 아직 받지 못한 되돌림
    };
    Private(PluginCommands& self, kgc::vehicle::safety::ArmedPolicy& armed, const ModeGate& gate, ProblemFn report)
        : owner(self), policy(armed), modes(gate), problem(std::move(report))
    {
        clock.start();
    }
    PluginCommands& owner;
    kgc::vehicle::safety::ArmedPolicy& policy;
    const ModeGate& modes;
    ProblemFn problem;
    QHash<kgc::vehicle::registry::Vehicle*, Craft> crafts;
    QHash<QString, std::shared_ptr<bool>> stopFlags;                      // 플러그인마다, 멈춘 뒤 처음 보낼 때 새로 만들어요
    std::map<QString, ByteBudget> budgets;                                // 플러그인마다 kRawBytesPerSecond
    ByteBudget shared{kRawBytesAllPerSecond};                              // 모든 플러그인이 나눠 써요
    QElapsedTimer clock;
    quint64 nextId = 0;

    // PluginCommands.cpp
    Craft& craftOf(kgc::vehicle::registry::Vehicle& vehicle);
    std::shared_ptr<bool> stopFlag(const QString& plugin);
    bool admitBytes(const QString& plugin, int bytes);                    // 둘 다 맞을 때만 둘 다 써요
    void listen(Craft& craft, kgc::vehicle::registry::Vehicle& vehicle);
    void takeAck(kgc::vehicle::registry::Vehicle* vehicle, const __mavlink_message& message);
    void stopForApp(kgc::vehicle::registry::Vehicle* vehicle);
    void sendOwn(const QString& plugin, kgc::vehicle::registry::Vehicle& vehicle, const CommandRequest& request, QObject* context,
                 std::function<void(const QVariantMap&)> done);
    void sendApp(const QString& plugin, kgc::vehicle::registry::Vehicle& vehicle, const CommandRequest& request, QObject* context,
                 std::function<void(const QVariantMap&)> done);
    void appSlotFreed(kgc::vehicle::registry::Vehicle* vehicle);
    // PluginCommandsRaw.cpp
    QVariantMap refuseRaw(const QString& plugin, const QString& name, const QString& reason);
    // PluginStreams.cpp
    void restore(const QString& plugin, bool exiting);
    void pumpRestores(kgc::vehicle::registry::Vehicle* vehicle);
    void restoreNow(Craft& craft);                                        // 앱 끝: 답을 못 받은 되돌림과 자리를 기다리던 되돌림을 곧바로
};
}
