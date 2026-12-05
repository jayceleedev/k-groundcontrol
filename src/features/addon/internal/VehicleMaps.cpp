// [0.8.0 5.2 5.5] specs/features/0.8.0-addon-code.md
// [0.8.0 5.2] specs/features/0.8.0-addon-code.md
#include "VehicleMaps.h"
#include <algorithm>
namespace kgc::addon {
// 키는 Q_PROPERTY를 돌려 만들지 않고 표 그대로 적어요: 플러그인이 보는 이름은 API의 약속이에요.
// 정수(qint64·int)도 double로 넣어요 — JS에는 수가 하나뿐이고 이 값들은 모두 2^53 아래예요.
QVariantMap linkMap(const kgc::vehicle::states::LinkBundle& bundle)
{
    return {{QStringLiteral("connected"), bundle.connected},
            {QStringLiteral("lost"), bundle.lost},
            {QStringLiteral("lastMessageMs"), double(bundle.lastMessageMs)}};
}

QVariantMap armingMap(const kgc::vehicle::states::ArmingBundle& bundle)
{
    return {{QStringLiteral("armed"), bundle.armed},
            {QStringLiteral("modeId"), double(bundle.modeId)},
            {QStringLiteral("modeName"), bundle.modeName},
            {QStringLiteral("systemStatus"), double(bundle.systemStatus)}};
}

QVariantMap attitudeMap(const kgc::vehicle::states::AttitudeBundle& bundle)
{
    return {{QStringLiteral("rollDeg"), bundle.rollDeg},
            {QStringLiteral("pitchDeg"), bundle.pitchDeg},
            {QStringLiteral("yawDeg"), bundle.yawDeg}};
}

QVariantMap positionMap(const kgc::vehicle::states::PositionBundle& bundle)
{
    return {{QStringLiteral("latDeg"), bundle.latDeg},
            {QStringLiteral("lonDeg"), bundle.lonDeg},
            {QStringLiteral("altAmslM"), bundle.altAmslM},
            {QStringLiteral("altRelM"), bundle.altRelM},
            {QStringLiteral("groundSpeedMs"), bundle.groundSpeedMs},
            {QStringLiteral("climbMs"), bundle.climbMs},
            {QStringLiteral("headingDeg"), bundle.headingDeg},
            {QStringLiteral("homeLatDeg"), bundle.homeLatDeg},
            {QStringLiteral("homeLonDeg"), bundle.homeLonDeg},
            {QStringLiteral("homeAltAmslM"), bundle.homeAltAmslM}};
}

QVariantMap gpsMap(const kgc::vehicle::states::GpsBundle& bundle)
{
    return {{QStringLiteral("fixType"), double(bundle.fixType)},
            {QStringLiteral("satellites"), double(bundle.satellites)},
            {QStringLiteral("hdop"), bundle.hdop}};
}

QVariantMap batteryMap(const kgc::vehicle::states::BatteryBundle& bundle)
{
    return {{QStringLiteral("voltageV"), bundle.voltageV},
            {QStringLiteral("currentA"), bundle.currentA},
            {QStringLiteral("remainingPct"), double(bundle.remainingPct)}};
}

QVariantMap flightMap(const kgc::vehicle::states::FlightBundle& bundle)
{
    return {{QStringLiteral("landedState"), double(bundle.landedState)},
            {QStringLiteral("vtolState"), double(bundle.vtolState)}};
}

QVariantMap navTargetMap(const kgc::vehicle::states::NavTargetBundle& bundle)
{
    return {{QStringLiteral("latDeg"), bundle.latDeg},
            {QStringLiteral("lonDeg"), bundle.lonDeg},
            {QStringLiteral("altM"), bundle.altM},
            {QStringLiteral("orbitRadiusM"), bundle.orbitRadiusM},
            {QStringLiteral("orbitLatDeg"), bundle.orbitLatDeg},
            {QStringLiteral("orbitLonDeg"), bundle.orbitLonDeg},
            {QStringLiteral("targetCount"), double(bundle.targetCount)}};
}

QVariantList componentsList(const kgc::vehicle::states::ComponentsBundle& bundle)
{
    // 묶음의 두 목록은 같은 차례(compid 오름차순)라 칸마다 짝지어요. 길이가 다르면 짧은 쪽까지만이에요.
    QVariantList list;
    const qsizetype count = std::min(bundle.compids.size(), bundle.types.size());
    for (qsizetype at = 0; at < count; ++at) {
        list.append(QVariantMap{{QStringLiteral("compid"), double(bundle.compids.at(at))},
                                {QStringLiteral("type"), double(bundle.types.at(at))}});
    }
    return list;
}

QString vehicleClassName(kgc::vehicle::firmware::VehicleClass value)
{
    using kgc::vehicle::firmware::VehicleClass;
    switch (value) {
    case VehicleClass::Multicopter: return QStringLiteral("multicopter");
    case VehicleClass::FixedWing: return QStringLiteral("fixedWing");
    case VehicleClass::Vtol: return QStringLiteral("vtol");
    case VehicleClass::Other: return QStringLiteral("other");
    case VehicleClass::Unknown: break;
    }
    return QStringLiteral("unknown");
}

kgc::vehicle::firmware::VehicleClass vehicleClassFor(const kgc::vehicle::firmware::FirmwarePlugin& plugin,
                                                     const kgc::vehicle::states::VehicleStates& states)
{
    const int type = states.capabilities().vehicleType;
    const int vtol = states.flight().vtolState;
    if (plugin.vtolStateDecidesClass(type) && vtol < 0) return kgc::vehicle::firmware::VehicleClass::Unknown;
    return kgc::vehicle::firmware::vehicleClassOf(type, vtol);
}
}
