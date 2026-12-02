// [0.7.0 7.4 7.5 7.6 7.7 T4 T5 T6 T7] specs/features/0.7.0-mission-code.md
#pragma once
#include "MissionIds.h"
#include <kgc/mission/MissionTypes.h>
#include <kgc/vehicle/firmware/FirmwarePluginFactory.h>
#include <kgc/vehicle/firmware/MissionRules.h>
#include <QRegularExpression>
#include <QtTest>
#include <cmath>
#include <limits>
#include <map>
#include <memory>
using kgc::mission::MissionEntry;
using kgc::mission::PlanPlace;
using kgc::mission::RowKind;
using kgc::mission::RowPlace;
using kgc::vehicle::firmware::FirmwarePlugin;
using kgc::vehicle::firmware::FirmwarePluginFactory;
using kgc::vehicle::firmware::MissionRules;
using kgc::vehicle::firmware::VehicleClass;
using Item = kgc::vehicle::firmware::MissionItem;
using Entries = QList<MissionEntry>;
inline constexpr double kNaN = std::numeric_limits<double>::quiet_NaN();
inline constexpr double kInf = std::numeric_limits<double>::infinity();
// 줄 표기의 N(도)이에요.
inline constexpr double kNLat = 35.1591658, kNLon = 129.1611946;
inline constexpr std::uint8_t kAp = 3, kPx4 = 12, kGeneric = 0;
inline constexpr auto kMc = VehicleClass::Multicopter, kFw = VehicleClass::FixedWing, kVt = VehicleClass::Vtol,
                      kOther = VehicleClass::Other, kUnknown = VehicleClass::Unknown;
// 7.5·7.6의 H예요.
inline const PlanPlace kHome{35.1587, 129.1604, 3};
// 표의 "대상 없음"을 만드는 없는 id예요.
inline constexpr int kMissingId = 999999;
// 규칙은 FirmwarePluginFactory::create(a)->missionRules()이고, 규칙을 쓰는 동안 플러그인을 지우지 않아요.
inline const MissionRules& rulesFor(std::uint8_t autopilot)
{
    static std::map<std::uint8_t, std::unique_ptr<FirmwarePlugin>> plugins;
    auto& plugin = plugins[autopilot];
    if (!plugin) plugin = FirmwarePluginFactory::create(autopilot);
    return plugin->missionRules();
}
inline bool same(double a, double b, double tolerance = 0) { return (std::isnan(a) && std::isnan(b)) || std::abs(a - b) <= tolerance; }
inline double number(const QString& text)
{
    if (text == QLatin1String("nan")) return kNaN;
    if (text == QLatin1String("inf")) return kInf;
    return text.toDouble();
}
inline bool placeCommand(std::uint16_t command)
{
    switch (command) {
    case 16: case 17: case 18: case 19: case 21: case 22: case 31: case 82: case 84: case 85: return true;
    default: return false;
    }
}
/** 표의 줄 표기 하나를 줄로 만들어요(§7.4 줄 표기).
 * 입력: "명령" 뒤에 a(자동), v(기체에서 옴), z(0, 0), n(고도 NaN), f<틀>, @<위도>,<경도>, :<고도>, p<param1>, q<param2>,
 *       >n(점프 대상 줄, entriesOf가 이어요)이 붙은 글, 또는 패턴 줄 C예요.
 * 출력: 16·17·18·19·21·22·31·82·84·85는 틀 3, 그 밖은 틀 2이고 param1~4 0, param7 50(21·85·195는 0), param5·6은 N(22·84는 0, 0)인 줄이에요.
 * 실패: 읽지 못하는 표기는 시험을 멈춰요.
 */
