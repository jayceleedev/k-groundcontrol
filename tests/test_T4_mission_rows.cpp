// [0.7.0 7.4 T4] specs/features/0.7.0-mission-code.md
#include "test_T4_mission_rows.h"
#include "MissionRows.h"
using kgc::mission::MissionRows;
using kgc::mission::altitudeEditable;
using kgc::mission::handleIndex;
using kgc::mission::inheritedAltitude;
using kgc::mission::insertIndex;
using kgc::mission::kBottomRow;
using kgc::mission::kHomeRow;
using kgc::mission::kNoRow;
using kgc::mission::kTopRow;
using kgc::mission::missionRows;
using kgc::mission::rowOfSeq;
using kgc::mission::seqOfRow;
namespace {
// 오른쪽 넷은 insertIndex(고른 것 없음 / kTopRow / kBottomRow / 줄 1부터 차례로)예요.
struct RowsCase {
    const char* name; const char* rows; int takeoff; const char* kinds; bool top; bool bottom; int lo; int hi;
    bool takeoffFirst; bool landing; int air; int none; int topRow; int bottomRow; QList<int> each;
};
const RowsCase kRows[] = {
    {"V1", "-", 22, "", true, true, 0, 0, false, false, 0, 0, 0, 0, {}},
    {"V2", "22 16 16 20", 22, "T W W E", false, false, 1, 3, true, false, 2, 3, 1, 3, {1, 2, 3, 3}},
    {"V3", "16 16", 22, "W W", true, true, 0, 2, false, false, 1, 2, 0, 2, {1, 2}},
    {"V4", "22 16 178 177 20", 22, "T W r r E", false, false, 1, 4, true, false, 2, 4, 1, 4, {1, 2, 3, 4, 4}},
    {"V5", "22 16 21 16 20", 22, "T W r W E", false, false, 1, 4, true, true, 2, 4, 1, 4, {1, 2, 3, 4, 4}},
    {"V6", "178 22 16 20", 22, "r r W E", false, false, 2, 3, true, false, 3, 3, 2, 3, {2, 2, 3, 3}},
    {"V7", "84 16 189 31 85", 22, "T W r r E", false, false, 1, 4, true, true, 2, 4, 1, 4, {1, 2, 3, 4, 4}},
    {"V8", "22 16 20 178", 22, "T W r r", false, true, 1, 4, true, false, 2, 4, 1, 4, {1, 2, 3, 4}},
    {"V9", "22", 22, "T", false, true, 1, 1, true, false, 0, 1, 1, 1, {1}},
    {"V10", "20", 22, "E", true, false, 0, 0, false, false, 1, 0, 0, 0, {0}},
    {"V11", "22 20", 22, "T E", false, false, 1, 1, true, false, 2, 1, 1, 1, {1, 1}},
    {"V12", "22 16 17", 22, "T W r", false, true, 1, 3, true, false, 2, 3, 1, 3, {1, 2, 3}},
    {"V13", "22 16 93 22 16 20", 22, "T W r r W E", false, false, 1, 5, true, false, 2, 5, 1, 5, {1, 2, 3, 4, 5, 5}},
    {"V14", "22 C", 22, "T L", false, true, 1, 2, true, false, 0, 2, 1, 2, {1, 2}},
    {"V15", "22 16f0 16 21z", 22, "T r W E", false, false, 1, 3, true, true, 2, 3, 1, 3, {1, 2, 3, 3}},
    {"V16", "93 22 16 16", 22, "r r W W", false, true, 2, 4, true, false, 3, 4, 2, 4, {2, 2, 3, 4}},
    {"V17", "22 16 16z 21 20", 22, "T W r r E", false, false, 1, 4, true, true, 2, 4, 1, 4, {1, 2, 3, 4, 4}},
    {"V18", "22 93 16 20", 22, "T r W E", false, false, 1, 3, true, false, 2, 3, 1, 3, {1, 2, 3, 3}},
    {"V19", "16 22 20", 22, "W r E", false, false, 0, 2, false, false, 1, 2, 0, 2, {1, 2, 2}},
    {"V20", "-", 0, "", false, true, 0, 0, false, false, 0, 0, 0, 0, {}},
    {"V21", "84 16 85", 22, "T W E", false, false, 1, 2, true, true, 2, 2, 1, 2, {1, 2, 2}},
    {"V22", "22 20 16n", 22, "T r r", false, true, 1, 3, true, false, 2, 3, 1, 3, {1, 2, 3}},
    {"V23", "C 16 C 20", 22, "L W L E", true, false, 0, 3, false, false, 2, 3, 0, 3, {1, 2, 3, 3}},
    {"V24", "16f10 16f6 16f2", 22, "r r r", true, true, 0, 3, false, false, 1, 3, 0, 3, {1, 2, 3}},
    {"V25", "20 22", 22, "r r", false, true, 0, 2, false, false, 1, 2, 0, 2, {1, 2}},
    {"V26", "178 20", 22, "r E", true, false, 0, 1, false, false, 2, 1, 0, 1, {1, 1}},
    {"V27", "16 85", 0, "W E", false, false, 0, 1, false, true, 1, 1, 0, 1, {1, 1}},
    {"V28", "22 16 115 16 21", 22, "T W r W E", false, false, 1, 4, true, true, 2, 4, 1, 4, {1, 2, 3, 4, 4}},
    {"V29", "22 42702 16 20", 22, "T r W E", false, false, 1, 3, true, false, 2, 3, 1, 3, {1, 2, 3, 3}},
    {"V30", "213 22 16", 22, "r r W", false, true, 0, 3, false, false, 1, 3, 0, 3, {1, 2, 3}},
    {"V31", "22 42703 178", 22, "T r r", false, true, 1, 3, true, false, 2, 3, 1, 3, {1, 2, 3}},
};
QString kindsText(const MissionRows& rows)
{
    QStringList words;
    for (const RowKind kind : rows.kinds) {
        switch (kind) {
        case RowKind::Takeoff: words << "T"; break;
        case RowKind::Waypoint: words << "W"; break;
        case RowKind::End: words << "E"; break;
        case RowKind::Other: words << "r"; break;
        case RowKind::Locked: words << "L"; break;
        }
    }
    return words.join(' ');
}
}
class MissionRowsTest : public QObject {
    Q_OBJECT
private slots:
    void test_T4_rows_data() { addRows(kRows); }
    /** T4: 줄 종류·lo·hi·가상 줄·첫 비행 줄의 이륙·착륙·공중 시작 줄과 넣을 자리가 §7.4.2 표와 같아요. */
    void test_T4_rows()
    {
        QFETCH(int, index);
        const RowsCase& c = kRows[index];
        const Entries entries = entriesOf(c.rows);
        const MissionRows rows = missionRows(entries, std::uint16_t(c.takeoff));
        QCOMPARE(kindsText(rows), QString::fromLatin1(c.kinds));
        QCOMPARE(rows.virtualTop, c.top);
        QCOMPARE(rows.virtualBottom, c.bottom);
        QCOMPARE(rows.lo, c.lo);
        QCOMPARE(rows.hi, c.hi);
        QCOMPARE(rows.startsWithTakeoff, c.takeoffFirst);
        QCOMPARE(rows.hasLanding, c.landing);
        QCOMPARE(rows.airStartRow, c.air);
        QCOMPARE(insertIndex(rows, kNoRow, -1), c.none);
        QCOMPARE(insertIndex(rows, kTopRow, -1), c.topRow);
        QCOMPARE(insertIndex(rows, kBottomRow, -1), c.bottomRow);
        QList<int> each;
        for (qsizetype i = 0; i < entries.size(); ++i) each << insertIndex(rows, entries.at(i).id, int(i));
        QCOMPARE(each, c.each);
    }
    /** T4 성질: 모든 목록과 모든 고름(191번)에서 넣은 N의 16은 Waypoint이고 이륙·끝·첫 비행 줄의 이륙이 그대로예요. */
    void test_T4_insert_keeps_ends()
    {
        int count = 0;
        for (const RowsCase& c : kRows) {
            const Entries entries = entriesOf(c.rows);
            const MissionRows rows = missionRows(entries, std::uint16_t(c.takeoff));
            QList<std::pair<int, int>> choices{{kNoRow, -1}, {kTopRow, -1}, {kBottomRow, -1}};
            for (qsizetype i = 0; i < entries.size(); ++i) choices.append({entries.at(i).id, int(i)});
            for (const auto& [id, at] : choices) {
                Entries changed = entries;
                const int index = insertIndex(rows, id, at);
                changed.insert(index, entryOf("16"));
                const MissionRows after = missionRows(changed, std::uint16_t(c.takeoff));
                QVERIFY2(after.kinds.at(index) == RowKind::Waypoint, c.name);
                if (rows.kinds.value(0, RowKind::Other) == RowKind::Takeoff) QVERIFY2(after.kinds.first() == RowKind::Takeoff, c.name);
                if (rows.kinds.value(entries.size() - 1, RowKind::Other) == RowKind::End) QVERIFY2(after.kinds.last() == RowKind::End, c.name);
                QCOMPARE(after.startsWithTakeoff, rows.startsWithTakeoff);
                ++count;
            }
        }
        QCOMPARE(count, 191);
    }
    /** T4: 가운데 손잡이 자리는 lo~hi로 잘리고, 없는 id와 H는 hi예요(§7.4.3). */
    void test_T4_handle_and_missing()
    {
        const MissionRows v2 = missionRows(entriesOf("22 16 16 20"), 22);
        const MissionRows v6 = missionRows(entriesOf("178 22 16 20"), 22);
        QList<int> two, six;
        for (int before = 0; before <= 4; ++before) {
            two << handleIndex(v2, before);
            six << handleIndex(v6, before);
        }
        QCOMPARE(two, QList<int>({1, 1, 2, 3, 3}));
        QCOMPARE(six, QList<int>({2, 2, 2, 3, 3}));
        QCOMPARE(insertIndex(v2, 999, -1), 3);
        QCOMPARE(insertIndex(v2, kHomeRow, -1), 3);
    }
    /** T4: 새 줄은 앞에서 가장 가까운, 틀 3이고 1~5000 m인 비행 줄의 고도를 물려받고 없으면 50 m예요(§7.4.4). */
    void test_T4_inherited_altitude()
    {
        const Entries rows = entriesOf("22:30 178 16:60 16f0:80 16:0.5 17:70 195f3:90 21:0 16n 16:5000 16:5000.1");
        QList<double> got;
        for (int index = 0; index <= 12; ++index) got << inheritedAltitude(rows, index);
        QCOMPARE(got, QList<double>({50, 30, 30, 60, 60, 60, 70, 70, 70, 70, 5000, 5000, 5000}));
        const Entries landing = entriesOf("178 21:0 16f0:80");
        for (int index = 0; index <= 3; ++index) QCOMPARE(inheritedAltitude(landing, index), 50.0);
        const Entries low = entriesOf("16:1 16:0.9");
        QCOMPARE(inheritedAltitude(low, 1), 1.0);
        QCOMPARE(inheritedAltitude(low, 2), 1.0);
        const Entries pattern = entriesOf("C 16:42");
        QCOMPARE(inheritedAltitude(pattern, 1), 50.0);
        QCOMPARE(inheritedAltitude(pattern, 2), 42.0);
    }
    /** T4: 줄 번호 ↔ seq(ArduPilot 같음, PX4 하나 차이)와 모름의 0, 고도 칸을 고칠 수 있는 줄이에요(§7.4.5). */
    void test_T4_numbers_and_altitude()
    {
        QCOMPARE(seqOfRow(true, 1), 1);
        QCOMPARE(seqOfRow(true, 6), 6);
        QCOMPARE(seqOfRow(false, 1), 0);
        QCOMPARE(seqOfRow(false, 6), 5);
        const QList<std::array<int, 4>> seqs{{1, 0, 6, 0}, {1, 3, 6, 3}, {1, 3, 8, 3}, {1, 4, 3, 4}, {1, 3, 0, 0}, {1, 3, 65535, 0},
                                             {1, 3, -1, 0}, {1, -1, 6, 0}, {0, 0, 6, 1}, {0, 5, 6, 6}, {0, 7, 6, 8}, {0, 0, 65535, 0},
                                             {0, 0, 0, 0}, {0, -1, 6, 0}};
        for (const auto& [home, seq, total, row] : seqs) QCOMPARE(rowOfSeq(home != 0, seq, total), row);
        const Entries rows = entriesOf("16 22 22f0 21 16f0 17 C");
        const QList<std::pair<RowKind, bool>> want{{RowKind::Waypoint, true}, {RowKind::Takeoff, true}, {RowKind::Takeoff, false},
                                                   {RowKind::End, false}, {RowKind::Other, false}, {RowKind::Other, false},
                                                   {RowKind::Locked, false}};
        for (qsizetype i = 0; i < rows.size(); ++i) QCOMPARE(altitudeEditable(rows.at(i), want.at(i).first), want.at(i).second);
    }
};
QTEST_GUILESS_MAIN(MissionRowsTest)
#include "test_T4_mission_rows.moc"
