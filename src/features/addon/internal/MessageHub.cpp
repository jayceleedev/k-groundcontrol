// [0.8.0 5.3 5.12] specs/features/0.8.0-addon-code.md
#include "MessageHub.h"
#include "Coalescer.h"
#include "Constants.h"
#include "Watchdog.h"
#include <kgc/app/scheduler/Scheduler.h>
#include <kgc/comm/mavlink/MessageCodec.h>
#include <kgc/vehicle/registry/VehicleRegistry.h>
#include <QDateTime>
#include <QHash>
#include <QList>
#include <QMap>
#include <QPointer>
#include <QSet>
#include <QStringList>
namespace kgc::addon {
namespace {
// 구독 하나예요. owner가 지워지면 이벤트 고리에 예약된 전달도 Qt가 버려요.
struct HubSubscription {
    QPointer<QObject> owner;
    QString plugin;
    quint32 msgid = 0;
    int sysid = 0;
    int compid = 1;
    bool every = false;
    MessageHub::Deliver deliver;
};
// 열쇠마다 마지막으로 온 값이에요. active는 그 메시지가 온 때의 활성 기체(sysid 0 구독의 거르기)예요.
struct HubLatest {
    QVariantMap header;
    QVariantMap fields;
    int active = 0;
};
// 플러그인 하나의 받기 흐름이에요: 한도·최신 값·이번 10초에 버린 이름.
struct HubFlow {
    Coalescer coalescer;
    QHash<DeliveryKey, HubLatest> latest;
    QSet<QString> droppedNames;
    int live = 0;
};

// 거르기(코드 스펙 5.3-4): sysid 0 = 그때의 활성 기체, −1 = 모든 기체; compid 1 = 자동조종기, −1 = 모두, 0은 아무것과도 맞지 않아요.
bool hubAccepts(const HubSubscription& subscription, int sysid, int compid, int active)
{
    const bool system = subscription.sysid == -1 || (subscription.sysid == 0 ? active > 0 && sysid == active : sysid == subscription.sysid);
    const bool component = subscription.compid == -1 || (subscription.compid != 0 && compid == subscription.compid);
    return system && component;
}

// 전달은 늘 이벤트 고리로 해요: 기체 신호 안에서 플러그인 JS를 부르지 않아요(5.3-7).
void hubPost(const HubSubscription& subscription, const QVariantMap& header, const QVariantMap& fields)
{
    if (!subscription.owner) return;
    QMetaObject::invokeMethod(subscription.owner.data(), [deliver = subscription.deliver, header, fields] {
        deliver(header, fields);
    }, Qt::QueuedConnection);
}
}

std::optional<quint32> messageIdOf(const QString& name)
{
    const auto* info = kgc::comm::mavlink::messageInfo(QByteArrayView(name.toUtf8()));
    if (!info) return std::nullopt;
    return info->id;
}

struct MessageHub::Private {
    Private(kgc::vehicle::registry::VehicleRegistry& registry, ProblemFn report) : vehicles(registry), problem(std::move(report)) {}
    kgc::vehicle::registry::VehicleRegistry& vehicles;
    ProblemFn problem;
    QMap<int, HubSubscription> subscriptions;          // 구독한 차례
    QHash<quint32, int> wanted;                        // 메시지 id → 구독 수
    QHash<QString, HubFlow> flows;                     // 플러그인 → 받기 흐름
    QHash<QObject*, QList<QMetaObject::Connection>> links;   // 기체 → 두 신호의 연결
    int nextHandle = 0;
    qint64 reportAt = 0;

