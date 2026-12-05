// [0.8.0 5.5 5.12] specs/features/0.8.0-addon-code.md
#include "ModeGate.h"
#include "Constants.h"
#include "Events.h"
#include "VehicleMaps.h"
#include <kgc/addon/ModuleId.h>
#include <kgc/app/log/Log.h>
#include <kgc/vehicle/command/Errors.h>
#include <kgc/vehicle/command/StepRunner.h>
#include <kgc/vehicle/firmware/FirmwarePlugin.h>
#include <kgc/vehicle/registry/Vehicle.h>
#include <kgc/vehicle/safety/VehicleScope.h>
#include <QElapsedTimer>
#include <QHash>
#include <QMetaObject>
#include <QPointer>
#include <algorithm>
namespace kgc::addon {
namespace {
using kgc::vehicle::firmware::VehicleClass;
using kgc::vehicle::registry::Vehicle;
using Done = std::function<void(const QVariantMap&)>;

QVariantMap modeAnswer(const char* status, const QString& reason)
{
    return {{QStringLiteral("status"), QString::fromLatin1(status)}, {QStringLiteral("reason"), reason}};
}
}

struct ModeGate::Private {
    struct Run { QPointer<QObject> context; Done done; std::shared_ptr<bool> ended; };
    struct Craft {
        QMetaObject::Connection busy;
        qint64 appEndMs = -1;               // 앱의 마지막 실행이 끝난 때
        qint64 appMode = -1;                // 그때의 arming.modeId
        QHash<QString, qint64> lastStart;   // 플러그인마다 마지막으로 시작한 때
        Run run;                            // 이 기체에서 도는 플러그인 모드 바꾸기(끝나면 비워요)
    };
    Private(kgc::vehicle::safety::ArmedPolicy& armed, ProblemFn report) : policy(armed), problem(std::move(report)) { clock.start(); }
    kgc::vehicle::safety::ArmedPolicy& policy;
    ProblemFn problem;
    QElapsedTimer clock;
    QHash<const Vehicle*, Craft> crafts;
};

QString modeRefusal(const ModeCheck& check)
{
    // 차례(5.5-2): 이름 → 스틱 모드는 땅에서만 → 시동 정책 → 다른 실행 → 앱 실행 뒤 막기 → 2초 한도.
    if (!check.known) return QStringLiteral("mode unknown");
    if (!check.choosable) return QStringLiteral("mode needs landed vehicle");
    if (check.decision != kgc::vehicle::safety::Decision::Allow) return QStringLiteral("armed");
    if (check.running) return QStringLiteral("busy");
    const bool holdOff = check.appEndMs >= 0 && check.nowMs - check.appEndMs < kAppModeHoldOff.count();
    if (holdOff || check.appModeHeld) return QStringLiteral("app action");
    if (check.lastStartMs >= 0 && check.nowMs - check.lastStartMs < kModePeriod.count()) return QStringLiteral("rate limit");
    return {};
}

QVariantMap modeStatus(const kgc::app::errors::Result<void>& result, const QString& vehicleReason)
{
    using kgc::vehicle::command::StepError;
    using kgc::vehicle::command::make;
    if (result) return modeAnswer("accepted", {});
    const kgc::app::errors::ErrorCode error = result.error();
    // 기체가 실패를 설명한 글이 있으면 그것이 reason이에요.
    if (error == make(StepError::Denied) || error == make(StepError::TemporarilyRejected)) return modeAnswer("denied", vehicleReason);
    if (error == make(StepError::NoAck)) return modeAnswer("timedOut", vehicleReason);
    if (error == make(StepError::Unsupported) || error == make(StepError::Failed) || error == make(StepError::ModeNotChanged)
        || error == make(StepError::ArmNotChanged))
        return modeAnswer("failed", vehicleReason);
    if (error == make(StepError::NoLink)) return modeAnswer("failed", QStringLiteral("no link"));
    if (error == make(StepError::Gone)) return modeAnswer("failed", QStringLiteral("vehicle gone"));
    if (error == make(StepError::Preempted)) return modeAnswer("cancelled", QStringLiteral("app action"));
    return modeAnswer("failed", {});
}

ModeGate::ModeGate(kgc::vehicle::safety::ArmedPolicy& policy, ProblemFn problem, QObject* parent)
    : QObject(parent), d_(std::make_unique<Private>(policy, std::move(problem)))
{
}

ModeGate::~ModeGate() = default;

void ModeGate::setMode(const QString& plugin, Vehicle& vehicle, const QString& name, QObject* context, Done done)
{
    // 흐름: 1. modeRefusal 2. setModeSteps(빈 목록은 mode unknown) 3. StepRunner::start(…, yielding) 4. 끝은 늘 이벤트 고리로.
    const VehicleClass vehicleClass = vehicleClassFor(vehicle.plugin(), *vehicle.states());
    const QList<kgc::vehicle::firmware::FlightMode> list = vehicle.plugin().flightModes(vehicleClass);
    const auto mode = std::ranges::find(list, name, &kgc::vehicle::firmware::FlightMode::name);
    Private::Craft& craft = d_->crafts[&vehicle];
    ModeCheck check;
    check.known = mode != list.end();
    check.choosable = check.known && kgc::vehicle::firmware::modeChoosable(*mode, vehicle.states()->flight().landedState);
    check.decision = d_->policy.check(kgc::app::job::OperationKind::FlyAction, kgc::vehicle::safety::VehicleScope::One(&vehicle));
    check.running = vehicle.steps()->running();
    check.nowMs = d_->clock.elapsed();
    check.lastStartMs = craft.lastStart.value(plugin, -1);
    check.appEndMs = craft.appEndMs;
    check.appModeHeld = appModeHeld(vehicle);
    QString reason = modeRefusal(check);
    QList<kgc::vehicle::firmware::CommandStep> steps;
    // 빈 단계 목록은 StepRunner가 곧바로 성공으로 끝내므로 시작하지 않아요.
    if (reason.isEmpty()) steps = vehicle.plugin().setModeSteps(vehicleClass, mode->customMode);
    if (reason.isEmpty() && steps.isEmpty()) reason = QStringLiteral("mode unknown");
    if (!reason.isEmpty()) {
        const QVariantMap status = modeAnswer("refused", reason);
        QMetaObject::invokeMethod(context, [done, status] { done(status); }, Qt::QueuedConnection);
        d_->problem(plugin, QStringLiteral("Command refused: setMode %1 (%2)").arg(name, reason));
        KGC_LOG_WARN(kCategory, AddonEvent::PluginCommandRefused, "Plugin command refused: %1, command %2, %3", plugin,
                     QStringLiteral("setMode ") + name, reason);
        return;
    }
    craft.lastStart.insert(plugin, check.nowMs);
    KGC_LOG_INFO(kCategory, AddonEvent::PluginMode, "Plugin mode: %1, sysid %2, %3", plugin, vehicle.sysid(), name);
    craft.run = {context, done, std::make_shared<bool>(false)};
    // 밀린 실행의 끝은 앱의 start 안에서, 보통의 끝은 HEARTBEAT 처리 안에서 와요. 플러그인 JS는 그 밖에서 돌게 늘 이벤트 고리로 넘겨요.
    auto finished = [this, key = &vehicle, answer = QPointer<QObject>(context), done,
                     ended = craft.run.ended](kgc::app::errors::Result<void> result, const QString& vehicleReason) {
        if (*ended) return;
        *ended = true;
        // 끝난 실행은 적어 둔 done(플러그인의 QJSValue를 쥐어요)을 놓아요. forget은 끝난 실행을 건너뛰어요.
        if (const auto found = d_->crafts.find(key); found != d_->crafts.end() && found->run.ended == ended) found->run = {};
        const QVariantMap status = modeStatus(result, vehicleReason);
        if (!answer) return;
        // 밀린 끝이면 앱의 start가 이 끝 뒤에 첫 명령의 송신을 이벤트 고리에 넣어요(큐가 비었을 때). 한 번 더 넘겨 그 송신이 먼저
        // 나가게 해요: 플러그인의 done이 바쁘게 돌아도 사용자의 RTL을 늦추지 않아요(기능 스펙 6.5-18).
        const bool preempted = !result && result.error() == kgc::vehicle::command::make(kgc::vehicle::command::StepError::Preempted);
        QMetaObject::invokeMethod(answer, [answer, done, status, preempted] {
            if (!preempted) done(status);
            else if (answer) QMetaObject::invokeMethod(answer, [done, status] { done(status); }, Qt::QueuedConnection);
        }, Qt::QueuedConnection);
    };
    vehicle.steps()->start(steps, false, this, std::move(finished), {}, true);
}

QStringList ModeGate::modes(const Vehicle& vehicle) const
{
    QStringList names;
    const VehicleClass vehicleClass = vehicleClassFor(vehicle.plugin(), *vehicle.states());
    for (const kgc::vehicle::firmware::FlightMode& mode : vehicle.plugin().flightModes(vehicleClass)) names.append(mode.name);
    return names;
}

bool ModeGate::appModeHeld(const Vehicle& vehicle) const
{
    // 앱의 마지막 실행이 끝날 때의 모드와 지금 모드가 둘 다 그 종류의 RTL·착륙 확인 모드면 사용자의 귀환·착륙이 이어지는 중이에요.
    const auto craft = d_->crafts.constFind(&vehicle);
    const qint64 now = vehicle.states()->arming().modeId;
    if (craft == d_->crafts.cend() || craft->appMode < 0 || now < 0) return false;
    const VehicleClass vehicleClass = vehicleClassFor(vehicle.plugin(), *vehicle.states());
    if (vehicleClass == VehicleClass::Unknown) return false;
    QList<std::uint32_t> confirm;
    const auto& firmware = vehicle.plugin();
    for (const auto& step : firmware.rtlSteps(vehicleClass) + firmware.landSteps(vehicleClass)) confirm += step.confirmModes;
    return confirm.contains(std::uint32_t(craft->appMode)) && confirm.contains(std::uint32_t(now));
}

void ModeGate::watch(Vehicle& vehicle)
{
    Private::Craft& craft = d_->crafts[&vehicle];
    if (craft.busy) return;
    // busy()가 거짓이 되는 때가 fly·mission 실행의 끝이에요(양보 실행은 알리지 않아요).
    craft.busy = connect(vehicle.steps(), &kgc::vehicle::command::StepRunner::busyChanged, this, [this, key = &vehicle] {
        const auto found = d_->crafts.find(key);
        if (found == d_->crafts.end() || key->steps()->busy()) return;
        found->appEndMs = d_->clock.elapsed();
        found->appMode = key->states()->arming().modeId;
    });
}

void ModeGate::forget(Vehicle& vehicle)
{
    // StepRunner는 기체와 함께 지워지거나 Gone을 늦게 내므로 게이트가 먼저 끝내요. 그 뒤 오는 끝은 ended가 버려요.
    const Private::Craft craft = d_->crafts.take(&vehicle);
    disconnect(craft.busy);
    if (!craft.run.ended || *craft.run.ended) return;
    *craft.run.ended = true;
    const QVariantMap status = modeAnswer("failed", QStringLiteral("vehicle gone"));
    if (craft.run.context) QMetaObject::invokeMethod(craft.run.context, [done = craft.run.done, status] { done(status); }, Qt::QueuedConnection);
}
}
