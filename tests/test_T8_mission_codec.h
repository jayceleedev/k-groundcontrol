// [0.7.0 7.8 T8] specs/features/0.7.0-mission-code.md
#pragma once
#include "test_T4_mission_rows.h"
#include "MissionCodec.h"
#include <limits>
using kgc::mission::MissionPlan;
using kgc::mission::MissionWire;
using kgc::mission::decodeMission;
using kgc::mission::encodeMission;
using kgc::mission::needsReadBack;
using kgc::mission::sameMission;
using Wires = QList<MissionWire>;
inline constexpr std::int32_t kUnset = std::numeric_limits<std::int32_t>::max();
inline constexpr std::int32_t kLowest = std::numeric_limits<std::int32_t>::min();
inline bool knownPlace(double lat, double lon) { return std::isfinite(lat) && std::isfinite(lon) && !(lat == 0 && lon == 0); }
/** 항목 글 "명령 f틀 [p1, p2, p3, p4] p5, p6, p7"을 항목으로 만들어요(§7.8 항목 글).
 * 입력: 글 text예요. 수는 "nan"도 되고, 적지 않은 p5~p7은 0이에요. 끝에 " ac0"이 있으면 autocontinue 거짓이에요.
 * 출력: 그 항목이에요.
 * 실패: 읽지 못하면 시험을 멈춰요.
 */
