// [0.7.0 7.6.2 7.6.3 7.6.4 T6] specs/features/0.7.0-mission-code.md
#include "test_T4_mission_rows.h"
#include "MissionEdits.h"
#include "MissionRows.h"
using kgc::mission::MissionRows;
using kgc::mission::MissionWarning;
using kgc::mission::RowWarning;
using kgc::mission::indexOfId;
using kgc::mission::inheritedAltitude;
using kgc::mission::insertIndex;
using kgc::mission::kNoRow;
using kgc::mission::missionRows;
using kgc::mission::moveEntry;
using kgc::mission::newEntries;
using kgc::mission::newItem;
using kgc::mission::removeEntry;
using kgc::mission::rowWarning;
using kgc::mission::setEndCommand;
using kgc::mission::setEntryAltitude;
namespace {
struct NewCase { const char* name; std::uint8_t autopilot; VehicleClass vehicleClass; bool homeKnown; const char* want; };
// "자동"은 ownPlace 거짓, 자리를 적은 줄은 자기 자리예요.
const NewCase kNews[] = {
    {"AP MC H known", kAp, kMc, true, "22a:50p0 20"},
    {"AP MC H unknown", kAp, kMc, false, "22a:50p0 20"},
    {"AP FW H known", kAp, kFw, true, "22a:50p15 20"},
    {"AP FW H unknown", kAp, kFw, false, "22a:50p15 20"},
    {"AP VT H known", kAp, kVt, true, "84a:50p0 85@35.1587,129.1604:0"},
    {"AP VT H unknown", kAp, kVt, false, "84a:50p0 85a:0"},
    {"AP O H known", kAp, kOther, true, "-"},
    {"AP O H unknown", kAp, kOther, false, "-"},
    {"AP U H known", kAp, kUnknown, true, "-"},
    {"AP U H unknown", kAp, kUnknown, false, "-"},
    {"PX4 MC H known", kPx4, kMc, true, "22a:50p0 20"},
    {"PX4 MC H unknown", kPx4, kMc, false, "22a:50p0 20"},
    {"PX4 FW H known", kPx4, kFw, true, "22a:50p15 21@35.1587,129.1604:0"},
    {"PX4 FW H unknown", kPx4, kFw, false, "22a:50p15 21a:0"},
    {"PX4 VT H known", kPx4, kVt, true, "84a:50p0 85@35.1587,129.1604:0"},
    {"PX4 VT H unknown", kPx4, kVt, false, "84a:50p0 85a:0"},
    {"PX4 O H known", kPx4, kOther, true, "-"},
    {"PX4 O H unknown", kPx4, kOther, false, "-"},
    {"PX4 U H known", kPx4, kUnknown, true, "-"},
    {"PX4 U H unknown", kPx4, kUnknown, false, "-"},
};
// 편집 차례 E의 목록: 글자마다 줄 id를 기억해 둬요.
class Steps {
public:
    Entries list;
    QHash<QChar, int> ids;
    MissionRows rows() const { return missionRows(list, 22); }
    int at(QChar letter) const { return indexOfId(list, ids.value(letter)); }
    // 고른 줄 뒤(없으면 끝 줄 앞)에 물려받은 고도의 새 점을 넣고 그 자리를 돌려줘요.
    int insert(QChar letter, int selectedId, double lat, double lon)
    {
        const int index = insertIndex(rows(), selectedId, indexOfId(list, selectedId));
        MissionEntry entry;
        entry.id = kgc::mission::nextMissionId();
        entry.item = newItem(16, kMc, inheritedAltitude(list, index));
        entry.item.param5 = lat;
        entry.item.param6 = lon;
        list.insert(index, entry);
        ids.insert(letter, entry.id);
        return index;
    }
    bool altitude(QChar letter, double meters) { return setEntryAltitude(list[at(letter)], rows().kinds.at(at(letter)), meters); }
    bool move(QChar letter, int by) { return moveEntry(list, rows(), at(letter), by); }
    // letters의 글자 차례와 tokens의 줄이 지금 목록과 같은지 봐요.
    bool is(const QString& letters, const QString& tokens) const
    {
        QList<int> want;
        for (const QChar letter : letters) want << ids.value(letter);
        QList<int> got;
        for (const MissionEntry& entry : list) got << entry.id;
        return got == want && sameRows(list, entriesOf(tokens));
    }
};
// 편집 차례 E의 줄 표기예요(a22, c50, d30.3, e30.3).
const QString kA = QStringLiteral("22a:50p0"), kC50 = QStringLiteral("16@35.16,129.16:50"),
              kD30 = QStringLiteral("16@35.161,129.162:30.3"), kE30 = QStringLiteral("16@35.1605,129.161:30.3");
}
class MissionEditsTest : public QObject {
    Q_OBJECT
private slots:
    /** T6: newItem은 명령마다 틀·일곱 값이 정해져 있고 고정익 22만 이륙 피치 15예요(§7.6.2). */
    void test_T6_new_item()
    {
        const auto check = [](std::uint16_t command, VehicleClass vehicleClass) {
            const Item item = newItem(command, vehicleClass, 37.5);
            const bool place = command != 20 && command != 178;
            const bool landing = command == 21 || command == 85;
            const double pitch = command == 22 && vehicleClass == kFw ? 15 : 0;
            const std::array<double, 7> want{pitch, 0, 0, place ? kNaN : 0, 0, 0, place && !landing ? 37.5 : 0};
            const std::array<double, 7> got{item.param1, item.param2, item.param3, item.param4, item.param5, item.param6, item.param7};
            QCOMPARE(item.command, command);
            QCOMPARE(int(item.frame), place ? 3 : 2);
            for (std::size_t i = 0; i < want.size(); ++i) QVERIFY2(same(got.at(i), want.at(i)), qPrintable(describe(item)));
            QVERIFY(item.autocontinue);
        };
        for (const VehicleClass vehicleClass : {kMc, kFw, kVt}) {
            for (const std::uint16_t command : {16, 22, 84, 21, 85, 20}) check(command, vehicleClass);
            // 표에 없는 경계(§4.7 "20과 그 밖"): 178도 20처럼 틀 2에 일곱 값 0이에요.
            check(178, vehicleClass);
        }
    }
    void test_T6_new_entries_data() { addRows(kNews); }
    /** T6: 새 미션은 자동 자리 이륙 50 m와 기본 끝이고, 고정익·VTOL 착륙은 H를 알 때 H에 자기 자리, 그 밖·모름은 빈 목록이에요(§7.6.2). */
    void test_T6_new_entries()
    {
        QFETCH(int, index);
        const NewCase& c = kNews[index];
        const Entries got = newEntries(rulesFor(c.autopilot), c.vehicleClass, c.homeKnown ? kHome : PlanPlace{});
        QVERIFY2(sameRows(got, entriesOf(c.want)), qPrintable(describe(got)));
        for (const MissionEntry& entry : got) {
            const Item made = newItem(entry.item.command, c.vehicleClass, entry.item.param7);
            QVERIFY(entry.id > 0 && !entry.fromVehicle && !entry.locked);
            QVERIFY(same(entry.item.param4, made.param4) && entry.item.param2 == 0 && entry.item.param3 == 0);
        }
        if (got.size() == 2) QVERIFY(got.at(0).id != got.at(1).id);
    }
    /** T6: 편집 차례 E1~E10 — 넣기(고른 줄 뒤, 물려받은 고도)와 고도 고치기(0.1 m, 범위, 같은 값, NaN, 끝 줄)예요(§7.6.3). */
    void test_T6_edit_sequence_insert()
    {
        Steps& s = steps_;
        s.list = newEntries(rulesFor(kAp), kMc, kHome);
        s.ids.insert('a', s.list.at(0).id);
        s.ids.insert('b', s.list.at(1).id);
        QVERIFY(s.is("ab", QStringLiteral("%1 20").arg(kA)));
        QCOMPARE(s.insert('c', kNoRow, 35.16, 129.16), 1);
        QVERIFY(s.is("acb", QStringLiteral("%1 %2 20").arg(kA, kC50)));
        QCOMPARE(s.insert('d', s.ids.value('c'), 35.161, 129.162), 2);
        QVERIFY(s.is("acdb", QStringLiteral("%1 %2 16@35.161,129.162:50 20").arg(kA, kC50)));
        QVERIFY(s.altitude('d', 30.26));
        const QString acdb = QStringLiteral("%1 %2 %3 20").arg(kA, kC50, kD30);
        QVERIFY(s.is("acdb", acdb));
        for (const double meters : {30.34, 0.94, 5000.06, kNaN}) {
            QVERIFY(!s.altitude('d', meters));
            QVERIFY(s.is("acdb", acdb));
        }
        QVERIFY(!s.altitude('b', 10));
        QVERIFY(s.is("acdb", acdb));
        QCOMPARE(s.insert('e', s.ids.value('d'), 35.1605, 129.161), 3);
        QVERIFY(s.is("acdeb", QStringLiteral("%1 %2 %3 %4 20").arg(kA, kC50, kD30, kE30)));
    }
    /** T6: 편집 차례 E11~E19 — 옮기기는 lo~hi − 1 안에서 한 칸만, 점프 줄도 옮겨져요(§7.6.3). */
    void test_T6_edit_sequence_move()
    {
        Steps& s = steps_;
        QVERIFY(s.move('e', -1));
        QVERIFY(s.is("acedb", QStringLiteral("%1 %2 %3 %4 20").arg(kA, kC50, kE30, kD30)));
        QVERIFY(s.move('e', -1));
        const QString aecdb = QStringLiteral("%1 %2 %3 %4 20").arg(kA, kE30, kC50, kD30);
        QVERIFY(s.is("aecdb", aecdb));
        const QList<std::pair<QChar, int>> refused{{'e', -1}, {'b', -1}, {'d', 1}, {'a', 1}, {'e', 2}, {'e', 0}};
        for (const auto& [letter, by] : refused) {
            QVERIFY(!s.move(letter, by));
            QVERIFY(s.is("aecdb", aecdb));
        }
        MissionEntry jump;
        jump.id = kgc::mission::nextMissionId();
        jump.item = newItem(177, kMc, 0);
        jump.item.param1 = 2;
        jump.item.param2 = 1;
        jump.jumpTarget = s.ids.value('c');
        s.list.insert(4, jump);
        s.ids.insert('f', jump.id);
        QVERIFY(s.is("aecdfb", QStringLiteral("%1 %2 %3 %4 177p2q1 20").arg(kA, kE30, kC50, kD30)));
        QVERIFY(s.move('f', -1));
        QVERIFY(s.is("aecfdb", QStringLiteral("%1 %2 %3 177p2q1 %4 20").arg(kA, kE30, kC50, kD30)));
    }
    /** T6: 편집 차례 E20~E24 — 지우기, 대상을 잃은 점프와 그 경고, 범위 밖 지우기예요(§7.6.3). */
    void test_T6_edit_sequence_remove()
    {
        Steps& s = steps_;
        QVERIFY(removeEntry(s.list, 4));
        QVERIFY(s.is("aecfb", QStringLiteral("%1 %2 %3 177p2q1 20").arg(kA, kE30, kC50)));
        QCOMPARE(s.list.at(s.at('f')).jumpTarget, s.ids.value('c'));
        QVERIFY(removeEntry(s.list, 2));
        QVERIFY(s.is("aefb", QStringLiteral("%1 %2 177p2q1 20").arg(kA, kE30)));
        QCOMPARE(s.list.at(s.at('f')).jumpTarget, 0);
        QCOMPARE(rowWarning(s.list, s.rows(), rulesFor(kAp), kMc, std::nullopt), (RowWarning{MissionWarning::JumpTarget, 3}));
        for (const int index : {9, -1}) {
            QVERIFY(!removeEntry(s.list, index));
            QVERIFY(s.is("aefb", QStringLiteral("%1 %2 177p2q1 20").arg(kA, kE30)));
        }
        QVERIFY(removeEntry(s.list, 2));
        QVERIFY(s.is("aeb", QStringLiteral("%1 %2 20").arg(kA, kE30)));
    }
    /** T6: 편집 차례 E25~E33 — 끝 바꾸기·지우기·새로 두기, 이륙을 지운 뒤의 줄 셈, 빈 목록까지예요(§7.6.3). */
    void test_T6_edit_sequence_end()
    {
        Steps& s = steps_;
        QVERIFY(setEndCommand(s.list, s.rows(), 21, kMc, kHome));
        QVERIFY(s.is("aeb", QStringLiteral("%1 %2 21a:0").arg(kA, kE30)));
        QVERIFY(!setEndCommand(s.list, s.rows(), 21, kMc, kHome));
        QVERIFY(s.is("aeb", QStringLiteral("%1 %2 21a:0").arg(kA, kE30)));
        QVERIFY(setEndCommand(s.list, s.rows(), 0, kMc, kHome));
        QVERIFY(s.is("ae", QStringLiteral("%1 %2").arg(kA, kE30)));
        QVERIFY(!setEndCommand(s.list, s.rows(), 0, kMc, kHome));
        QVERIFY(s.is("ae", QStringLiteral("%1 %2").arg(kA, kE30)));
        QVERIFY(setEndCommand(s.list, s.rows(), 20, kMc, kHome));
        s.ids.insert('g', s.list.last().id);
        QVERIFY(s.ids.value('g') != s.ids.value('b'));
        QVERIFY(s.is("aeg", QStringLiteral("%1 %2 20").arg(kA, kE30)));
        QVERIFY(removeEntry(s.list, 0));
        QVERIFY(s.is("eg", QStringLiteral("%1 20").arg(kE30)));
        const MissionRows rows = s.rows();
        QCOMPARE(rows.kinds, QList<RowKind>({RowKind::Waypoint, RowKind::End}));
        QVERIFY(rows.virtualTop && !rows.virtualBottom);
        QCOMPARE(rows.lo, 0);
        QCOMPARE(rows.hi, 1);
        QVERIFY(removeEntry(s.list, 0));
        QVERIFY(s.is("g", "20"));
        QVERIFY(removeEntry(s.list, 0));
        QVERIFY(s.list.isEmpty());
    }
    /** T6: 고도는 0.1 m로 맞춰 1~5000 m 안만 받고, 같은 값·NaN·고칠 수 없는 줄·틀 0은 거부하며 고치면 기체에서 온 줄이 아니에요(§7.6.4). */
    void test_T6_entry_altitude()
    {
        const QList<std::tuple<double, bool, double>> cases{{0.95, true, 1}, {0.94, false, 50}, {1, true, 1}, {5000, true, 5000},
                                                            {5000.04, true, 5000}, {5000.05, false, 50}};
        for (const auto& [meters, accepted, want] : cases) {
            MissionEntry entry = entryOf("16");
            QCOMPARE(setEntryAltitude(entry, RowKind::Waypoint, meters), accepted);
            QCOMPARE(entry.item.param7, want);
        }
        MissionEntry quarter = entryOf("16:30.25");
        QVERIFY(!setEntryAltitude(quarter, RowKind::Waypoint, 30.3));
        QVERIFY(setEntryAltitude(quarter, RowKind::Waypoint, 30.2));
        QCOMPARE(quarter.item.param7, 30.2);
        MissionEntry amsl = entryOf("22f0");
        QVERIFY(!setEntryAltitude(amsl, RowKind::Takeoff, 60));
        MissionEntry received = entryOf("22v");
        QVERIFY(setEntryAltitude(received, RowKind::Takeoff, 60));
        QCOMPARE(received.item.param7, 60.0);
        QVERIFY(!received.fromVehicle);
        MissionEntry unknown = entryOf("22n");
        QVERIFY(setEntryAltitude(unknown, RowKind::Takeoff, 60));
        QCOMPARE(unknown.item.param7, 60.0);
        MissionEntry other = entryOf("17");
        QVERIFY(!setEntryAltitude(other, RowKind::Other, 60));
        // 표에 없는 경계(§4.7 규칙): 무한대는 유한하지 않아 거부해요.
        MissionEntry infinite = entryOf("16");
        QVERIFY(!setEntryAltitude(infinite, RowKind::Waypoint, kInf));
    }
private:
    // 편집 차례 E는 슬롯 넷이 차례로 이어 써요(QtTest는 선언 차례로 슬롯을 불러요).
    Steps steps_;
};
QTEST_GUILESS_MAIN(MissionEditsTest)
#include "test_T6_mission_edits.moc"
