// [0.7.0 7.3 T3] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/vehicle/firmware/FirmwarePluginFactory.h>
#include <kgc/vehicle/firmware/MissionRules.h>
#include <QtTest>
#include <array>
#include <cmath>
#include <limits>
#include <optional>
using kgc::vehicle::firmware::FirmwarePlugin;
using kgc::vehicle::firmware::FirmwarePluginFactory;
using kgc::vehicle::firmware::MissionRules;
using kgc::vehicle::firmware::VehicleClass;
using Item = kgc::vehicle::firmware::MissionItem;
using Numbers = QList<int>;
inline constexpr double N = std::numeric_limits<double>::quiet_NaN();
inline constexpr std::uint8_t kAp = 3, kPx4 = 12, kGeneric = 250;
inline constexpr std::array kAutopilots{kAp, kPx4, kGeneric};
inline constexpr auto kMc = VehicleClass::Multicopter, kFw = VehicleClass::FixedWing, kVt = VehicleClass::Vtol,
                      kOther = VehicleClass::Other, kUnknown = VehicleClass::Unknown;
inline constexpr std::array kClasses{kMc, kFw, kVt, kOther, kUnknown};
// 표의 P(도)예요.
inline constexpr double kLat = 35.1591658, kLon = 129.1611946;
inline constexpr double kTolerance = 1e-9;
inline const FirmwarePlugin& pluginOf(std::uint8_t autopilot)
{
    // 규칙의 참조를 쓰는 동안 플러그인이 살아 있어야 해요.
    static const auto ardupilot = FirmwarePluginFactory::create(kAp);
    static const auto px4 = FirmwarePluginFactory::create(kPx4);
    static const auto generic = FirmwarePluginFactory::create(kGeneric);
    return *(autopilot == kAp ? ardupilot : autopilot == kPx4 ? px4 : generic);
}
inline const MissionRules& rulesOf(std::uint8_t autopilot) { return pluginOf(autopilot).missionRules(); }
inline bool same(double a, double b, double tolerance = 0) { return (std::isnan(a) && std::isnan(b)) || std::abs(a - b) <= tolerance; }
inline bool sameFloat(double a, double b) { return same(static_cast<float>(a), static_cast<float>(b)); }
inline bool sameHead(const Item& a, const Item& b)
{
    return a.command == b.command && a.frame == b.frame && a.autocontinue == b.autocontinue;
}
// 저장 값 비교: param1~4·7은 float32로, param5·6은 tolerance 안이에요.
inline bool sameValue(const Item& a, const Item& b, double tolerance)
{
    return sameHead(a, b) && sameFloat(a.param1, b.param1) && sameFloat(a.param2, b.param2) && sameFloat(a.param3, b.param3)
        && sameFloat(a.param4, b.param4) && sameFloat(a.param7, b.param7)
        && same(a.param5, b.param5, tolerance) && same(a.param6, b.param6, tolerance);
}
inline QString text(const Item& item)
{
    QStringList params;
    for (const double value : {item.param1, item.param2, item.param3, item.param4, item.param5, item.param6, item.param7})
        params << QString::number(value, 'g', 17);
    return QStringLiteral("%1 f%2 [%3] auto %4").arg(item.command).arg(item.frame).arg(params.join(", ")).arg(item.autocontinue);
}
// 명령 0~65535 가운데 조건에 맞는 것이에요.
template <typename Condition>
Numbers commandsWhere(Condition matches)
{
    Numbers found;
    for (int command = 0; command <= std::numeric_limits<std::uint16_t>::max(); ++command)
        if (matches(static_cast<std::uint16_t>(command))) found << command;
    return found;
}
// 표의 줄마다 이름이 줄 이름인 데이터 줄을 만들어요. 값은 표의 몇째 줄인지예요.
template <typename Row, std::size_t Count>
void addRows(const Row (&rows)[Count])
{
    QTest::addColumn<int>("index");
    for (std::size_t i = 0; i < Count; ++i) QTest::newRow(rows[i].name) << int(i);
}
