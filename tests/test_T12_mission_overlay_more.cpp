// [0.7.0 7.12 T12] specs/features/0.7.0-mission-code.md
#include "test_T12_mission_overlay.h"
using kgc::mission::overlayShapes;
namespace {
// O6의 웨이포인트 여섯(위도 35.1587, 높이 NaN)이에요. 구간은 27.9 · 28.1 · 59.9 · 60.1 · 0 px예요.
OverlayInput sixWaypoints()
{
    const double lons[] = {129.1558938889, 129.1561932234, 129.1564947037, 129.1571373610, 129.1577821640, 129.1577821640};
    OverlayInput input = baseInput(0);
    for (int i = 0; i < 6; ++i) {
        MissionEntry entry;
        entry.id = i + 1;
        entry.item.command = 16;
        entry.item.frame = 3;
        entry.item.param7 = 50;
        input.entries << entry;
        input.rows.kinds << RowKind::Waypoint;
        input.places << spot(35.1587, lons[i], kNaN, true, true, false);
    }
    return input;
}
}
class MissionOverlayMoreTest : public QObject {
    Q_OBJECT
private slots:
    /** T12 O6: 화살표는 화살표 크기의 네 배(28 px) 이상인 구간에만, 손잡이는 60 px보다 긴 구간에만 있어요(R11·R12). */
    void test_T12_o6_short_segments()
    {
        OverlayInput input = sixWaypoints();
        input.editing = true;
        const OverlayShapes shapes = overlayShapes(input);
        T12_POINTS(fieldOf(shapes.marks, &OverlayMark::at), QPointF(300, 500), QPointF(327.9, 500), QPointF(356, 500), QPointF(415.9, 500),
                   QPointF(476, 500), QPointF(476, 500));
        QCOMPARE(handleIds(shapes), (QList<int>{5}));
        T12_POINTS(handleAts(shapes), QPointF(445.95, 500));
        T12_PIECES(shapes.line, {QPointF(300, 500), QPointF(327.9, 500), QPointF(356, 500), QPointF(415.9, 500), QPointF(476, 500), QPointF(476, 500)});
        T12_PIECES(shapes.arrows, {QPointF(341.132, 507), QPointF(355.132, 500), QPointF(341.132, 493)},
                   {QPointF(392.128, 507), QPointF(406.128, 500), QPointF(392.128, 493)},
                   {QPointF(452.172, 507), QPointF(466.172, 500), QPointF(452.172, 493)});
    }
    /** T12 O7: 경로는 자리를 알고 경로에 드는 줄만 잇고(ROI·자리 없는 줄은 건너뜀), 고도 글은 프레임 3의 이륙·웨이포인트만이에요(R3·R4·R8). */
    void test_T12_o7_path_rows()
    {
        OverlayInput input = inputOf({{1, 178, 2, 0, RowKind::Other, RowPlace{}},
                                      {2, 16, 3, 50, RowKind::Waypoint, spot(35.1604542749, 129.1558938889, 50, true, true, false)},
                                      {3, 16, 3, 50, RowKind::Other, RowPlace{}},
                                      {4, 201, 3, 0, RowKind::Other, spot(35.1578228483, 129.1580396561, 0, false, false, false)},
                                      {5, 16, 3, 40, RowKind::Waypoint, spot(35.1604542749, 129.1601854233, 40, true, true, false)},
                                      {6, 16, 0, 120, RowKind::Other, spot(35.1604542749, 129.1623311905, 100, true, false, false)}},
                                     0);
        input.editing = true;
        const OverlayShapes shapes = overlayShapes(input);
        QCOMPARE(flagsOf(shapes.marks, &OverlayMark::shown), QStringLiteral("FTFTTT"));
        T12_POINTS(fieldOf(shapes.marks, &OverlayMark::at), QPointF(), QPointF(300, 300), QPointF(), QPointF(500, 600), QPointF(700, 300),
                   QPointF(900, 300));
        QCOMPARE(altitudesOf(shapes.marks), QStringLiteral("nan 50 nan nan 40 nan"));
        T12_PIECES(shapes.line, {QPointF(300, 300), QPointF(700, 300), QPointF(900, 300)});
        QCOMPARE(handleIds(shapes), (QList<int>{5, 6}));
        T12_POINTS(handleAts(shapes), QPointF(500, 300), QPointF(800, 300));
        T12_PIECES(shapes.arrows, {QPointF(581, 307), QPointF(595, 300), QPointF(581, 293)},
                   {QPointF(837, 307), QPointF(851, 300), QPointF(837, 293)});
    }
    /** T12 O8: 카메라 뒤의 점은 보이지 않고, 그 점으로 가는 선은 routePieces가 잘라 여백까지만 그려요(R2·R3·R7·R11·R12, 선 자르기). */
    void test_T12_o8_behind_camera()
    {
        OverlayInput input = inputOf({{1, 16, 3, 50, RowKind::Waypoint, spot(35.1587, 129.1604, 50, true, true, false)},
                                      {2, 16, 3, 50, RowKind::Waypoint, spot(35.1590, 129.1604, 50, true, true, false)},
                                      {3, 16, 3, 50, RowKind::Waypoint, spot(35.1400, 129.1604, 50, true, true, false)}},
                                     60, 19);
        input.editing = true;
        const OverlayShapes shapes = overlayShapes(input);
        T12_POINTS(fieldOf(shapes.marks, &OverlayMark::at), QPointF(720, 315.9684), QPointF(720, 255.5952), QPointF());
        T12_POINTS(fieldOf(shapes.marks, &OverlayMark::ground), QPointF(720, 500), QPointF(720, 434.3397), QPointF());
        QCOMPARE(flagsOf(shapes.marks, &OverlayMark::shown), QStringLiteral("TTF"));
        QCOMPARE(handleIds(shapes), (QList<int>{2}));
        T12_POINTS(handleAts(shapes), QPointF(720, 285.7818));
        T12_PIECES(shapes.poles, {QPointF(720, 500), QPointF(720, 315.9684)}, {QPointF(720, 434.3397), QPointF(720, 255.5952)});
        T12_PIECES(shapes.arrows, {QPointF(727, 279.4997), QPointF(720, 265.4997), QPointF(713, 279.4997)});
        T12_PIECES(shapes.line, {QPointF(720, 315.9684), QPointF(720, 255.5952), QPointF(720, 1064)});
    }
    /** T12 O9: 화면 밖으로 나가는 선은 여백에서 끊기고, 가운데가 여백 밖인 화살표는 없어요(R11·R12, 선 자르기). */
    void test_T12_o9_clipped_line()
    {
        OverlayInput input = inputOf({{1, 16, 3, 50, RowKind::Waypoint, spot(35.1587, 129.1604, 50, true, true, false)},
                                      {2, 16, 3, 50, RowKind::Waypoint, spot(35.1587, 129.1764932541, 50, true, true, false)},
                                      {3, 16, 3, 50, RowKind::Waypoint, spot(35.1560685167, 129.1764932541, 50, true, true, false)},
                                      {4, 16, 3, 50, RowKind::Waypoint, spot(35.1560685167, 129.1604, 50, true, true, false)}},
                                     0);
        input.editing = true;
        const OverlayShapes shapes = overlayShapes(input);
        T12_PIECES(shapes.line, {QPointF(720, 500), QPointF(1504, 500)}, {QPointF(1504, 800), QPointF(720, 800)});
        QCOMPARE(handleIds(shapes), (QList<int>{2, 3, 4}));
        T12_POINTS(handleAts(shapes), QPointF(1470, 500), QPointF(2220, 650), QPointF(1470, 800));
        T12_PIECES(shapes.arrows, {QPointF(1147, 793), QPointF(1133, 800), QPointF(1147, 807)});
    }
    /** T12 O10: 줄이 없으면 그릴 것이 없고, 편집기가 그리는 H만 있으면 표식은 H 하나예요(R6). */
    void test_T12_o10_empty()
    {
        OverlayInput input = baseInput(0);
        input.editing = true;
        input.home = PlanPlace{};
        OverlayShapes shapes = overlayShapes(input);
        QVERIFY(shapes.marks.isEmpty() && shapes.dots.isEmpty() && shapes.handles.isEmpty());
        QVERIFY(shapes.line.isEmpty() && shapes.flown.isEmpty() && shapes.toHome.isEmpty() && shapes.poles.isEmpty());
        QVERIFY(shapes.arrows.isEmpty() && shapes.vehicleLine.isEmpty());
        input = baseInput(0);
        input.editing = true;
        input.homeOwned = true;
        shapes = overlayShapes(input);
        QCOMPARE(fieldOf(shapes.marks, &OverlayMark::id), (QList<int>{kgc::mission::kHomeRow}));
        T12_POINTS(fieldOf(shapes.marks, &OverlayMark::at), P1);
        QVERIFY(shapes.line.isEmpty() && shapes.handles.isEmpty() && shapes.arrows.isEmpty());
    }
    /** T12 O11: 기체 목록이 다르면 지금 줄이 있어도 초안은 진행 표시를 하지 않고, 기체 자리가 없으면 점도 기체 선도 없어요(R5·R13). */
    void test_T12_o11_differs_without_places()
    {
        OverlayInput input = listL(0);
        input.editing = true;
        input.differs = true;
        input.currentRow = 2;
        const OverlayShapes shapes = overlayShapes(input);
        QCOMPARE(statesOf(shapes.marks), QStringLiteral("NNNNN"));
        QVERIFY(shapes.dots.isEmpty());
        T12_PIECES(shapes.vehicleLine);
        T12_PIECES(shapes.line, {P1, P2, P3, P4});
        T12_POINTS(handleAts(shapes), h12, h23, h34);
        T12_PIECES(shapes.toHome, {P4, P1});
        T12_PIECES(shapes.arrows, a12, a23, a34);
    }
    /** T12 O12·O13: H를 모르거나 마지막 줄이 RTL 끝 줄이 아니면 RTL 점선이 없어요(R10). */
    void test_T12_o12_o13_no_home_line()
    {
        OverlayInput input = listL(0);
        input.home = PlanPlace{kNaN, kNaN, kNaN};
        OverlayShapes shapes = overlayShapes(input);
        T12_PIECES(shapes.toHome);
        T12_PIECES(shapes.line, {P1, P2, P3, P4});
        T12_PIECES(shapes.arrows, a12, a23, a34);
        input = listL(0);
        input.entries.swapItemsAt(3, 4);
        input.places.swapItemsAt(3, 4);
        input.rows.kinds = {RowKind::Takeoff, RowKind::Waypoint, RowKind::Waypoint, RowKind::Other, RowKind::Waypoint};
        shapes = overlayShapes(input);
        QCOMPARE(flagsOf(shapes.marks, &OverlayMark::shown), QStringLiteral("TTTFT"));
        QVERIFY(samePoint(shapes.marks.at(4).at, P4));
        T12_PIECES(shapes.line, {P1, P2, P3, P4});
        T12_PIECES(shapes.toHome);
        T12_PIECES(shapes.arrows, a12, a23, a34);
    }
    /** T12 O14: 높이를 모르거나 기둥보다 낮은 줄은 땅 점에 그리고, 낮은 높이도 최소 길이 기둥이면 올라가요(R3·R7). */
    void test_T12_o14_low_heights()
    {
        OverlayInput input = listL(45);
        input.places[1].heightM = kNaN;
        input.places[2].heightM = 0.4;
        input.places[3].heightM = 5;
        const OverlayShapes shapes = overlayShapes(input);
        const QPointF top4(1076.2210, 616.2397);
        T12_POINTS(fieldOf(shapes.marks, &OverlayMark::at), T1, G2, G3, top4, QPointF());
        QCOMPARE(flagsOf(shapes.marks, &OverlayMark::lifted), QStringLiteral("TFFTF"));
        T12_PIECES(shapes.line, {T1, G2, G3, top4});
        T12_PIECES(shapes.toHome, {top4, QPointF(720, 500)});
        T12_PIECES(shapes.poles, {G1, T1}, {G4, top4});
        T12_PIECES(shapes.arrows, {QPointF(727, 397.3392), QPointF(720, 383.3392), QPointF(713, 397.3392)},
                   {QPointF(942.8308, 368.9565), QPointF(956.8308, 361.9565), QPointF(942.8308, 354.9565)},
                   {QPointF(1057.9225, 539.1216), QPointF(1066.8660, 551.9674), QPointF(1071.7765, 537.1052)});
    }
    /** T12 O15: 진행 중 지나간 구간은 자리 없는 줄을 건너뛴 경로로 나눠요(R8·R9). */
    void test_T12_o15_running_skip()
    {
        OverlayInput input = listL(0);
        input.entries[2].item.command = 178;
        input.entries[2].item.frame = 2;
        input.rows.kinds[2] = RowKind::Other;
        input.places[2] = RowPlace{};
        input.currentRow = 3;
        const OverlayShapes shapes = overlayShapes(input);
        QCOMPARE(statesOf(shapes.marks), QStringLiteral("FFCNN"));
        QCOMPARE(flagsOf(shapes.marks, &OverlayMark::shown), QStringLiteral("TTFTF"));
        T12_PIECES(shapes.flown, {P1, P2});
        T12_PIECES(shapes.line, {P2, P4});
        T12_PIECES(shapes.toHome, {P4, P1});
        T12_PIECES(shapes.arrows, {QPointF(951.7292, 581.2299), QPointF(966.0971, 587.4397), QPointF(962.4442, 572.2195)});
    }
};
QTEST_GUILESS_MAIN(MissionOverlayMoreTest)
#include "test_T12_mission_overlay_more.moc"