inline MissionEntry entryOf(const QString& token)
{
    MissionEntry entry;
    entry.id = kgc::mission::nextMissionId();
    if (token == QLatin1String("C")) {
        entry.locked = true;
        entry.json = QJsonObject{{"type", "ComplexItem"}, {"complexItemType", "survey"}};
        return entry;
    }
    static const QRegularExpression head(QStringLiteral("^(\\d+)(.*)$"));
    static const QRegularExpression option(QStringLiteral(
        "a|v|z|n|f(\\d+)|@(-?[0-9.]+|nan),(-?[0-9.]+|nan)|:(-?[0-9.]+|nan)|p(-?[0-9.]+|nan|inf)|q(-?[0-9.]+)|>([1-9]\\d*)"));
    const auto match = head.match(token);
    if (!match.hasMatch()) qFatal("Bad row token");
    Item& item = entry.item;
    item.command = std::uint16_t(match.captured(1).toInt());
    const bool place = placeCommand(item.command);
    const bool lift = item.command == 22 || item.command == 84;
    item.frame = place ? 3 : 2;
    item.param5 = lift ? 0 : kNLat;
    item.param6 = lift ? 0 : kNLon;
    item.param7 = (item.command == 21 || item.command == 85 || item.command == 195) ? 0 : 50;
    QString rest = match.captured(2);
    while (!rest.isEmpty()) {
        const auto found = option.match(rest, 0, QRegularExpression::NormalMatch, QRegularExpression::AnchorAtOffsetMatchOption);
        if (!found.hasMatch()) qFatal("Bad row option");
        const QString all = found.captured(0);
        if (all == QLatin1String("a")) entry.ownPlace = false;
        else if (all == QLatin1String("v")) entry.fromVehicle = true;
        else if (all == QLatin1String("z")) item.param5 = item.param6 = 0;
        else if (all == QLatin1String("n")) item.param7 = kNaN;
        else if (all.startsWith('f')) item.frame = std::uint8_t(found.captured(1).toInt());
        else if (all.startsWith('@')) { item.param5 = number(found.captured(2)); item.param6 = number(found.captured(3)); }
        else if (all.startsWith(':')) item.param7 = number(found.captured(4));
        else if (all.startsWith('p')) item.param1 = number(found.captured(5));
        else if (all.startsWith('q')) item.param2 = number(found.captured(6));
        else if (all.startsWith('>')) entry.jumpTarget = -found.captured(7).toInt();
        rest = rest.mid(all.size());
    }
    return entry;
}
// 빈칸으로 나눈 표기들을 줄 목록으로 만들어요. "-"는 빈 목록이고, 177의 ">n"은 n번 줄(1부터)을 가리켜요(목록 밖이면 없는 id).
inline Entries entriesOf(const QString& tokens)
{
    Entries entries;
    for (const QString& token : tokens.split(' ', Qt::SkipEmptyParts))
        if (token != QLatin1String("-")) entries << entryOf(token);
    for (MissionEntry& entry : entries) {
        if (entry.jumpTarget >= 0) continue;
        const int row = -entry.jumpTarget;
        entry.jumpTarget = row <= entries.size() ? entries.at(row - 1).id : kMissingId;
    }
    return entries;
}
inline std::int64_t scaled(double degrees) { return std::llround(degrees * 1e7); }
inline QString describe(const Item& item)
{
    QStringList params;
    for (const double value : {item.param1, item.param2, item.param3, item.param4, item.param5, item.param6, item.param7})
        params << QString::number(value, 'g', 12);
    return QStringLiteral("%1 f%2 [%3]").arg(item.command).arg(item.frame).arg(params.join(QStringLiteral(", ")));
}
inline QString describe(const Entries& entries)
{
    QStringList rows;
    for (const MissionEntry& entry : entries)
        rows << (entry.locked ? QStringLiteral("C") : describe(entry.item) + (entry.ownPlace ? QString() : QStringLiteral(" a")));
    return rows.join(QStringLiteral(" · "));
}
// 표의 줄과 견줘요: 명령·틀·param1·자기 자리, 자리 명령이면 param7, 자기 자리이고 전역 틀이면 위도·경도까지예요.
inline bool sameRow(const MissionEntry& actual, const MissionEntry& want)
{
    const Item& a = actual.item;
    const Item& b = want.item;
    if (actual.locked != want.locked || a.command != b.command || a.frame != b.frame || actual.ownPlace != want.ownPlace) return false;
    if (!same(a.param1, b.param1)) return false;
    if (placeCommand(b.command) && !same(a.param7, b.param7, 1e-9)) return false;
    const bool global = b.frame == 0 || b.frame == 3 || b.frame == 10;
    if (want.ownPlace && global && placeCommand(b.command)) return same(a.param5, b.param5, 1e-9) && same(a.param6, b.param6, 1e-9);
    return true;
}
inline bool sameRows(const Entries& actual, const Entries& want)
{
    if (actual.size() != want.size()) return false;
    for (qsizetype i = 0; i < actual.size(); ++i)
        if (!sameRow(actual.at(i), want.at(i))) return false;
    return true;
}
// 표의 줄마다 이름이 줄 이름인 데이터 줄을 만들어요. 값은 표의 몇째 줄인지예요.
template <typename Row, std::size_t Count>
void addRows(const Row (&rows)[Count])
{
    QTest::addColumn<int>("index");
    for (std::size_t i = 0; i < Count; ++i) QTest::newRow(rows[i].name) << int(i);
}
