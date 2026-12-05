// [0.8.0 5.7 5.12] specs/features/0.8.0-addon-code.md
#include "ParamGate.h"
#include "Constants.h"
#include "Events.h"
#include <kgc/addon/ModuleId.h>
#include <kgc/app/log/Log.h>
#include <kgc/params/Errors.h>
#include <kgc/params/ParamService.h>
#include <kgc/params/Params.h>
#include <kgc/vehicle/registry/Vehicle.h>
#include <kgc/vehicle/safety/VehicleScope.h>
#include <QElapsedTimer>
#include <QHash>
#include <QMetaObject>
#include <QPointer>
#include <QSet>
#include <cmath>
#include <utility>
namespace kgc::addon {
namespace {
using kgc::vehicle::registry::Vehicle;
using Done = std::function<void(const QVariantMap&)>;

QVariantMap paramAnswer(const char* status, const QString& reason)
{
    return {{QStringLiteral("status"), QString::fromLatin1(status)}, {QStringLiteral("reason"), reason}};
}

// NaN끼리는 같은 값으로 봐요(기체가 같은 값을 다시 보낸 것은 알리지 않아요).
bool paramSameValue(double before, double after)
{
    return before == after || (std::isnan(before) && std::isnan(after));
}
}

struct ParamGate::Private {
    struct Write { QPointer<QObject> context; Done done; std::shared_ptr<bool> ended; };
    struct Craft {
        QList<QMetaObject::Connection> connections;
        QHash<QString, double> announced;          // 이름마다 마지막으로 알린 값 — 알릴지 가르는 데만 써요
        QStringList changed;                       // 이번 고리에 모은 이름
        QSet<QString> changedSet;
        QHash<QString, QList<qint64>> starts;      // 플러그인마다 시작한 쓰기의 때
        QList<Write> writes;                       // 도는 한 개 쓰기
    };
    Private(kgc::vehicle::safety::ArmedPolicy& armed, ProblemFn report) : policy(armed), problem(std::move(report)) { clock.start(); }
    kgc::vehicle::safety::ArmedPolicy& policy;
    ProblemFn problem;
    QElapsedTimer clock;
    QHash<Vehicle*, Craft> crafts;
};

QString paramRefusal(const ParamCheck& check)
{
    // 차례(5.7-4): 이름 → 읽기 전용 → 시동 정책 → 패널 작업·바꿀 값 → 1초 한도.
    if (!check.known) return QStringLiteral("parameter unknown");
    if (check.readOnly) return QStringLiteral("read-only parameter");
    // 시동 중 ParamSingle은 길게 누르기(AllowWithWarning)예요. 앱은 플러그인 대신 그 창을 보일 수 없어 거절해요.
    if (check.decision != kgc::vehicle::safety::Decision::Allow) return QStringLiteral("armed");
    if (check.panelBusy || check.pending) return QStringLiteral("busy");
    const auto recent = std::ranges::count_if(check.recentStartsMs, [&check](qint64 at) { return check.nowMs - at < 1000; });
    if (recent >= kParamWritesPerSecond) return QStringLiteral("rate limit");
    return {};
}

QVariantMap paramStatus(const kgc::app::errors::Result<void>& result)
{
    using kgc::params::ParamError;
    using kgc::params::make;
    if (result) return paramAnswer("accepted", {});
    const kgc::app::errors::ErrorCode error = result.error();
    if (error == make(ParamError::Busy)) return paramAnswer("refused", QStringLiteral("busy"));
    if (error == make(ParamError::NotFound)) return paramAnswer("refused", QStringLiteral("parameter unknown"));
    if (error == make(ParamError::ReadOnly)) return paramAnswer("refused", QStringLiteral("read-only parameter"));
    if (error == make(ParamError::NotANumber) || error == make(ParamError::NotInteger) || error == make(ParamError::TypeLimit))
        return paramAnswer("refused", QStringLiteral("bad parameter"));
    if (error == make(ParamError::Armed)) return paramAnswer("refused", QStringLiteral("armed"));
    if (error == make(ParamError::Timeout)) return paramAnswer("timedOut", {});
    return paramAnswer("failed", {});
}

ParamGate::ParamGate(kgc::vehicle::safety::ArmedPolicy& policy, ProblemFn problem, QObject* parent)
    : QObject(parent), d_(std::make_unique<Private>(policy, std::move(problem)))
{
}

ParamGate::~ParamGate() = default;

QVariantMap ParamGate::read(Vehicle& vehicle, const QString& name)
{
    // 앱의 모델만 읽고 기체에 다시 묻지 않아요.
    const kgc::params::ParamService* service = kgc::params::ParamService::of(&vehicle);
    const kgc::params::Param* param = service ? service->params()->find(name) : nullptr;
    if (!param) return {{QStringLiteral("known"), false}};
    return {{QStringLiteral("known"), true}, {QStringLiteral("value"), param->value}, {QStringLiteral("type"), int(param->type)}};
}

bool ParamGate::ready(Vehicle& vehicle) const
{
    const kgc::params::ParamService* service = kgc::params::ParamService::of(&vehicle);
    return service && service->downloadState() == kgc::params::DownloadState::Complete;
}

void ParamGate::write(const QString& plugin, Vehicle& vehicle, const QString& name, double value, QObject* context, Done done)
{
    // 흐름: 1. paramRefusal 2. ParamService::writeSingle(패널의 작업·대기값·백업과 따로) 3. 끝(늘 이벤트 고리)에 로그와 done.
    kgc::params::ParamService* service = kgc::params::ParamService::of(&vehicle);
    const kgc::params::Param* param = service ? service->params()->find(name) : nullptr;
    const kgc::params::ParamMeta* meta = service ? service->params()->meta(name) : nullptr;
    Private::Craft& craft = d_->crafts[&vehicle];
    QList<qint64>& starts = craft.starts[plugin];
    const qint64 now = d_->clock.elapsed();
    starts.removeIf([now](qint64 at) { return now - at >= 1000; });
    ParamCheck check;
    check.known = param != nullptr;
    check.readOnly = meta && meta->readOnly;
    check.decision = d_->policy.check(kgc::app::job::OperationKind::ParamSingle, kgc::vehicle::safety::VehicleScope::One(&vehicle));
    check.panelBusy = service && service->job();
    check.pending = param && param->pending.has_value();
    check.nowMs = now;
    check.recentStartsMs = starts;
    if (const QString reason = paramRefusal(check); !reason.isEmpty()) {
        const QVariantMap status = paramAnswer("refused", reason);
        QMetaObject::invokeMethod(context, [done, status] { done(status); }, Qt::QueuedConnection);
        d_->problem(plugin, QStringLiteral("Parameter write refused: %1 (%2)").arg(name, reason));
        KGC_LOG_WARN(kCategory, AddonEvent::PluginParamRefused, "Param write refused: %1, %2, %3", plugin, name, reason);
        return;
    }
    starts.append(now);
    const Private::Write entry{context, done, std::make_shared<bool>(false)};
    craft.writes.append(entry);
    const double before = param->value;
    // 문맥은 이 게이트예요: 도는 쓰기를 알고 끝을 늘 받아요(5.7-8). 플러그인의 문맥은 QPointer로 따로 봐요.
    service->writeSingle(name, value, this, [this, key = &vehicle, alive = QPointer<Vehicle>(&vehicle), plugin, name, before, entry](
                                                kgc::app::errors::Result<void> result) {
        if (*entry.ended) return;
        *entry.ended = true;
        if (const auto found = d_->crafts.find(key); found != d_->crafts.end())
            found->writes.removeIf([&entry](const Private::Write& one) { return one.ended == entry.ended; });
        // 기체가 지워지며 끝난 쓰기(~ParamService의 Timeout)는 vehicle gone이에요.
        const QVariantMap status = alive ? paramStatus(result) : paramAnswer("failed", QStringLiteral("vehicle gone"));
        const QString word = status.value(QStringLiteral("status")).toString();
        if (word == QStringLiteral("accepted")) {
            const kgc::params::ParamService* written = kgc::params::ParamService::of(alive.data());
            const kgc::params::Param* after = written ? written->params()->find(name) : nullptr;
            KGC_LOG_INFO(kCategory, AddonEvent::PluginParamWritten, "Param written by plugin: %1, %2 %3 -> %4", plugin, name, before,
                         after ? after->value : before);
        } else if (word == QStringLiteral("refused")) {
            const QString reason = status.value(QStringLiteral("reason")).toString();
            d_->problem(plugin, QStringLiteral("Parameter write refused: %1 (%2)").arg(name, reason));
            KGC_LOG_WARN(kCategory, AddonEvent::PluginParamRefused, "Param write refused: %1, %2, %3", plugin, name, reason);
        }
        if (entry.context) entry.done(status);
    });
}

void ParamGate::watch(Vehicle& vehicle)
{
    kgc::params::ParamService* service = kgc::params::ParamService::of(&vehicle);
    if (!service) return;
    const kgc::params::Params* model = service->params();
    Private::Craft& craft = d_->crafts[&vehicle];
    if (!craft.connections.isEmpty()) return;
    for (const kgc::params::Param& param : model->all()) craft.announced.insert(param.name, param.value);
    // 값이 실제로 바뀐 행만 모아요: 대기값·메타데이터·글만 바뀐 것과 같은 값이 다시 온 것은 알리지 않아요(5.7-3).
    const auto note = [this, key = &vehicle, model](int row, bool inserted) {
        const auto found = d_->crafts.find(key);
        if (found == d_->crafts.end() || row < 0 || row >= model->all().size()) return;
        const kgc::params::Param& param = model->all().at(row);
        const auto last = found->announced.constFind(param.name);
        if (!inserted && last != found->announced.cend() && paramSameValue(*last, param.value)) return;
        found->announced.insert(param.name, param.value);
        if (found->changedSet.contains(param.name)) return;
        const bool first = found->changed.isEmpty();
        found->changed.append(param.name);
        found->changedSet.insert(param.name);
        if (!first) return;
        // 플러그인 JS가 ParamService::receive(기체 메시지 처리) 안에서 돌지 않게 이벤트 고리로 한 번 알려요.
        QMetaObject::invokeMethod(this, [this, key, alive = QPointer<Vehicle>(key)] {
            const auto ready = d_->crafts.find(key);
            if (!alive || ready == d_->crafts.end()) return;
            const QStringList names = std::exchange(ready->changed, {});
            ready->changedSet.clear();
            if (!names.isEmpty()) emit valuesChanged(key, names);
        }, Qt::QueuedConnection);
    };
    using kgc::params::Params;
    craft.connections << connect(model, &Params::dataChanged, this, [note](const QModelIndex& top, const QModelIndex& bottom, const QList<int>& roles) {
        if (!roles.isEmpty() && !roles.contains(Params::ValueRole)) return;
        for (int row = top.row(); row <= bottom.row(); ++row) note(row, false);
    }) << connect(model, &Params::rowsInserted, this, [note](const QModelIndex&, int first, int last) {
        for (int row = first; row <= last; ++row) note(row, true);
    }) << connect(model, &Params::rowsRemoved, this, [this, key = &vehicle, model] {
        const auto found = d_->crafts.find(key);
        if (found == d_->crafts.end()) return;
        for (auto it = found->announced.begin(); it != found->announced.end();) it = model->find(it.key()) ? std::next(it) : found->announced.erase(it);
    });
}

void ParamGate::forget(Vehicle& vehicle)
{
    // ParamService는 기체와 함께 지워져 결과를 내지 않을 수 있으므로 게이트가 먼저 끝내요. 그 뒤 오는 끝은 ended가 버려요.
    const Private::Craft craft = d_->crafts.take(&vehicle);
    for (const QMetaObject::Connection& connection : craft.connections) disconnect(connection);
    for (const Private::Write& write : craft.writes) {
        if (*write.ended) continue;
        *write.ended = true;
        const QVariantMap status = paramAnswer("failed", QStringLiteral("vehicle gone"));
        if (write.context) QMetaObject::invokeMethod(write.context, [done = write.done, status] { done(status); }, Qt::QueuedConnection);
    }
}
}
