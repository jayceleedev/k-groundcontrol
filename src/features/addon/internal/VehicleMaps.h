// [0.8.0 5.2 5.5] specs/features/0.8.0-addon-code.md
// [0.8.0 5.2] specs/features/0.8.0-addon-code.md
#pragma once
#include <kgc/vehicle/firmware/FirmwarePlugin.h>
#include <kgc/vehicle/states/ComponentsBundle.h>
#include <kgc/vehicle/states/VehicleStates.h>
#include <QString>
#include <QVariantList>
#include <QVariantMap>
namespace kgc::addon {
// 상태 묶음을 플러그인이 보는 값으로 하나씩 옮겨 적어요(플러그인 API 1.0의 키 이름, 코드 스펙 §5.2 표).
// 플랫폼 묶음의 이름이 나중에 바뀌어도 플러그인 쪽 키는 이 함수들이 지켜요. 수는 모두 double이고 모르는 값은 묶음 그대로(NaN·−1)예요.
QVariantMap linkMap(const kgc::vehicle::states::LinkBundle& bundle);
QVariantMap armingMap(const kgc::vehicle::states::ArmingBundle& bundle);
QVariantMap attitudeMap(const kgc::vehicle::states::AttitudeBundle& bundle);
QVariantMap positionMap(const kgc::vehicle::states::PositionBundle& bundle);
QVariantMap gpsMap(const kgc::vehicle::states::GpsBundle& bundle);
QVariantMap batteryMap(const kgc::vehicle::states::BatteryBundle& bundle);
QVariantMap flightMap(const kgc::vehicle::states::FlightBundle& bundle);
QVariantMap navTargetMap(const kgc::vehicle::states::NavTargetBundle& bundle);
QVariantList componentsList(const kgc::vehicle::states::ComponentsBundle& bundle);   // [{compid, type}, …] compid 차례
QString vehicleClassName(kgc::vehicle::firmware::VehicleClass value);
// 기체의 종류예요(5.2-3, fly·mission과 같은 판정): 형만으로 정할 수 없는 기체는 비행 상태(vtol_state)가 올 때까지 Unknown이에요.
// AddonVehicle.vehicleClass와 ModeGate(모드 목록, RTL·착륙 확인 모드)가 이 하나를 써요.
kgc::vehicle::firmware::VehicleClass vehicleClassFor(const kgc::vehicle::firmware::FirmwarePlugin& plugin,
                                                     const kgc::vehicle::states::VehicleStates& states);
}
