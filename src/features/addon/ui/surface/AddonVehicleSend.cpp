// [0.8.0 3.2 3.3 5.4 5.5 5.6 5.7 5.12] specs/features/0.8.0-addon-code.md
#include "AddonVehicle.h"
#include "AddonApi.h"
#include "AddonHost.h"
#include "ModeGate.h"
#include "ParamGate.h"
#include "PluginCommands.h"
#include <kgc/params/ParamService.h>
#include <kgc/vehicle/registry/Vehicle.h>
#include <kgc/vehicle/states/VehicleStates.h>
#include <QJSEngine>
#include <QMetaObject>
namespace kgc::addon {
namespace {
using kgc::vehicle::registry::Vehicle;

QVariantMap vehicleGone()
{
    return {{QStringLiteral("status"), QStringLiteral("failed")}, {QStringLiteral("result"), -1},
            {QStringLiteral("reason"), QStringLiteral("vehicle gone")}};
}
}

QStringList AddonVehicle::modes() const
{
    return vehicle_ ? host_.modes().modes(*vehicle_) : QStringList();
}

bool AddonVehicle::paramsReady() const
{
    return vehicle_ && host_.params().ready(*vehicle_);
}

void AddonVehicle::setMode(const QString& name, const QJSValue& done)
{
    // 닫힌 표면(멈춘 플러그인)은 아무것도 하지 않아요(§5.12).
    if (closed()) return;
    if (!vehicle_) {
        QMetaObject::invokeMethod(this, [this, done] { answer(done, vehicleGone()); }, Qt::QueuedConnection);
        return;
    }
    host_.modes().setMode(pluginId_, *vehicle_, name, this, [this, done](const QVariantMap& status) { answer(done, status); });
}

void AddonVehicle::sendCommand(const QVariantMap& command, const QJSValue& done)
{
    if (closed()) return;
    if (!vehicle_) {
        QMetaObject::invokeMethod(this, [this, done] { answer(done, vehicleGone()); }, Qt::QueuedConnection);
        return;
    }
    host_.commands().send(pluginId_, *vehicle_, command, this, [this, done](const QVariantMap& status) { answer(done, status); });
}

QVariantMap AddonVehicle::sendRaw(const QString& name, const QVariantMap& fields, const QVariant& targetCompid)
{
    // 닫힌 표면은 보내지 않고 문제·로그도 남기지 않아요.
    if (closed()) return {{QStringLiteral("ok"), false}, {QStringLiteral("reason"), QStringLiteral("no link")}};
    if (!vehicle_) return {{QStringLiteral("ok"), false}, {QStringLiteral("reason"), QStringLiteral("vehicle gone")}};
    return host_.commands().sendRaw(pluginId_, *vehicle_, name, fields, targetCompid);
}

QVariantMap AddonVehicle::param(const QString& name) const
{
    if (!vehicle_) return {{QStringLiteral("known"), false}};
    return host_.params().read(*vehicle_, name);
}

void AddonVehicle::writeParam(const QString& name, double value, const QJSValue& done)
{
    if (closed()) return;
    if (!vehicle_) {
        QMetaObject::invokeMethod(this, [this, done] { answer(done, vehicleGone()); }, Qt::QueuedConnection);
        return;
    }
    host_.params().write(pluginId_, *vehicle_, name, value, this, [this, done](const QVariantMap& status) { answer(done, status); });
}

AddonApi* AddonVehicle::api() const { return qobject_cast<AddonApi*>(parent()); }

bool AddonVehicle::closed() const
{
    const AddonApi* owner = api();
    return !owner || owner->closed();
}

void AddonVehicle::followParams()
{
    // 앱이 든 값이 실제로 바뀐 이름만 오고(ParamGate가 거름), 다 받음은 내려받기 상태가 바뀔 때마다 다시 읽게 해요.
    connect(&host_.params(), &ParamGate::valuesChanged, this, [this](Vehicle* vehicle, const QStringList& names) {
        if (vehicle != vehicle_.data()) return;
        touchPlugin();
        for (const QString& name : names) emit paramChanged(name);
    });
    if (auto* service = kgc::params::ParamService::of(vehicle_.data())) {
        connect(service, &kgc::params::ParamService::downloadStateChanged, this, [this] {
            touchPlugin();
            emit paramsReadyChanged();
        });
    }
}

void AddonVehicle::cutRelays()
{
    if (vehicle_) disconnect(vehicle_->states(), nullptr, this, nullptr);
    disconnect(&host_.params(), nullptr, this, nullptr);
    if (auto* service = kgc::params::ParamService::of(vehicle_.data())) disconnect(service, nullptr, this, nullptr);
}

void AddonVehicle::answer(const QJSValue& done, const QVariantMap& status)
{
    // 멈춘 플러그인의 늦은 결과는 버려요: 붙잡은 엔진에서도 플러그인 JS를 부르지 않아요(§5.12).
    AddonApi* owner = api();
    auto* engine = owner ? qobject_cast<QJSEngine*>(owner->parent()) : nullptr;
    if (!engine || owner->closed() || !done.isCallable()) return;
    touchPlugin();
    const QJSValue result = done.call({engine->toScriptValue(status)});
    if (!result.isError()) return;
    // 이 오류는 엔진의 warnings로 가지 않으므로 그 플러그인의 문제로 남겨요(§3.2).
    owner->addProblem(QStringLiteral("runtime"), QStringLiteral("Callback error: %1").arg(result.toString()),
                      result.property(QStringLiteral("fileName")).toString(), result.property(QStringLiteral("lineNumber")).toInt());
}
}
