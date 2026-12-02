// [0.7.0 7.6.9 T6] specs/features/0.7.0-mission-code.md
#include "test_T4_mission_rows.h"
#include "DraftHistory.h"
#include "MissionEdits.h"
using kgc::mission::DraftHistory;
using kgc::mission::MissionDraft;
using kgc::mission::MissionKind;
using kgc::mission::MissionReadBack;
namespace {
const PlanPlace kPlanned{35.2, 129.2, 1};
const MissionKind kApMc{kAp, kMc}, kApFw{kAp, kFw}, kPx4Fw{kPx4, kFw};
// 줄 id만 적은 줄이에요(16 틀 3, 고도 meters, 기체에서 왔는지 fromVehicle).
MissionEntry row(int id, double meters = 0, bool fromVehicle = false)
{
    MissionEntry entry;
    entry.id = id;
    entry.item = {16, 3, 0, 0, 0, 0, 35.16, 129.16, meters};
    entry.fromVehicle = fromVehicle;
    return entry;
}
// "11 12(70v) 13(6)" → 줄들: 괄호는 고도, v는 기체에서 온 줄이에요.
Entries rowsOf(const QString& text)
{
    static const QRegularExpression token(QStringLiteral("^(\\d+)(?:\\(([0-9.]+)(v?)\\))?$"));
    Entries entries;
    for (const QString& word : text.split(' ', Qt::SkipEmptyParts)) {
        const auto match = token.match(word);
        entries << row(match.captured(1).toInt(), match.captured(2).toDouble(), !match.captured(3).isEmpty());
    }
    return entries;
}
QString text(const Entries& entries)
{
    QStringList words;
    for (const MissionEntry& entry : entries) {
        QString word = QString::number(entry.id);
        if (entry.item.param7 != 0 || entry.fromVehicle)
            word += QStringLiteral("(%1%2)").arg(entry.item.param7).arg(entry.fromVehicle ? "v" : "");
        words << word;
    }
    return words.join(' ');
}
MissionDraft draftOf(int document, const QString& rows, int saved = 0)
{
    MissionDraft draft;
    draft.document.id = document;
    draft.document.savedEntries = rowsOf(QStringList(saved, QStringLiteral("1")).join(' '));
    draft.entries = rowsOf(rows);
    draft.kind = kApMc;
    return draft;
}
// 초안과 기록을 표의 칸 차례(문서, 파일, 저장한 줄 수, 줄, H, 종류, canUndo, canRedo)로 적어요.
QString state(int document, const QString& file, int saved, const QString& rows, const QString& home, MissionKind kind, bool undo, bool redo)
{
    return QStringLiteral("doc %1 '%2' saved %3 [%4] H %5 kind %6/%7 undo %8 redo %9")
        .arg(document).arg(file).arg(saved).arg(rows, home).arg(int(kind.autopilot)).arg(int(kind.vehicleClass)).arg(int(undo)).arg(int(redo));
}
// K 표의 한 줄: 걸음 step 뒤의 초안 전체와 canUndo·canRedo가 표와 같은지 봐요(H는 위도 네 자리, 모르면 "-").
void expect(const char* step, const MissionDraft& now, const DraftHistory& h, int document, const QString& file, int saved,
            const QString& rows, const QString& home, MissionKind kind, bool canUndo, bool canRedo)
{
    const QString planned = now.plannedHome.known() ? QString::number(now.plannedHome.latDeg, 'f', 4) : QStringLiteral("-");
    const QString got = state(now.document.id, now.document.filePath, int(now.document.savedEntries.size()), text(now.entries),
                              planned, now.kind, h.canUndo(), h.canRedo());
    QCOMPARE(QStringLiteral("%1: %2").arg(QLatin1String(step), got),
             QStringLiteral("%1: %2").arg(QLatin1String(step), state(document, file, saved, rows, home, kind, canUndo, canRedo)));
}
MissionReadBack readBack(int id, double sent, double stored)
{
    return {id, row(id, sent).item, row(id, stored).item};
}
// 표의 "H 35.2000"과 "H 모름"이에요.
const QString kH = QStringLiteral("35.2000"), kNoH = QStringLiteral("-");
}
class MissionHistoryTest : public QObject {
    Q_OBJECT
private slots:
    /** T6: 되돌리기 차례 K1~K16 — 같은 문서는 파일 이름과 저장 상태를 남기고 다른 문서로는 건너 되돌려요(§7.6.9). */
    void test_T6_draft_history_documents()
    {
        DraftHistory& h = history_;
        MissionDraft& now = now_;
        now = draftOf(1, "");
        expect("K1", now, h, 1, "", 0, "", kNoH, kApMc, false, false);
        QVERIFY(!h.undo(now) && !h.redo(now));
        h.push(now); now.entries = rowsOf("11");
        expect("K2", now, h, 1, "", 0, "11", kNoH, kApMc, true, false);
        h.push(now); now.entries = rowsOf("11 12");
        expect("K3", now, h, 1, "", 0, "11 12", kNoH, kApMc, true, false);
        now.document.filePath = "a.plan"; now.document.savedEntries = now.entries;
        expect("K4", now, h, 1, "a.plan", 2, "11 12", kNoH, kApMc, true, false);
        now = *h.undo(now); expect("K5", now, h, 1, "a.plan", 2, "11", kNoH, kApMc, true, true);
        now = *h.undo(now); expect("K6", now, h, 1, "a.plan", 2, "", kNoH, kApMc, false, true);
        now = *h.redo(now); expect("K7", now, h, 1, "a.plan", 2, "11", kNoH, kApMc, true, true);
        now = *h.redo(now); expect("K8", now, h, 1, "a.plan", 2, "11 12", kNoH, kApMc, true, false);
        QVERIFY(!h.redo(now));
        h.push(now); now = draftOf(2, "21", 1);
        expect("K9", now, h, 2, "", 1, "21", kNoH, kApMc, true, false);
        h.push(now); now.entries = rowsOf("21 22");
        expect("K10", now, h, 2, "", 1, "21 22", kNoH, kApMc, true, false);
        now = *h.undo(now); expect("K11", now, h, 2, "", 1, "21", kNoH, kApMc, true, true);
        now = *h.undo(now); expect("K12", now, h, 1, "a.plan", 2, "11 12", kNoH, kApMc, true, true);
        now = *h.undo(now); expect("K13", now, h, 1, "a.plan", 2, "11", kNoH, kApMc, true, true);
        now = *h.redo(now); expect("K14", now, h, 1, "a.plan", 2, "11 12", kNoH, kApMc, true, true);
        now = *h.redo(now); expect("K15", now, h, 2, "", 1, "21", kNoH, kApMc, true, true);
        now = *h.undo(now); expect("K16", now, h, 1, "a.plan", 2, "11 12", kNoH, kApMc, true, true);
    }
    /** T6: 되돌리기 차례 K17~K34 — rebase한 계획 홈·종류와 amend한 되읽은 값이 그 단계들에 남아요(§7.6.9). */
    void test_T6_draft_history_rebase()
    {
        DraftHistory& h = history_;
        MissionDraft& now = now_;
        now.plannedHome = kPlanned; h.rebase(1, kPlanned, std::nullopt);
        expect("K17", now, h, 1, "a.plan", 2, "11 12", kH, kApMc, true, true);
        now = *h.undo(now); expect("K18", now, h, 1, "a.plan", 2, "11", kH, kApMc, true, true);
        now = *h.undo(now); expect("K19", now, h, 1, "a.plan", 2, "", kH, kApMc, false, true);
        now = *h.redo(now); now = *h.redo(now); expect("K20", now, h, 1, "a.plan", 2, "11 12", kH, kApMc, true, true);
        now = *h.redo(now); expect("K21", now, h, 2, "", 1, "21", kNoH, kApMc, true, true);
        now.kind = kPx4Fw; h.rebase(2, std::nullopt, kPx4Fw);
        expect("K22", now, h, 2, "", 1, "21", kNoH, kPx4Fw, true, true);
        now = *h.redo(now); expect("K23", now, h, 2, "", 1, "21 22", kNoH, kPx4Fw, true, false);
        now = *h.undo(now); now = *h.undo(now); expect("K24", now, h, 1, "a.plan", 2, "11 12", kH, kApMc, true, true);
        h.push(now); now.entries = rowsOf("11 12 13");
        expect("K25", now, h, 1, "a.plan", 2, "11 12 13", kH, kApMc, true, false);
        QVERIFY(!h.redo(now));
        h.push(now); now.entries = rowsOf("11 12(5) 13");
        expect("K26", now, h, 1, "a.plan", 2, "11 12(5) 13", kH, kApMc, true, false);
        kgc::mission::amendEntries(now.entries, {readBack(12, 0, 70)}); h.amend({readBack(12, 0, 70)});
        expect("K27", now, h, 1, "a.plan", 2, "11 12(5) 13", kH, kApMc, true, false);
        now = *h.undo(now); expect("K28", now, h, 1, "a.plan", 2, "11 12(70v) 13", kH, kApMc, true, true);
        now = *h.undo(now); expect("K29", now, h, 1, "a.plan", 2, "11 12(70v)", kH, kApMc, true, true);
        h.amend({readBack(12, 5, 50)});
        expect("K30", now, h, 1, "a.plan", 2, "11 12(70v)", kH, kApMc, true, true);
        now = *h.redo(now); expect("K31", now, h, 1, "a.plan", 2, "11 12(70v) 13", kH, kApMc, true, true);
        now = *h.redo(now); expect("K32", now, h, 1, "a.plan", 2, "11 12(50v) 13", kH, kApMc, true, false);
        h.amend({readBack(12, 0, 80)}); now = *h.undo(now);
        expect("K33", now, h, 1, "a.plan", 2, "11 12(70v) 13", kH, kApMc, true, true);
        now = *h.redo(now); expect("K34", now, h, 1, "a.plan", 2, "11 12(50v) 13", kH, kApMc, true, false);
    }
    /** T6: 되돌리기 차례 K35~K50 — 줄을 바꾸는 rebase는 그 문서의 단계마다 그 단계의 종류와 함께 불려요(§7.6.9). */
    void test_T6_draft_history_changes()
    {
        DraftHistory& h = history_;
        MissionDraft& now = now_;
        h.push(now); now = draftOf(3, "31"); now.plannedHome = kPlanned;
        expect("K35", now, h, 3, "", 0, "31", kH, kApMc, true, false);
        h.push(now); now.entries = rowsOf("31 32");
        expect("K36", now, h, 3, "", 0, "31 32", kH, kApMc, true, false);
        const auto lastTo = [](double meters) {
            return [meters](Entries& entries, const MissionKind&) { if (!entries.isEmpty()) entries.last().item.param7 = meters; };
        };
        h.rebase(3, lastTo(9)); expect("K37", now, h, 3, "", 0, "31 32", kH, kApMc, true, false);
        now = *h.undo(now); expect("K38", now, h, 3, "", 0, "31(9)", kH, kApMc, true, true);
        now = *h.undo(now); expect("K39", now, h, 1, "a.plan", 2, "11 12(50v) 13", kH, kApMc, true, true);
        now = *h.undo(now); expect("K40", now, h, 1, "a.plan", 2, "11 12(70v) 13", kH, kApMc, true, true);
        h.rebase(1, lastTo(6)); expect("K41", now, h, 1, "a.plan", 2, "11 12(70v) 13", kH, kApMc, true, true);
        now = *h.redo(now); expect("K42", now, h, 1, "a.plan", 2, "11 12(50v) 13(6)", kH, kApMc, true, true);
        now = *h.redo(now); expect("K43", now, h, 3, "", 0, "31(9)", kH, kApMc, true, true);
        for (int i = 0; i < 3; ++i) now = *h.undo(now);
        expect("K44", now, h, 1, "a.plan", 2, "11 12(6v)", kH, kApMc, true, true);
        h.push(now); now.kind = kApFw;
        expect("K45", now, h, 1, "a.plan", 2, "11 12(6v)", kH, kApFw, true, false);
        h.push(now); now.entries = rowsOf("11 12(6v) 14");
        expect("K46", now, h, 1, "a.plan", 2, "11 12(6v) 14", kH, kApFw, true, false);
        h.rebase(1, [](Entries& entries, const MissionKind& kind) {
            if (kind.vehicleClass != kMc && !entries.isEmpty()) entries.last().item.param7 = 4;
        });
        expect("K47", now, h, 1, "a.plan", 2, "11 12(6v) 14", kH, kApFw, true, false);
        now = *h.undo(now); expect("K48", now, h, 1, "a.plan", 2, "11 12(4v)", kH, kApFw, true, true);
        now = *h.undo(now); expect("K49", now, h, 1, "a.plan", 2, "11 12(6v)", kH, kApMc, true, true);
        now = *h.redo(now); expect("K50", now, h, 1, "a.plan", 2, "11 12(4v)", kH, kApFw, true, true);
    }
    /** T6: 되돌리기는 100단계까지이고 가장 오래된 단계부터 버려요(§7.6.9 한계). */
    void test_T6_undo_limit()
    {
        DraftHistory h;
        for (int id = 1; id <= 101; ++id) h.push(draftOf(1, QString::number(id)));
        MissionDraft now = draftOf(1, "102");
        int undone = 0;
        while (const auto draft = h.undo(now)) {
            now = *draft;
            ++undone;
        }
        QCOMPARE(undone, 100);
        QCOMPARE(text(now.entries), QStringLiteral("2"));
        int redone = 0;
        while (const auto draft = h.redo(now)) {
            now = *draft;
            ++redone;
        }
        QCOMPARE(redone, 100);
        QCOMPARE(text(now.entries), QStringLiteral("102"));
    }
private:
    // 되돌리기 차례 K는 슬롯 셋이 차례로 이어 써요(QtTest는 선언 차례로 슬롯을 불러요).
    DraftHistory history_;
    MissionDraft now_;
};
QTEST_GUILESS_MAIN(MissionHistoryTest)
#include "test_T6_mission_edits_history.moc"