inline Item itemText(const QString& text)
{
    static const QRegularExpression form(QStringLiteral(
        "^(\\d+) f(\\d+) \\[([^\\]]*)\\](?: (.*?))?( ac0)?$"));
    const auto match = form.match(text.trimmed());
    if (!match.hasMatch()) qFatal("Bad item text");
    Item item;
    item.command = std::uint16_t(match.captured(1).toInt());
    item.frame = std::uint8_t(match.captured(2).toInt());
    const QStringList head = match.captured(3).split(',');
    const QStringList tail = match.captured(4).split(',', Qt::SkipEmptyParts);
    double* cells[] = {&item.param1, &item.param2, &item.param3, &item.param4, &item.param5, &item.param6, &item.param7};
    if (head.size() != 4 || tail.size() > 3) qFatal("Bad item cells");
    for (qsizetype i = 0; i < 4; ++i) *cells[i] = number(head.at(i).trimmed());
    for (qsizetype i = 0; i < tail.size(); ++i) *cells[4 + i] = number(tail.at(i).trimmed());
    item.autocontinue = match.captured(5).isEmpty();
    return item;
}
// 선 글 "seq 명령 f틀 [p1, p2, p3, p4] x, y, z"(current·autocontinue는 따로)예요.
inline MissionWire wireText(const QString& text, std::uint8_t current = 0, std::uint8_t autocontinue = 1)
{
    static const QRegularExpression form(QStringLiteral("^(\\d+) (\\d+) f(\\d+) \\[([^\\]]*)\\] (-?\\d+), (-?\\d+), (\\S+)$"));
    const auto match = form.match(text.trimmed());
    if (!match.hasMatch()) qFatal("Bad wire text");
    MissionWire wire;
    wire.seq = std::uint16_t(match.captured(1).toInt());
    wire.command = std::uint16_t(match.captured(2).toInt());
    wire.frame = std::uint8_t(match.captured(3).toInt());
    const QStringList params = match.captured(4).split(',');
    if (params.size() != 4) qFatal("Bad wire params");
    wire.param1 = float(number(params.at(0).trimmed()));
    wire.param2 = float(number(params.at(1).trimmed()));
    wire.param3 = float(number(params.at(2).trimmed()));
    wire.param4 = float(number(params.at(3).trimmed()));
    wire.x = std::int32_t(match.captured(5).toLongLong());
    wire.y = std::int32_t(match.captured(6).toLongLong());
    wire.z = float(number(match.captured(7)));
    wire.current = current;
    wire.autocontinue = autocontinue;
    return wire;
}
inline Wires wiresText(const QString& text)
{
    Wires wires;
    for (const QString& part : text.split('/', Qt::SkipEmptyParts)) wires << wireText(part);
    return wires;
}
// plan(항목들): 항목마다 id 1, 2, …, 자기 자리, places는 param5·6(자리를 알면 known), H = {35.1587, 129.1604, 3}이에요.
inline MissionPlan planOf(const QList<Item>& items)
{
    MissionPlan plan;
    for (qsizetype i = 0; i < items.size(); ++i) {
        MissionEntry entry;
        entry.id = int(i) + 1;
        entry.item = items.at(i);
        plan.entries << entry;
        RowPlace place;
        place.known = knownPlace(items.at(i).param5, items.at(i).param6);
        place.latDeg = items.at(i).param5;
        place.lonDeg = items.at(i).param6;
        plan.places << place;
    }
    plan.home = kHome;
    return plan;
}
// "자동(i, 위도, 경도)": 그 줄은 자기 자리가 아니고 places[i]는 앱이 정한 자리예요.
inline void setAutomatic(MissionPlan& plan, qsizetype index, double lat, double lon)
{
    plan.entries[index].ownPlace = false;
    RowPlace& place = plan.places[index];
    place.known = knownPlace(lat, lon);
    place.latDeg = lat;
    place.lonDeg = lon;
    place.automatic = true;
}
// 목록 A(§7.8): 4번 줄의 점프는 2번 줄로, 1번 줄은 자동(35.1587, 129.1604)이에요. 4번 줄의 param1 7은 쓰이지 않는 수예요.
inline MissionPlan listA()
{
    MissionPlan plan = planOf({itemText("22 f3 [0, 0, 0, nan] nan, nan, 30"),
                               itemText("16 f0 [5, 0, 0, nan] 35.1591658, 129.1611946, 60"), itemText("178 f2 [1, 5, -1, 0]"),
                               itemText("177 f2 [7, 1, 0, 0]"), itemText("20 f2 [0, 0, 0, 0]")});
    plan.entries[3].jumpTarget = plan.entries[1].id;
    setAutomatic(plan, 0, 35.1587, 129.1604);
    return plan;
}
// W-AP: ArduCopter 4.7.2가 목록 A를 되돌린 값이에요.
inline Wires wiresAp()
{
    return wiresText(QStringLiteral(
        "0 16 f0 [0, 0, 0, 0] 351586999, 1291603999, 3.09 / 1 22 f3 [0, 0, 0, 0] 351587000, 1291604000, 30 / "
        "2 16 f0 [5, 0, 0, 0] 351591658, 1291611946, 60 / 3 178 f0 [1, 5, -1, 0] 0, 0, 0 / 4 177 f0 [2, 1, 0, 0] 0, 0, 0 / "
        "5 20 f0 [0, 0, 0, 0] 0, 0, 0"));
}
// W-PX: PX4가 목록 A를 되돌린 값이에요(읽음).
inline Wires wiresPx()
{
    return wiresText(QStringLiteral(
        "0 22 f3 [0, 0, 0, nan] 351587000, 1291604000, 30 / 1 16 f0 [5, 0, 0, nan] 351591658, 1291611946, 60 / "
        "2 178 f2 [1, 5, -1, 0] 0, 0, 0 / 3 177 f2 [1, 1, 0, 0] 0, 0, 0 / 4 20 f2 [0, 0, 0, 0] 0, 0, 0"));
}
inline QString wireDescribe(const MissionWire& wire)
{
    return QStringLiteral("%1 %2 f%3 c%4 a%5 [%6, %7, %8, %9] %10, %11, %12").arg(wire.seq).arg(wire.command).arg(wire.frame)
        .arg(wire.current).arg(wire.autocontinue).arg(wire.param1).arg(wire.param2).arg(wire.param3).arg(wire.param4)
        .arg(wire.x).arg(wire.y).arg(double(wire.z), 0, 'g', 9);
}
// 선 항목을 견줘요: 정수는 정확히, z는 ±1e-3, param1~4는 ±1e-6, NaN끼리 같음이에요.
inline bool sameWire(const MissionWire& a, const MissionWire& b)
{
    return a.seq == b.seq && a.command == b.command && a.frame == b.frame && a.current == b.current && a.autocontinue == b.autocontinue
        && same(a.param1, b.param1, 1e-6) && same(a.param2, b.param2, 1e-6) && same(a.param3, b.param3, 1e-6)
        && same(a.param4, b.param4, 1e-6) && a.x == b.x && a.y == b.y && same(a.z, b.z, 1e-3);
}
inline bool sameWires(const Wires& a, const Wires& b)
{
    if (a.size() != b.size()) return false;
    for (qsizetype i = 0; i < a.size(); ++i)
        if (!sameWire(a.at(i), b.at(i))) return false;
    return true;
}
inline QString wiresDescribe(const Wires& wires)
{
    QStringList parts;
    for (const MissionWire& wire : wires) parts << wireDescribe(wire);
    return parts.join(QStringLiteral(" / "));
}
// 푼 항목을 견줘요: 위도·경도 ±5e-9, z ±1e-3, 그 밖의 수 ±1e-6, NaN은 isnan이에요.
inline bool sameDecoded(const Item& a, const Item& b)
{
    return a.command == b.command && a.frame == b.frame && a.autocontinue == b.autocontinue && same(a.param1, b.param1, 1e-6)
        && same(a.param2, b.param2, 1e-6) && same(a.param3, b.param3, 1e-6) && same(a.param4, b.param4, 1e-6)
        && same(a.param5, b.param5, 5e-9) && same(a.param6, b.param6, 5e-9) && same(a.param7, b.param7, 1e-3);
}
