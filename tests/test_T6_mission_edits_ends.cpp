// [0.7.0 7.6.5 T6] specs/features/0.7.0-mission-code.md
#include "test_T4_mission_rows.h"
#include "MissionEdits.h"
#include "MissionRows.h"
using kgc::mission::adaptEntries;
using kgc::mission::missionRows;
using kgc::mission::setEndCommand;
namespace {
// a16·b16 = 16@35.16,129.16:50, Q = (35.17, 129.17), H = (35.1587, 129.1604)이에요.
struct EndCase { const char* name; VehicleClass vehicleClass; const char* before; int command; bool homeKnown; bool result; const char* after; };
const EndCase kEnds[] = {
    {"N1", kFw, "16@35.16,129.16:50 20", 21, true, true, "16@35.16,129.16:50 21@35.1587,129.1604:0"},
    {"N2", kFw, "16@35.16,129.16:50 20", 21, false, true, "16@35.16,129.16:50 21a:0"},
    {"N3", kMc, "16@35.16,129.16:50 20", 21, true, true, "16@35.16,129.16:50 21a:0"},
    {"N4", kVt, "16@35.16,129.16:50", 85, true, true, "16@35.16,129.16:50 85@35.1587,129.1604:0"},
    {"N5", kVt, "16@35.16,129.16:50 21@35.17,129.17:5.5", 85, true, true, "16@35.16,129.16:50 85@35.17,129.17:5.5"},
    {"N6", kFw, "16@35.16,129.16:50 85@35.17,129.17:0", 21, true, true, "16@35.16,129.16:50 21@35.17,129.17:0"},
    {"N7", kFw, "16@35.16,129.16:50 21@35.17,129.17:0", 20, true, true, "16@35.16,129.16:50 20"},
    {"N8", kFw, "16@35.16,129.16:50 21a:0", 21, true, true, "16@35.16,129.16:50 21@35.1587,129.1604:0"},
    {"N9", kMc, "16@35.16,129.16:50 21a:0", 21, true, false, "16@35.16,129.16:50 21a:0"},
    {"N10", kFw, "16@35.16,129.16:50 21@35.17,129.17:0", 21, true, false, "16@35.16,129.16:50 21@35.17,129.17:0"},
    {"N11", kFw, "16@35.16,129.16:50 21a:0", 21, false, false, "16@35.16,129.16:50 21a:0"},
    {"N12", kVt, "16@35.16,129.16:50 21a:0", 85, true, true, "16@35.16,129.16:50 85@35.1587,129.1604:0"},
    {"N13", kVt, "16@35.16,129.16:50 21f0@35.17,129.17:12", 85, true, true, "16@35.16,129.16:50 85f0@35.17,129.17:12"},
    {"N14", kFw, "16@35.16,129.16:50 20", 20, true, false, "16@35.16,129.16:50 20"},
    {"N15", kOther, "-", 20, false, true, "20"},
    {"N16", kOther, "-", 0, false, false, "-"},
};
struct AdaptCase { const char* name; std::uint8_t autopilot; VehicleClass vehicleClass; const char* before; bool homeKnown; const char* after; };
const AdaptCase kAdapts[] = {
    {"D1", kAp, kFw, "22a:50p0 16@35.16,129.16:50 20", true, "22a:50p15 16@35.16,129.16:50 20"},
    {"D2", kAp, kVt, "22a:50p0 16@35.16,129.16:50 20", true, "84a:50p0 16@35.16,129.16:50 20"},
    {"D3", kPx4, kFw, "22a:50p0 16@35.16,129.16:50 20", true, "22a:50p15 16@35.16,129.16:50 21@35.1587,129.1604:0"},
    {"D4", kPx4, kFw, "22a:50p0 16@35.16,129.16:50 20", false, "22a:50p15 16@35.16,129.16:50 21a:0"},
    {"D5", kPx4, kVt, "22a:50p0 16@35.16,129.16:50 20", true, "84a:50p0 16@35.16,129.16:50 85@35.1587,129.1604:0"},
    {"D6", kAp, kOther, "22a:50p0 16@35.16,129.16:50 20", true, "16@35.16,129.16:50 20"},
    {"D7", kAp, kFw, "22a:50p0 16@35.16,129.16:50 21a:0", true, "22a:50p15 16@35.16,129.16:50 21@35.1587,129.1604:0"},
    {"D8", kAp, kFw, "22a:50p0 16@35.16,129.16:50 21a:0", false, "22a:50p15 16@35.16,129.16:50 21a:0"},
    {"D9", kPx4, kVt, "22a:50p0 16@35.16,129.16:50 21@35.17,129.17:5.5", true, "84a:50p0 16@35.16,129.16:50 85@35.17,129.17:5.5"},
    {"D10", kPx4, kMc, "22a:50p12 16@35.16,129.16:50 21@35.17,129.17:5.5", true, "22a:50p0 16@35.16,129.16:50 21@35.17,129.17:5.5"},
    {"D11", kPx4, kOther, "84a:50p0 16@35.16,129.16:50 85@35.17,129.17:0", true, "16@35.16,129.16:50 20"},
    {"D12", kAp, kUnknown, "22a:50p0 16@35.16,129.16:50 20", true, "16@35.16,129.16:50"},
    {"D13", kAp, kOther, "22a:50p0 177>1 16", true, "177 16"},
    {"D14", kAp, kFw, "22a:50p12 16@35.16,129.16:50 20", true, "22a:50p12 16@35.16,129.16:50 20"},
    {"D15", kAp, kVt, "22@35.2,129.2:50p0 16@35.16,129.16:50", true, "84@35.2,129.2:50p0 16@35.16,129.16:50"},
    {"D16", kAp, kFw, "16:50 22a:50p0 16@35.16,129.16:50", true, "16:50 22a:50p0 16@35.16,129.16:50"},
    {"D17", kAp, kMc, "84a:50p0 16@35.16,129.16:50 85@35.17,129.17:0", true, "22a:50p0 16@35.16,129.16:50 20"},
    {"D18", kAp, kFw, "-", true, "-"},
    {"D20", kAp, kFw, "22a:50p-3 16@35.16,129.16:50 20", true, "22a:50p15 16@35.16,129.16:50 20"},
    {"D21", kAp, kFw, "22a:50pnan 16@35.16,129.16:50 20", true, "22a:50p15 16@35.16,129.16:50 20"},
    {"D22", kAp, kFw, "22a:50pinf 16@35.16,129.16:50 20", true, "22a:50p15 16@35.16,129.16:50 20"},
    {"D23", kAp, kFw, "84a:50p12 16@35.16,129.16:50 85@35.17,129.17:0", true, "22a:50p12 16@35.16,129.16:50 20"},
    {"D24", kAp, kVt, "22a:50p12 16@35.16,129.16:50 20", true, "84a:50p0 16@35.16,129.16:50 20"},
};
// 남은 줄의 id는 앞 목록의 id를 차례대로 써야 해요(새로 생긴 끝 줄만 새 id).
bool keepsIds(const Entries& before, const Entries& after, bool newLast)
{
    qsizetype from = 0;
    for (qsizetype i = 0; i < after.size() - (newLast ? 1 : 0); ++i) {
        while (from < before.size() && before.at(from).id != after.at(i).id) ++from;
        if (from == before.size()) return false;
    }
    return true;
}
}
class MissionEndsTest : public QObject {
    Q_OBJECT
private slots:
    void test_T6_end_command_data() { addRows(kEnds); }
    /** T6: 끝 바꾸기·지우기·새로 두기와 끝 자리(멀티콥터 자동, 고정익·VTOL은 H), 21 ↔ 85의 점·고도·틀이 §7.6.5 N 표와 같아요. */
    void test_T6_end_command()
    {
        QFETCH(int, index);
        const EndCase& c = kEnds[index];
        Entries entries = entriesOf(c.before);
        const Entries before = entries;
        const auto rows = missionRows(entries, rulesFor(kAp).takeoffCommand(c.vehicleClass));
        const bool got = setEndCommand(entries, rows, std::uint16_t(c.command), c.vehicleClass, c.homeKnown ? kHome : PlanPlace{});
        QCOMPARE(got, c.result);
        QVERIFY2(sameRows(entries, entriesOf(c.after)), qPrintable(describe(entries)));
        QVERIFY(keepsIds(before, entries, entries.size() > before.size()));
        if (!got) QVERIFY(sameRows(entries, before));
    }
    /** T6: N17 — 바꾼 끝 줄은 id를 두고 기체에서 온 줄이 아니에요. */
    void test_T6_end_keeps_id()
    {
        Entries entries = entriesOf("16@35.16,129.16:50 20v");
        const int id = entries.last().id;
        QVERIFY(setEndCommand(entries, missionRows(entries, 22), 21, kFw, kHome));
        QCOMPARE(entries.last().id, id);
        QVERIFY(!entries.last().fromVehicle);
    }
    void test_T6_adapt_entries_data() { addRows(kAdapts); }
    /** T6: 종류를 고르면 이륙 명령·피치를 맞추고(없는 종류면 이륙 줄을 빼요) 내지 않는 끝은 기본 끝, 자동 착륙은 H에 자리를 가져요(§7.6.5 D 표). */
    void test_T6_adapt_entries()
    {
        QFETCH(int, index);
        const AdaptCase& c = kAdapts[index];
        Entries entries = entriesOf(c.before);
        const Entries before = entries;
        adaptEntries(entries, rulesFor(c.autopilot), c.vehicleClass, c.homeKnown ? kHome : PlanPlace{});
        QVERIFY2(sameRows(entries, entriesOf(c.after)), qPrintable(describe(entries)));
        QVERIFY(keepsIds(before, entries, false));
        for (const MissionEntry& entry : entries)
            if (entry.item.command == 177) QCOMPARE(entry.jumpTarget, 0);
    }
    /** T6: D19 — 맞춘 이륙 줄은 id를 두고 기체에서 온 줄이 아니게 돼요. */
    void test_T6_adapt_keeps_id()
    {
        Entries entries = entriesOf("22av:50p0 16@35.16,129.16:50 20");
        const int id = entries.first().id;
        adaptEntries(entries, rulesFor(kAp), kFw, kHome);
        QCOMPARE(entries.first().id, id);
        QVERIFY(!entries.first().fromVehicle);
        QCOMPARE(entries.first().item.param1, 15.0);
    }
};
QTEST_GUILESS_MAIN(MissionEndsTest)
#include "test_T6_mission_edits_ends.moc"
