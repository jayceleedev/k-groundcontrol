// [0.7.0 5.4 T8] specs/features/0.7.0-mission-code.md
// [0.7.0 7.8.6 7.8.7 T8] specs/features/0.7.0-mission-code.md
#include "test_T8_mission_codec.h"
namespace {
// 7.8.6의 항목 하나짜리 줄이에요. flags: "auto 위도 경도"(앱이 정한 자리), "fv"(초안 줄이 기체에서 온 것)예요.
struct SameCase {
    const char* name; std::uint8_t autopilot; VehicleClass vehicleClass; const char* draft; const char* flags; const char* vehicle;
    bool normal; bool afterUpload;
};
#define N16 " 35.1591658, 129.1611946, 50"
const SameCase kSingles[] = {
    {"M10", kAp, kMc, "16 f3 [5.7, 0, 0, nan]" N16, "", "16 f3 [5, 0, 0, nan]" N16, true, true},
    {"M11", kAp, kUnknown, "16 f3 [5.7, 0, 0, nan]" N16, "", "16 f3 [5, 0, 0, nan]" N16, false, true},
    {"M12", kGeneric, kMc, "16 f3 [5.7, 0, 0, nan]" N16, "", "16 f3 [5, 0, 0, nan]" N16, false, true},
    {"M13", kAp, kMc, "16 f3 [70000, 0, 0, nan]" N16, "", "16 f3 [4464, 0, 0, nan]" N16, false, true},
    {"M14", kAp, kMc, "16 f3 [0, 0, 0, nan] 35.1591658, 129.1611946, 50.004", "", "16 f3 [0, 0, 0, nan]" N16, true, true},
    {"M15", kAp, kMc, "16 f3 [0, 0, 0, nan] 35.1591658, 129.1611946, 50.01", "", "16 f3 [0, 0, 0, nan]" N16, false, false},
    {"M16", kPx4, kMc, "16 f3 [0, 0, 0, nan] 35.1591658, 129.1611946, 50.004", "", "16 f3 [0, 0, 0, nan]" N16, false, false},
    {"M17", kAp, kMc, "16 f3 [0, 0, 0, nan]" N16, "", "16 f3 [0, 0, 0, nan] 35.1591659, 129.1611946, 50", false, false},
    {"M18", kAp, kMc, "16 f3 [0, 0, 0, nan] 35.15916584, 129.1611946, 50", "", "16 f3 [0, 0, 0, nan]" N16, true, true},
    {"M19", kPx4, kMc, "16 f6 [0, 0, 0, nan]" N16, "", "16 f3 [0, 0, 0, nan]" N16, true, true},
    {"M20", kAp, kMc, "16 f3 [0, 0, 0, nan]" N16, "", "16 f0 [0, 0, 0, nan]" N16, false, false},
    {"M21", kAp, kMc, "16 f3 [0, 0, 0, nan]" N16, "", "16 f3 [0, 0, 0, 0]" N16, true, true},
    {"M22", kPx4, kMc, "16 f3 [0, 0, 0, nan]" N16, "", "16 f3 [0, 0, 0, 0]" N16, false, false},
    {"M23", kPx4, kMc, "16 f3 [0, 0, 0, nan]" N16, "", "16 f3 [0, 0, 0, nan]" N16, true, true},
    {"M24", kPx4, kMc, "16 f3 [0, 0, 0, -90]" N16, "", "16 f3 [0, 0, 0, 270]" N16, true, true},
    {"M25", kAp, kMc, "20 f3 [1, 0, 0, 0] 0, 0, 30", "", "20 f0 [0, 0, 0, 0] 0, 0, 0", true, true},
    {"M26", kPx4, kMc, "16 f3 [0, 0, 0, nan]" N16 " ac0", "", "16 f3 [0, 0, 0, nan]" N16, false, false},
    {"M27", kAp, kMc, "16 f3 [0, 0, 0, nan]" N16 " ac0", "", "16 f3 [0, 0, 0, nan]" N16, true, true},
    {"M28", kAp, kMc, "22 f3 [0, 0, 0, nan] 35.16, 129.17, 30", "", "22 f3 [0, 0, 0, nan] 35.1587, 129.1604, 30", true, true},
    {"M29", kPx4, kMc, "22 f3 [0, 0, 0, nan] 35.16, 129.17, 30", "", "22 f3 [0, 0, 0, nan] 35.1587, 129.1604, 30", false, false},
    {"M30", kPx4, kMc, "22 f3 [0, 0, 0, nan] nan, nan, 30", "auto 35.1587890 129.1604", "22 f3 [0, 0, 0, nan] 35.1587, 129.1604, 30",
     true, true},
    {"M31", kPx4, kMc, "22 f3 [0, 0, 0, nan] nan, nan, 30", "auto 35.1587910 129.1604", "22 f3 [0, 0, 0, nan] 35.1587, 129.1604, 30",
     false, false},
    {"M32", kPx4, kMc, "22 f3 [0, 0, 0, nan] nan, nan, 30", "auto 35.1587 129.1604", "22 f3 [0, 0, 0, nan] 0, 0, 30", false, false},
    {"M33", kAp, kMc, "21 f3 [0, 0, 0, nan] nan, nan, 0", "auto 35.1587890 129.1604", "21 f3 [0, 0, 0, 0] 35.1587, 129.1604, 0",
     true, true},
    {"M34", kAp, kMc, "21 f3 [0, 0, 0, nan] nan, nan, 0", "auto 35.1587910 129.1604", "21 f3 [0, 0, 0, 0] 35.1587, 129.1604, 0",
     false, false},
    {"M38", kAp, kMc, "183 f2 [9, 1500.5, 0, 0]", "", "183 f2 [9, 1500, 0, 0]", false, true},
    {"M39", kAp, kMc, "183 f2 [9, 1500.5, 0, 0]", "fv", "183 f2 [9, 1500, 0, 0]", false, false},
    {"M40", kAp, kMc, "183 f2 [9, 1500, 0, 0]", "fv", "183 f2 [9, 1500, 0, 0]", true, true},
    {"M41", kAp, kMc, "183 f2 [9, 1500.5, 0, 0]", "", "184 f2 [9, 1500, 0, 0]", false, false},
    {"M42", kAp, kMc, "82 f3 [1.5, 0, 0, 0]" N16, "", "82 f3 [1, 0, 0, 0] 35.1591658, 129.1611946, 49", false, true},
    {"M43", kAp, kMc, "82 f3 [1.5, 0, 0, 0]" N16, "", "82 f3 [1, 0, 0, 0] 35.1591658, 129.1611947, 50", false, false},
    {"M44", kAp, kMc, "178 f2 [1, 5.333, -1, 1]", "", "178 f2 [1, 5.333, -1, 0]", true, true},
    {"M45", kPx4, kMc, "22 f3 [0, 0, 0, nan] nan, nan, 30", "auto 35.1587 129.1604 fv", "22 f3 [0, 0, 0, nan] nan, nan, 30", true, true},
    {"M46", kPx4, kMc, "22 f3 [0, 0, 0, nan] nan, nan, 30", "auto 35.1587 129.1604", "22 f3 [0, 0, 0, nan] nan, nan, 30", false, false},
    {"M47", kGeneric, kMc, "22 f3 [0, 0, 0, nan] 0, 0, 30", "auto 35.1587 129.1604 fv", "22 f3 [0, 0, 0, nan] 0, 0, 30", true, true},
    {"M48", kPx4, kMc, "21 f3 [0, 0, 0, nan] nan, nan, 0", "auto 35.1587 129.1604 fv", "21 f3 [0, 0, 0, nan] nan, nan, 0", true, true},
    {"M49", kPx4, kMc, "22 f3 [0, 0, 0, nan] 35.1587, 129.1604, 30", "auto 35.1587910 129.1604 fv",
     "22 f3 [0, 0, 0, nan] 35.1587, 129.1604, 30", false, false},
    {"M50", kPx4, kFw, "22 f3 [0, 0, 0, nan] 35.158745, 129.1604, 30", "fv", "22 f3 [0, 0, 0, nan] 35.158745, 129.1604, 30", true, true},
    {"M51", kPx4, kFw, "22 f3 [0, 0, 0, nan] 35.158745, 129.1604, 30", "auto 35.1613980 129.1604 fv",
     "22 f3 [0, 0, 0, nan] 35.158745, 129.1604, 30", false, false},
    // 표에 없는 규칙: S9의 ≤ 10 m 경계(distanceMeters가 10.0), 앱의 자동 자리를 그대로 잼(CODE §4.5·§4.13 4와 같은 잣대)
    {"S9-10m", kPx4, kMc, "22 f3 [0, 0, 0, nan] nan, nan, 30", "auto 35.158787246925399 129.16042667900001",
     "22 f3 [0, 0, 0, nan] 35.1587, 129.1604, 30", true, true},
    // 표에 없는 규칙: S9는 정수로 바꾸지 않고 잼(PM 판정, MAIN 6.1-47)
    // 그대로 재면 10.000883 m라 달라요(1e-7° 정수로 재면 9.996 m라 같다고 나와요).
    {"S9-raw", kPx4, kMc, "22 f3 [0, 0, 0, nan] nan, nan, 30", "auto 35.15878994 129.1604",
     "22 f3 [0, 0, 0, nan] 35.1587, 129.1604, 30", false, false},
    // 표에 없는 규칙: 보낸 뒤 확인에서 되읽는 줄(Q1)이어도 Ignored 이륙은 x·y를 견주지 않아요(§5.4 S10과 S8).
    {"S10-S8", kAp, kUnknown, "22 f3 [0, 0, 0, nan] 35.16, 129.17, 30", "", "22 f3 [0, 0, 0, nan] 35.1587, 129.1604, 30", true, true},
    // 표에 없는 규칙: param1~4·7은 float32로 같으면 같아요(double로는 달라도)(§5.4 S6).
    {"S6-float", kGeneric, kMc, "178 f2 [1.1, 5.1, -1.1, 0.1] 0, 0, 2.1", "",
     "178 f2 [1.100000023841858, 5.099999904632568, -1.100000023841858, 0.10000000149011612] 0, 0, 2.0999999046325684", true, true},
};
#undef N16
MissionPlan singleDraft(const SameCase& c)
{
    MissionPlan plan = planOf({itemText(QString::fromLatin1(c.draft))});
    const QStringList flags = QString::fromLatin1(c.flags).split(' ', Qt::SkipEmptyParts);
    for (qsizetype i = 0; i < flags.size(); ++i) {
        if (flags.at(i) == QLatin1String("fv")) plan.entries[0].fromVehicle = true;
        if (flags.at(i) == QLatin1String("auto")) setAutomatic(plan, 0, number(flags.at(i + 1)), number(flags.at(i + 2)));
    }
    return plan;
}
QList<MissionEntry> vehicleOf(const Item& item)
{
    MissionEntry entry;
    entry.id = 1;
    entry.item = item;
    entry.fromVehicle = true;
    return {entry};
}
QList<MissionEntry> decodedAp(qsizetype seq = -1, float param1 = 0)
{
    Wires wires = wiresAp();
    if (seq >= 0) wires[seq].param1 = param1;
    return decodeMission(rulesFor(kAp), wires).entries;
}
// 목록 A를 줄 고치는 함수로 바꿔요.
MissionPlan changedA(void (*change)(MissionPlan&))
{
    MissionPlan plan = listA();
    change(plan);
    return plan;
}
struct ListCase {
    const char* name; std::uint8_t autopilot; VehicleClass vehicleClass; MissionPlan (*draft)(); QList<MissionEntry> (*vehicle)();
    bool normal; bool afterUpload;
};
const ListCase kLists[] = {
    {"M1", kAp, kMc, listA, [] { return decodedAp(); }, true, true},
    {"M2", kAp, kFw, listA, [] { return decodedAp(2, 0); }, true, true},
    {"M3", kAp, kMc, listA, [] { return decodedAp(2, 0); }, false, false},
    {"M4", kPx4, kMc, listA, [] { return decodeMission(rulesFor(kPx4), wiresPx()).entries; }, true, true},
    {"M5", kAp, kMc, [] { return planOf({}); }, [] { return QList<MissionEntry>{}; }, true, true},
    {"M6", kAp, kMc, [] { return planOf({}); }, [] { return decodedAp(); }, false, false},
    {"M7", kAp, kMc, [] { return changedA([](MissionPlan& p) { p.entries.removeLast(); p.places.removeLast(); }); },
     [] { return decodedAp(); }, false, false},
    {"M8", kAp, kMc, [] { return changedA([](MissionPlan& p) {
         p.entries[4].item = itemText(QStringLiteral("21 f3 [0, 0, 0, nan] 35.159, 129.161, 0"));
         p.places[4].known = false;
     }); }, [] { return decodedAp(); }, false, false},
    {"M9", kAp, kMc, [] { return changedA([](MissionPlan& p) { p.entries[2].locked = true; }); }, [] { return decodedAp(); }, false, false},
    {"M35", kAp, kMc, [] { return changedA([](MissionPlan& p) { p.entries[3].jumpTarget = p.entries[0].id; }); },
     [] { return decodedAp(); }, false, false},
    {"M36", kAp, kMc, [] { return changedA([](MissionPlan& p) { p.entries[3].jumpTarget = 0; }); }, [] { return decodedAp(); }, false, false},
    {"M37", kAp, kMc, [] { return changedA([](MissionPlan& p) { p.entries[3].jumpTarget = 0; }); }, [] { return decodedAp(4, 9); },
     true, true},
    // 표에 없는 규칙: 초안이 기체 목록보다 길어도 줄 수가 달라 같지 않아요(§5.4 S1).
    {"S1-longer", kAp, kMc, listA, [] { QList<MissionEntry> list = decodedAp(); list.removeLast(); return list; }, false, false},
};
struct ReadBackCase { const char* name; std::uint8_t autopilot; VehicleClass vehicleClass; const char* item; bool fromVehicle; bool want; };
// 7.8.7: 항목이 비었으면 목록 A, "-"면 빈 목록이에요.
const ReadBackCase kReadBacks[] = {
    {"B1", kAp, kMc, "", false, false},
    {"B2", kPx4, kMc, "", false, false},
    {"B3", kGeneric, kMc, "", false, true},
    {"B4", kAp, kUnknown, "", false, true},
    {"B5", kAp, kMc, "183 f2 [9, 1500, 0, 0]", false, true},
    {"B6", kAp, kMc, "183 f2 [9, 1500, 0, 0]", true, false},
    {"B7", kAp, kMc, "16 f3 [70000, 0, 0, nan] 35.1591658, 129.1611946, 50", false, true},
    {"B8", kAp, kFw, "16 f3 [70000, 0, 0, nan] 35.1591658, 129.1611946, 50", false, false},
    {"B9", kPx4, kMc, "183 f2 [9, 1500, 0, 0]", false, false},
    {"B10", kPx4, kMc, "21 f3 [0, 0, 0, nan] 35.1591658, 129.1611946, 0", false, false},
    {"B11", kPx4, kMc, "21 f3 [5, 0, 0, nan] 35.1591658, 129.1611946, 0", false, true},
    {"B12", kGeneric, kMc, "-", false, false},
};
}
class MissionCodecSameTest : public QObject {
    Q_OBJECT
private slots:
    void test_T8_same_rows_data() { addRows(kSingles); }
    /** T8: 같음은 기체가 저장할 값으로 맞춰 견주고, 앱이 정한 자리는 10 m 안이면 같으며, 보낸 뒤 확인은 되읽을 줄의 명령과 자리만 봐요(S2~S10, §7.8.6). */
    void test_T8_same_rows()
    {
        QFETCH(int, index);
        const SameCase& c = kSingles[index];
        const MissionPlan draft = singleDraft(c);
        const auto vehicle = vehicleOf(itemText(QString::fromLatin1(c.vehicle)));
        const MissionRules& rules = rulesFor(c.autopilot);
        QCOMPARE(sameMission(rules, c.vehicleClass, draft, vehicle), c.normal);
        QCOMPARE(sameMission(rules, c.vehicleClass, draft, vehicle, true), c.afterUpload);
    }
    void test_T8_same_lists_data() { addRows(kLists); }
    /** T8: 목록 A와 기체가 되돌린 목록 — 줄 수, 명령, 패턴, ArduPilot 이륙 자리, 점프 대상의 줄 번호로 견줘요(S1 S2 S4 S8 S9 S11, §7.8.6). */
    void test_T8_same_lists()
    {
        QFETCH(int, index);
        const ListCase& c = kLists[index];
        const MissionPlan draft = c.draft();
        const auto vehicle = c.vehicle();
        const MissionRules& rules = rulesFor(c.autopilot);
        QCOMPARE(sameMission(rules, c.vehicleClass, draft, vehicle), c.normal);
        QCOMPARE(sameMission(rules, c.vehicleClass, draft, vehicle, true), c.afterUpload);
    }
    void test_T8_read_back_data() { addRows(kReadBacks); }
    /** T8: 기체에서 온 것이 아닌 줄 가운데 같음 비교용 값이 없는 줄이 있으면 보낸 뒤 한 번 되읽어요(Q1, §7.8.7). */
    void test_T8_read_back()
    {
        QFETCH(int, index);
        const ReadBackCase& c = kReadBacks[index];
        const QString text = QString::fromLatin1(c.item);
        MissionPlan plan = text.isEmpty() ? listA() : text == QLatin1String("-") ? planOf({}) : planOf({itemText(text)});
        for (MissionEntry& entry : plan.entries) entry.fromVehicle = c.fromVehicle;
        QCOMPARE(needsReadBack(rulesFor(c.autopilot), c.vehicleClass, plan.entries), c.want);
    }
};
QTEST_GUILESS_MAIN(MissionCodecSameTest)
#include "test_T8_mission_codec_same.moc"