    void attach(MessageHub& hub, kgc::vehicle::registry::Vehicle* vehicle);
    void receive(const mavlink_message_t& message);
    void deliverLatest(const QString& plugin, HubFlow& flow, const DeliveryKey& key);
    void tick();
    void reportDropped();
};

void MessageHub::Private::attach(MessageHub& hub, kgc::vehicle::registry::Vehicle* vehicle)
{
    if (!vehicle || links.contains(vehicle)) return;
    // 자동조종기의 것과 다른 컴포넌트의 것을 같은 길로 받아요. 메시지의 sysid·compid가 거르기와 열쇠예요.
    const auto handler = [this](const mavlink_message_t& message) { receive(message); };
    links.insert(vehicle, {connect(vehicle, &kgc::vehicle::registry::Vehicle::messageReceived, &hub, handler),
                           connect(vehicle, &kgc::vehicle::registry::Vehicle::componentMessageReceived, &hub, handler)});
}

void MessageHub::Private::receive(const mavlink_message_t& message)
{
    // 아무도 원하지 않는 메시지는 풀지 않아요. 원하면 한 번만 풀어 그 id의 모든 구독이 나눠 써요.
    if (!wanted.contains(message.msgid)) return;
    const auto* info = kgc::comm::mavlink::messageInfo(message.msgid);
    if (!info) return;
    const QVariantMap fields = kgc::comm::mavlink::decodeMessage(*info, message);
    const QString name = QString::fromLatin1(info->name);
    const QVariantMap header{{QStringLiteral("name"), name}, {QStringLiteral("sysid"), int(message.sysid)},
                             {QStringLiteral("compid"), int(message.compid)},
                             {QStringLiteral("time"), QDateTime::currentMSecsSinceEpoch()}};
    const qint64 now = Watchdog::nowMs();
    const auto* activeVehicle = vehicles.active();
    const int active = activeVehicle ? activeVehicle->sysid() : 0;
    const DeliveryKey key{message.msgid, int(message.sysid), int(message.compid)};
    QSet<QString> offered;
    for (const HubSubscription& subscription : std::as_const(subscriptions)) {
        if (subscription.msgid != message.msgid || !hubAccepts(subscription, message.sysid, message.compid, active)) continue;
        HubFlow& flow = flows[subscription.plugin];
        if (subscription.every) {
            // every는 플러그인의 몫 하나를 함께 써요. 모자라면 버리고 그 이름을 이번 10초 문제에 더해요.
            if (flow.coalescer.admitEvery(now)) hubPost(subscription, header, fields);
            else flow.droppedNames.insert(name);
            continue;
        }
        // 최신 값은 플러그인마다 한 번 덮어써요. 같은 플러그인의 다른 최신 값 구독은 전달 때 함께 받아요.
        if (offered.contains(subscription.plugin)) continue;
        offered.insert(subscription.plugin);
        flow.latest.insert(key, {header, fields, active});
        flow.coalescer.offer(key, now);
        if (flow.coalescer.due(key, now)) {
            flow.coalescer.take(key, now);
            deliverLatest(subscription.plugin, flow, key);
        }
    }
}

void MessageHub::Private::deliverLatest(const QString& plugin, HubFlow& flow, const DeliveryKey& key)
{
    const HubLatest latest = flow.latest.value(key);
    for (const HubSubscription& subscription : std::as_const(subscriptions)) {
        if (subscription.plugin != plugin || subscription.every || subscription.msgid != key.msgid) continue;
        if (hubAccepts(subscription, key.sysid, key.compid, latest.active)) hubPost(subscription, latest.header, latest.fields);
    }
}

void MessageHub::Private::tick()
{
    // 빠른 흐름의 최신 값은 여기서 나가요. 틱이 일찍 와도 due가 50 ms보다 촘촘하게 보내지 않아요.
    const qint64 now = Watchdog::nowMs();
    for (auto it = flows.begin(); it != flows.end(); ++it) {
        for (const DeliveryKey& key : it->coalescer.pending()) {
            if (!it->coalescer.due(key, now)) continue;
            it->coalescer.take(key, now);
            deliverLatest(it.key(), *it, key);
        }
    }
    if (reportAt == 0) reportAt = now;
    if (now - reportAt < kDroppedReportPeriod.count()) return;
    reportAt = now;
    reportDropped();
}

void MessageHub::Private::reportDropped()
{
    for (auto it = flows.begin(); it != flows.end(); ++it) {
        const int dropped = it->coalescer.dropped();
        if (dropped <= 0) continue;
        QStringList names(it->droppedNames.cbegin(), it->droppedNames.cend());
        names.sort();
        problem(it.key(), QStringLiteral("Messages dropped: %1 in the last 10 s (%2)").arg(dropped).arg(names.join(QStringLiteral(", "))));
        it->coalescer.clearDropped();
        it->droppedNames.clear();
    }
}

MessageHub::MessageHub(kgc::vehicle::registry::VehicleRegistry& vehicles, kgc::app::scheduler::Scheduler& scheduler,
                       ProblemFn problem, QObject* parent)
    : QObject(parent), d_(std::make_unique<Private>(vehicles, std::move(problem)))
{
    // 기체마다 두 신호에 이어요. 기체가 사라지면 끊고, 구독은 남아 같은 sysid가 다시 오면 다시 받아요(5.3-12).
    for (const auto& vehicle : vehicles.vehicles()) d_->attach(*this, vehicle.data());
    connect(&vehicles, &kgc::vehicle::registry::VehicleRegistry::vehicleAdded, this,
            [this](kgc::vehicle::registry::Vehicle* vehicle) { d_->attach(*this, vehicle); });
    connect(&vehicles, &kgc::vehicle::registry::VehicleRegistry::vehicleRemoved, this,
            [this](kgc::vehicle::registry::Vehicle* vehicle) {
                for (const QMetaObject::Connection& link : d_->links.take(vehicle)) disconnect(link);
            });
    scheduler.registerTask(QStringLiteral("addonDelivery"), kCoalescePeriod, this, this, [this] { d_->tick(); });
}

MessageHub::~MessageHub() = default;

int MessageHub::subscribe(QObject* owner, const QString& plugin, quint32 msgid, int sysid, int compid, bool every, Deliver deliver)
{
    HubFlow& flow = d_->flows[plugin];
    if (flow.live >= kSubscriptionsMax) {
        const auto* info = kgc::comm::mavlink::messageInfo(msgid);
        d_->problem(plugin, QStringLiteral("Subscription limit reached: %1").arg(info ? QString::fromLatin1(info->name) : QString::number(msgid)));
        return -1;
    }
    ++flow.live;
    ++d_->wanted[msgid];
    const int handle = ++d_->nextHandle;
    d_->subscriptions.insert(handle, {owner, plugin, msgid, sysid, compid, every, std::move(deliver)});
    return handle;
}

void MessageHub::unsubscribe(int handle)
{
    const auto it = d_->subscriptions.constFind(handle);
    if (it == d_->subscriptions.cend()) return;
    if (--d_->wanted[it->msgid] <= 0) d_->wanted.remove(it->msgid);
    if (auto flow = d_->flows.find(it->plugin); flow != d_->flows.end()) --flow->live;
    d_->subscriptions.erase(it);
}

void MessageHub::forget(const QString& plugin)
{
    for (auto it = d_->subscriptions.begin(); it != d_->subscriptions.end();) {
        if (it->plugin != plugin) {
            ++it;
            continue;
        }
        if (--d_->wanted[it->msgid] <= 0) d_->wanted.remove(it->msgid);
        it = d_->subscriptions.erase(it);
    }
    d_->flows.remove(plugin);
}
}
