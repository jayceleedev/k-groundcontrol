// [0.8.0 3.2 3.3 5.2] specs/features/0.8.0-addon-code.md
#include "AddonVehicle.h"
#include "AddonHost.h"
#include "VehicleMaps.h"
#include "Watchdog.h"
#include <kgc/vehicle/firmware/FirmwarePlugin.h>
#include <kgc/vehicle/registry/Vehicle.h>
#include <kgc/vehicle/registry/VehicleRegistry.h>
#include <kgc/vehicle/states/VehicleStates.h>
namespace kgc::addon {
using kgc::vehicle::states::VehicleStates;

AddonVehicle::AddonVehicle(AddonHost& host, const QString& pluginId, kgc::vehicle::registry::Vehicle& vehicle, QObject* parent)
    : QObject(parent), host_(host), pluginId_(pluginId), vehicle_(&vehicle), sysid_(vehicle.sysid())
{
    announcedClass_ = vehicleClass();
    // 상태 묶음마다 같은 이름의 신호로 옮겨요. 값은 읽을 때 묶음에서 다시 만들어요(5.2-4).
    const VehicleStates* states = vehicle.states();
    const auto relay = [this](void (AddonVehicle::*signal)()) {
        return [this, signal] {
            touchPlugin();
            emit (this->*signal)();
        };
    };
    connect(states, &VehicleStates::linkChanged, this, relay(&AddonVehicle::linkChanged));
    connect(states, &VehicleStates::armingChanged, this, relay(&AddonVehicle::armingChanged));
    connect(states, &VehicleStates::attitudeChanged, this, relay(&AddonVehicle::attitudeChanged));
    connect(states, &VehicleStates::positionChanged, this, relay(&AddonVehicle::positionChanged));
    connect(states, &VehicleStates::gpsChanged, this, relay(&AddonVehicle::gpsChanged));
    connect(states, &VehicleStates::batteryChanged, this, relay(&AddonVehicle::batteryChanged));
    connect(states, &VehicleStates::navTargetChanged, this, relay(&AddonVehicle::navTargetChanged));
    connect(states, &VehicleStates::componentsChanged, this, relay(&AddonVehicle::componentsChanged));
    connect(states, &VehicleStates::flightChanged, this, [this] {
        touchPlugin();
        emit flightChanged();
        followClass();
    });
    // capabilities는 플러그인에게 이름이 없어요: 펌웨어 두 신호와 종류 판정으로 바꿔 알려요(§3.3).
    connect(states, &VehicleStates::capabilitiesChanged, this, [this] {
        touchPlugin();
        emit firmwareChanged();
        emit firmwareVersionChanged();
        followClass();
    });
}

int AddonVehicle::sysid() const { return sysid_; }

bool AddonVehicle::active() const
{
    return vehicle_ && host_.vehicles().active() == vehicle_.data();
}

QString AddonVehicle::firmware() const
{
    return vehicle_ ? vehicle_->states()->capabilities().firmwareName : QString();
}

QString AddonVehicle::firmwareVersion() const
{
    return vehicle_ ? vehicle_->states()->capabilities().firmwareVersion : QString();
}

QString AddonVehicle::vehicleClass() const
{
    using kgc::vehicle::firmware::VehicleClass;
    if (!vehicle_) return vehicleClassName(VehicleClass::Unknown);
    // fly·mission과 같은 판정이에요: 형만으로 정할 수 없는 기체는 비행 상태가 올 때까지 모름이에요(5.2-3).
    const int type = vehicle_->states()->capabilities().vehicleType;
    const int vtol = vehicle_->states()->flight().vtolState;
    if (vehicle_->plugin().vtolStateDecidesClass(type) && vtol < 0) return vehicleClassName(VehicleClass::Unknown);
    return vehicleClassName(kgc::vehicle::firmware::vehicleClassOf(type, vtol));
}

QVariantMap AddonVehicle::link() const
{
    return linkMap(vehicle_ ? vehicle_->states()->link() : kgc::vehicle::states::LinkBundle{});
}

QVariantMap AddonVehicle::arming() const
{
    return armingMap(vehicle_ ? vehicle_->states()->arming() : kgc::vehicle::states::ArmingBundle{});
}

QVariantMap AddonVehicle::attitude() const
{
    return attitudeMap(vehicle_ ? vehicle_->states()->attitude() : kgc::vehicle::states::AttitudeBundle{});
}

QVariantMap AddonVehicle::position() const
{
    return positionMap(vehicle_ ? vehicle_->states()->position() : kgc::vehicle::states::PositionBundle{});
}

QVariantMap AddonVehicle::gps() const
{
    return gpsMap(vehicle_ ? vehicle_->states()->gps() : kgc::vehicle::states::GpsBundle{});
}

QVariantMap AddonVehicle::battery() const
{
    return batteryMap(vehicle_ ? vehicle_->states()->battery() : kgc::vehicle::states::BatteryBundle{});
}

QVariantMap AddonVehicle::flight() const
{
    return flightMap(vehicle_ ? vehicle_->states()->flight() : kgc::vehicle::states::FlightBundle{});
}

QVariantMap AddonVehicle::navTarget() const
{
    return navTargetMap(vehicle_ ? vehicle_->states()->navTarget() : kgc::vehicle::states::NavTargetBundle{});
}

QVariantList AddonVehicle::components() const
{
    return componentsList(vehicle_ ? vehicle_->states()->components() : kgc::vehicle::states::ComponentsBundle{});
}

void AddonVehicle::touchPlugin() const
{
    if (Watchdog* watchdog = host_.watchdog()) watchdog->touch(pluginId_);
}

void AddonVehicle::followClass()
{
    const QString now = vehicleClass();
    if (now == announcedClass_) return;
    announcedClass_ = now;
    touchPlugin();
    emit vehicleClassChanged();
}
}
