// [0.7.0 7.12 T12] specs/features/0.7.0-mission-code.md
#include "test_T12_mission_overlay.h"
using kgc::mission::handleIndexAt;
using kgc::mission::markIndexAt;
using kgc::mission::overlayShapes;
namespace {
// 손으로 채우는 표식이에요: (id, x, y, 끌기, 자동, 상태), 기본은 끌기 참·자동 거짓·N·shown 참, selected는 상태가 S일 때 참.
struct Mark { int id; double x; double y; bool drag = true; bool automatic = false; MarkState state = MarkState::Normal; bool shown = true; };
OverlayMark markOf(const Mark& m)
{
    OverlayMark mark;
    mark.id = m.id;
    mark.at = mark.ground = QPointF(m.x, m.y);
    mark.draggable = m.drag;
    mark.automatic = m.automatic;
    mark.state = m.state;
    mark.selected = m.state == MarkState::Selected;
    mark.shown = m.shown;
    return mark;
}
constexpr auto S = MarkState::Selected;
constexpr auto C = MarkState::Current;
constexpr int H = kgc::mission::kHomeRow;
// 누름 판정 표의 한 줄이에요: 표식들, 점, 누르기와 끌기의 결과(반지름 22).
struct HitCase { const char* name; QList<Mark> marks; QPointF at; int press; int drag; bool selectedOverride = false; };
const HitCase kHits[] = {
    {"K1", {{1, 100, 100}, {2, 120, 100}}, {111, 100}, 1, 1},
    {"K2 edge", {{1, 100, 100}}, {122, 100}, 0, 0},
    {"K2 outside", {{1, 100, 100}}, {122.01, 100}, -1, -1},
    {"K3", {{1, 100, 100, false}}, {105, 100}, 0, -1},
    {"K4", {{1, 100, 100, false, true}, {H, 100, 100}}, {100, 100}, 0, 1},
    {"K5", {{H, 100, 100}}, {110, 100}, -1, 0},
    {"K6", {{1, 115, 100}, {H, 100, 100}}, {100, 100}, 0, 0},
    {"K7", {{4, 100, 100}, {5, 100, 100, true, true}}, {100, 100}, 0, 0},
    {"K8", {{1, 100, 100}, {2, 100, 100}}, {100, 100}, 1, 1},
    {"K9", {{1, 100, 100, true, false, S}, {2, 100, 100}}, {100, 100}, 0, 0},
    {"K10", {{1, 100.5, 100}, {2, 100, 100, false}}, {100, 100}, 0, 0},
    {"K11", {{1, 101.5, 100}, {2, 100, 100, false}}, {100, 100}, 1, 0},
    {"K12", {{1, 90, 100}, {2, 110, 100}}, {100, 100}, 1, 1},
    {"K13", {{1, 100, 100, true, false, MarkState::Normal, false}, {2, 110, 100}}, {100, 100}, 1, 1},
    {"K14", {{1, 100, 100}, {2, 100, 100, true, true, S}}, {100, 100}, 1, 1},
    {"K15", {{1, 100, 100}}, {200, 200}, -1, -1},
    {"K16", {{1, 100, 100, false, false, S}, {2, 100, 100}}, {100, 100}, 1, 1},
    {"K17", {{1, 100, 100, true, false, C}, {2, 100, 100}}, {100, 100}, 0, 0, true},
    {"K18", {{H, 100, 100}, {1, 100, 100, true, true}}, {100, 100}, 1, 1},
};
// O16·O17의 이륙(자리 1) 홈 색 고리만 보는 꼴이에요.
bool takeoffAtHome(const OverlayInput& input, int markIndex)
{
    return overlayShapes(input).marks.at(markIndex).atHome;
}
}
class MissionOverlayHitsTest : public QObject {
    Q_OBJECT
private slots:
    void test_T12_mark_index_data()
    {
        QTest::addColumn<int>("index");
        for (int i = 0; i < int(std::size(kHits)); ++i) QTest::newRow(kHits[i].name) << i;
    }
    /** T12 K1~K18: 누르기·끌기는 반지름 안의 가장 가까운 보이는 줄 표식, 1 px 안 겹침은 끌 수 있음·고름·자기 자리·뒤 차례, H는 끌기에서만이에요(N1~N4). */
    void test_T12_mark_index()
    {
        QFETCH(int, index);
        const HitCase& c = kHits[index];
        OverlayShapes shapes;
        for (const Mark& mark : c.marks) shapes.marks << markOf(mark);
        if (c.selectedOverride) shapes.marks[0].selected = true;
        QCOMPARE(markIndexAt(shapes, c.at, 22, false), c.press);
        QCOMPARE(markIndexAt(shapes, c.at, 22, true), c.drag);
    }
    /** T12 N5: 손잡이는 반지름 14 안의 가장 가까운 것이고 거리가 같으면 뒤의 것이에요. */
    void test_T12_handle_index()
    {
        OverlayShapes shapes;
        shapes.handles = {{21, {100, 100}}, {22, {120, 100}}, {23, {120, 100}}};
        QCOMPARE(handleIndexAt(shapes, {106, 100}, 14), 0);
        QCOMPARE(handleIndexAt(shapes, {100, 114}, 14), 0);
        QCOMPARE(handleIndexAt(shapes, {100, 114.01}, 14), -1);
        QCOMPARE(handleIndexAt(shapes, {120, 100}, 14), 2);
        QCOMPARE(handleIndexAt(shapes, {110, 100}, 14), 2);
    }
    /** T12 O16: H는 늘 맨 앞(고리 없음)이고, H에 있는 자동 이륙은 고르지 않았고 지금 항목이 아닐 때만 홈 색 고리예요(R1·R5b·R6). */
    void test_T12_o16_home_ring()
    {
        for (const int selectedId : {0, 11, 13}) {
            for (const int currentRow : {0, 1, 3}) {
                OverlayInput input = listL(0);
                input.editing = true;
                input.homeOwned = true;
                input.selectedId = selectedId;
                input.currentRow = currentRow;
                const OverlayShapes shapes = overlayShapes(input);
                QCOMPARE(shapes.marks.at(0).id, H);
                const bool ring = selectedId != 11 && currentRow != 1;
                QCOMPARE(flagsOf(shapes.marks, &OverlayMark::atHome), ring ? QStringLiteral("FTFFFF") : QStringLiteral("FFFFFF"));
            }
        }
    }
    /** T12 O17: 이륙이 자동이 아니거나 H와 수가 조금이라도 다르거나 H·자리를 모르거나 이륙 줄이 아니면 고리가 없어요(R5b). */
    void test_T12_o17_home_ring_off()
    {
        OverlayInput input = listL(0);
        input.places[0].automatic = false;
        QVERIFY(!takeoffAtHome(input, 0));
        input = listL(0);
        input.home.latDeg += 1e-7;
        QVERIFY(!takeoffAtHome(input, 0));
        input = listL(0);
        input.home.lonDeg += 1e-7;
        QVERIFY(!takeoffAtHome(input, 0));
        input = listL(0);
        input.home.latDeg = kNaN;
        QVERIFY(!takeoffAtHome(input, 0));
        input = listL(0);
        input.home = PlanPlace{};
        input.places[0] = RowPlace{};
        QVERIFY(!takeoffAtHome(input, 0));
        input = listL(0);
        input.rows.kinds[0] = RowKind::Waypoint;
        QVERIFY(!takeoffAtHome(input, 0));
        QVERIFY(takeoffAtHome(listL(0), 0));
    }
    /** T12 O18: 쿼드플레인 이륙은 프레임과 상관없이 고도 글이 있고, 그 밖에는 프레임 3의 이륙·웨이포인트만이에요(R4). */
    void test_T12_o18_altitude_label()
    {
        for (const bool relative : {true, false}) {
            for (const std::uint8_t frame : {std::uint8_t(0), std::uint8_t(3)}) {
                OverlayInput input = listL(0);
                input.entries[0].item.command = 84;
                input.entries[0].item.param7 = 520;
                input.entries[0].item.frame = frame;
                input.entries[2].item.frame = 0;
                input.rows.kinds[2] = RowKind::Other;
                input.relativeTakeoff = relative;
                const bool label = relative || frame == 3;
                QCOMPARE(altitudesOf(overlayShapes(input).marks), label ? QStringLiteral("520 50 nan 50.5 nan") : QStringLiteral("nan 50 nan 50.5 nan"));
            }
        }
    }
};
QTEST_GUILESS_MAIN(MissionOverlayHitsTest)
#include "test_T12_mission_overlay_hits.moc"
