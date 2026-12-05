// [0.7.0 6.1-52] specs/features/0.7.0-mission.md
// [0.7.0 7.6.6 7.6.7 T6] specs/features/0.7.0-mission-code.md
#include "test_T4_mission_rows.h"
#include "MissionEdits.h"
#include "MissionRows.h"
using kgc::mission::MissionReadBack;
using kgc::mission::MissionWarning;
using kgc::mission::RowWarning;
using kgc::mission::amendEntries;
using kgc::mission::indexOfId;
using kgc::mission::jumpMissing;
using kgc::mission::missionRows;
using kgc::mission::removeEntry;
using kgc::mission::rowWarning;
using kgc::mission::sameEntries;
namespace {
struct WarningCase {
    const char* name; std::uint8_t autopilot; VehicleClass vehicleClass; std::optional<double> landing; const char* rows;
    MissionWarning warning; int row;
};
using W = MissionWarning;
const WarningCase kWarnings[] = {
    {"W1", kPx4, kFw, std::nullopt, "-", W::None, 0},
    {"W2", kAp, kMc, std::nullopt, "22 C 177", W::Pattern, 2},
    {"W3", kAp, kMc, std::nullopt, "22 16 177 20", W::JumpTarget, 3},
    {"W4", kAp, kMc, std::nullopt, "22 16 177>2 20", W::None, 0},
    {"W5", kAp, kFw, std::nullopt, "22p0 16 20", W::WrongKind, 1},
    {"W6", kAp, kFw, std::nullopt, "22pnan 16 20", W::WrongKind, 1},
    {"W7", kAp, kFw, std::nullopt, "22p15 16 20", W::None, 0},
    {"W8", kAp, kMc, std::nullopt, "84 16 20", W::WrongKind, 1},
    {"W9", kAp, kMc, std::nullopt, "22 16 85", W::WrongKind, 3},
    {"W10", kAp, kOther, std::nullopt, "22 16 20", W::WrongKind, 1},
    {"W11", kAp, kOther, std::nullopt, "16 20", W::None, 0},
    {"W12", kAp, kMc, std::nullopt, "16 16", W::NoTakeoff, 0},
    {"W13", kPx4, kMc, std::nullopt, "16 16", W::None, 0},
    {"W14", kAp, kMc, std::nullopt, "178 22 16", W::None, 0},
    {"W15", kPx4, kFw, std::nullopt, "22p15 16", W::NoLanding, 0},
    {"W16", kPx4, kFw, 0, "22p15 16", W::None, 0},
    {"W17", kPx4, kFw, 2, "22p15 16", W::NoLanding, 0},
    {"W18", kPx4, kFw, 4, "16", W::None, 0},
    {"W19", kPx4, kFw, 5, "22p15 16", W::NoLanding, 0},
    {"W20", kPx4, kFw, std::nullopt, "22p15 16 21", W::None, 0},
    {"W21", kPx4, kFw, std::nullopt, "22p15 21 16", W::None, 0},
    {"W22", kPx4, kFw, std::nullopt, "22p15 16 20", W::WrongKind, 3},
    {"W23", kPx4, kVt, std::nullopt, "84 16 20", W::WrongKind, 3},
    {"W24", kAp, kMc, std::nullopt, "177 16", W::JumpTarget, 1},
    {"W25", kAp, kFw, std::nullopt, "178 84 16 20", W::NoTakeoff, 0},
    {"W26", kAp, kFw, std::nullopt, "178 22p15 16 20", W::None, 0},
    {"W27", kAp, kMc, std::nullopt, "178 84 16 20", W::None, 0},
    {"W28", kAp, kVt, std::nullopt, "178 22 16 85", W::None, 0},
    {"W29", kAp, kFw, std::nullopt, "84 16 20", W::WrongKind, 1},
    {"W30", kAp, kFw, std::nullopt, "93 84 16 20", W::NoTakeoff, 0},
    {"W31", kPx4, kFw, std::nullopt, "22p0 16 21", W::None, 0},
    {"W32", kPx4, kFw, std::nullopt, "22pnan 16 21", W::None, 0},
    // 표에 없는 경계(§4.7 규칙): 패턴이 점프보다 먼저, 점프가 종류보다 먼저예요.
    {"4.7 pattern before jump", kAp, kMc, std::nullopt, "177 C", W::Pattern, 2},
    {"4.7 jump before kind", kAp, kMc, std::nullopt, "84 177 20", W::JumpTarget, 2},
};
MissionEntry pattern(const QJsonObject& json)
{
    MissionEntry entry = entryOf("C");
    entry.json = json;
    return entry;
}
}
class MissionChecksTest : public QObject {
    Q_OBJECT
private slots:
    void test_T6_row_warning_data() { addRows(kWarnings); }
    /** T6: 경고는 패턴 → 점프 대상 → 다른 종류 → 지상 시작 이륙 → 착륙 차례로 먼저 맞는 하나예요(§7.6.6). */
    void test_T6_row_warning()
    {
        QFETCH(int, index);
        const WarningCase& c = kWarnings[index];
        const MissionRules& rules = rulesFor(c.autopilot);
        const Entries entries = entriesOf(c.rows);
        const RowWarning got = rowWarning(entries, missionRows(entries, rules.takeoffCommand(c.vehicleClass)), rules, c.vehicleClass, c.landing);
        QCOMPARE(int(got.warning), int(c.warning));
        QCOMPARE(got.row, c.row);
    }
    /** T6: 같은 미션은 줄 수·항목의 모든 칸(NaN끼리 같음)·패턴과 그 json·점프 대상의 줄 자리로 보고 id·자리 표시·json은 보지 않아요(§7.6.7). */
    void test_T6_same_entries()
    {
        QVERIFY(sameEntries({}, {}));
        QVERIFY(sameEntries(entriesOf("16"), entriesOf("16")));
        QVERIFY(sameEntries(entriesOf("16"), entriesOf("16a")));
        Entries nanA = entriesOf("16"), nanB = entriesOf("16");
        nanA[0].item.param4 = kNaN;
        nanB[0].item.param4 = kNaN;
        QVERIFY(sameEntries(nanA, nanB));
        QVERIFY(sameEntries(entriesOf("16 177>1"), entriesOf("16 177>1")));
        Entries json = entriesOf("16");
        json[0].json = QJsonObject{{"note", 1}};
        QVERIFY(sameEntries(json, entriesOf("16")));
        QVERIFY(sameEntries(entriesOf("16v"), entriesOf("16")));
        const QJsonObject first{{"type", "ComplexItem"}, {"n", 1}}, second{{"type", "ComplexItem"}, {"n", 2}};
        QVERIFY(sameEntries({pattern(first), pattern(second)}, {pattern(first), pattern(second)}));
        Entries zero = entriesOf("16");
        zero[0].item.param4 = 0;
        QVERIFY(!sameEntries(nanA, zero));
        QVERIFY(!sameEntries(entriesOf("16:50"), entriesOf("16:50.0000001")));
        QVERIFY(!sameEntries(entriesOf("16"), entriesOf("16 16")));
        QVERIFY(!sameEntries(entriesOf("16 16 177>1"), entriesOf("16 16 177>2")));
        QVERIFY(!sameEntries(entriesOf("16 177>1"), entriesOf("16 177")));
        QVERIFY(!sameEntries({pattern(first), pattern(second)}, {pattern(second), pattern(first)}));
        Entries stop = entriesOf("16");
        stop[0].item.autocontinue = false;
        QVERIFY(!sameEntries(stop, entriesOf("16")));
        const Entries ab = entriesOf("16 16");
        QCOMPARE(indexOfId(ab, ab.at(1).id), 1);
        QCOMPARE(indexOfId(ab, 0), -1);
        QCOMPARE(indexOfId(ab, -1), -1);
    }
    /** T6: 되읽은 값은 보낸 그대로인 줄에만 쓰고 그 줄을 기체에서 온 줄로 해요(§7.6.7 amendEntries). */
    void test_T6_amend_entries()
    {
        const Entries start = entriesOf("16 183q7");
        Item stored = start.at(1).item;
        stored.param2 = 70;
        const MissionReadBack row{start.at(1).id, start.at(1).item, stored};
        Entries entries = start;
        QVERIFY(amendEntries(entries, {row}));
        QCOMPARE(entries.at(1).item.param2, 70.0);
        QVERIFY(entries.at(1).fromVehicle);
        QVERIFY(sameRows({entries.at(0)}, {start.at(0)}) && !entries.at(0).fromVehicle);
        Entries edited = start;
        edited[1].item.param2 = 8;
        QVERIFY(!amendEntries(edited, {row}));
        QCOMPARE(edited.at(1).item.param2, 8.0);
        entries = start;
        QVERIFY(!amendEntries(entries, {{kMissingId, start.at(1).item, stored}}));
        Entries nan = start;
        nan[1].item.param3 = kNaN;
        Item sentNan = nan.at(1).item;
        QVERIFY(amendEntries(nan, {{nan.at(1).id, sentNan, stored}}));
        entries = start;
        QVERIFY(amendEntries(entries, {{kMissingId, start.at(1).item, stored}, row}));
        QCOMPARE(entries.at(1).item.param2, 70.0);
        QVERIFY(!entries.at(0).fromVehicle);
        QVERIFY(!amendEntries(entries, {}));
    }
    /** T6: 점프 대상이 없어진 177만(패턴은 아님) jumpMissing이고, 대상을 지우면 그 줄도 그렇게 돼요(§7.6.7). */
    void test_T6_jump_missing()
    {
        Entries entries = entriesOf("16 177>1 177 177>99 C 16");
        entries[4].item.command = 177;
        entries[5].jumpTarget = kMissingId;
        QList<bool> got;
        for (int index = -1; index <= 6; ++index) got << jumpMissing(entries, index);
        QCOMPARE(got, QList<bool>({false, false, false, true, true, false, false, false}));
        QVERIFY(removeEntry(entries, 0));
        got.clear();
        for (int index = 0; index < entries.size(); ++index) got << jumpMissing(entries, index);
        QCOMPARE(got, QList<bool>({true, true, true, false, false}));
        QVERIFY(!jumpMissing({}, 0));
    }
};
QTEST_GUILESS_MAIN(MissionChecksTest)
#include "test_T6_mission_edits_checks.moc"
