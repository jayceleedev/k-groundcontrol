// [0.7.0 7.12 T12] specs/features/0.7.0-mission-code.md
#include "test_T12_mission_overlay.h"
using kgc::mission::markIndexAt;
using kgc::mission::overlayShapes;
class MissionOverlayTest : public QObject {
    Q_OBJECT
private slots:
    /** T12 O1: 줄마다 표식 하나(번호·상태·홈 색 고리·자리·고도 글), 손잡이·선·RTL 점선·화살표가 2D에서 맞아요(R1~R5b·R8·R10~R12). */
    void test_T12_o1_flat_editing()
    {
        OverlayInput input = listL(0);
        input.editing = true;
        input.selectedId = 13;
        const OverlayShapes shapes = overlayShapes(input);
        QCOMPARE(fieldOf(shapes.marks, &OverlayMark::id), (QList<int>{11, 12, 13, 14, 15}));
        QCOMPARE(fieldOf(shapes.marks, &OverlayMark::number), (QList<int>{1, 2, 3, 4, 5}));
        QCOMPARE(statesOf(shapes.marks), QStringLiteral("NNSNN"));
        QCOMPARE(flagsOf(shapes.marks, &OverlayMark::selected), QStringLiteral("FFTFF"));
        QCOMPARE(flagsOf(shapes.marks, &OverlayMark::atHome), QStringLiteral("TFFFF"));
        T12_POINTS(fieldOf(shapes.marks, &OverlayMark::at), P1, P2, P3, P4, QPointF());
        T12_POINTS(fieldOf(shapes.marks, &OverlayMark::ground), P1, P2, P3, P4, QPointF());
        QCOMPARE(flagsOf(shapes.marks, &OverlayMark::shown), QStringLiteral("TTTTF"));
        QCOMPARE(flagsOf(shapes.marks, &OverlayMark::lifted), QStringLiteral("FFFFF"));
        QCOMPARE(flagsOf(shapes.marks, &OverlayMark::draggable), QStringLiteral("FTTTF"));
        QCOMPARE(flagsOf(shapes.marks, &OverlayMark::automatic), QStringLiteral("TFFFF"));
        QCOMPARE(altitudesOf(shapes.marks), QStringLiteral("50 50 70 50.5 nan"));
        QCOMPARE(handleIds(shapes), (QList<int>{12, 13, 14}));
        T12_POINTS(handleAts(shapes), h12, h23, h34);
        T12_PIECES(shapes.line, {P1, P2, P3, P4});
        T12_PIECES(shapes.toHome, {P4, P1});
        T12_PIECES(shapes.arrows, a12, a23, a34);
        T12_PIECES(shapes.flown);
        T12_PIECES(shapes.poles);
        T12_PIECES(shapes.vehicleLine);
        QVERIFY(shapes.dots.isEmpty());
    }
    /** T12 O2: 기울기 45°에서 표식은 기둥 꼭대기, 기둥은 땅 점과 꼭대기, 선·손잡이·화살표는 꼭대기끼리예요(R2·R3·R7·R11·R12). */
    void test_T12_o2_tilted_editing()
    {
        OverlayInput input = listL(45);
        input.editing = true;
        input.selectedId = 13;
        const OverlayShapes shapes = overlayShapes(input);
        QCOMPARE(statesOf(shapes.marks), QStringLiteral("NNSNN"));
        T12_POINTS(fieldOf(shapes.marks, &OverlayMark::at), T1, T2, T3, T4, QPointF());
        T12_POINTS(fieldOf(shapes.marks, &OverlayMark::ground), G1, G2, G3, G4, QPointF());
        QCOMPARE(flagsOf(shapes.marks, &OverlayMark::lifted), QStringLiteral("TTTTF"));
        QCOMPARE(handleIds(shapes), (QList<int>{12, 13, 14}));
        T12_POINTS(handleAts(shapes), H12, H23, H34);
        T12_PIECES(shapes.line, {T1, T2, T3, T4});
        T12_PIECES(shapes.toHome, {T4, QPointF(720, 500)});
        T12_PIECES(shapes.poles, {G1, T1}, {G2, T2}, {G3, T3}, {G4, T4});
        T12_PIECES(shapes.arrows, b12, b23, b34);
        T12_PIECES(shapes.flown);
    }
    /** T12 O3·O3b: 진행 중이면 지금 줄이 초록(고른 줄이어도), 앞 줄은 지나감, 지나간 구간은 flown이고 화살표가 없어요(R5·R9·R11, 편집 아님이라 손잡이 없음). */
    void test_T12_o3_running()
    {
        OverlayInput input = listL(0);
        input.currentRow = 3;
        input.selectedId = 12;
        input.vehiclePlaces = input.places;
        OverlayShapes shapes = overlayShapes(input);
        QCOMPARE(statesOf(shapes.marks), QStringLiteral("FSCNN"));
        T12_PIECES(shapes.flown, {P1, P2});
        T12_PIECES(shapes.line, {P2, P3, P4});
        T12_PIECES(shapes.toHome, {P4, P1});
        T12_PIECES(shapes.arrows, a23, a34);
        QVERIFY(shapes.handles.isEmpty());
        QVERIFY(shapes.dots.isEmpty());
        T12_PIECES(shapes.vehicleLine);
        input.selectedId = 13;
        shapes = overlayShapes(input);
        QCOMPARE(statesOf(shapes.marks), QStringLiteral("FFCNN"));
        T12_PIECES(shapes.flown, {P1, P2});
        T12_PIECES(shapes.line, {P2, P3, P4});
        T12_PIECES(shapes.toHome, {P4, P1});
        T12_PIECES(shapes.arrows, a23, a34);
    }
    /** T12 O3c: 지금 줄이 자리 없는 끝 줄이면 경로 전체가 지나간 구간이고 앞으로 갈 선과 화살표가 없어요(R9). */
    void test_T12_o3c_running_last()
    {
        OverlayInput input = listL(0);
        input.editing = true;
        input.currentRow = 5;
        const OverlayShapes shapes = overlayShapes(input);
        QCOMPARE(statesOf(shapes.marks), QStringLiteral("FFFFC"));
        QCOMPARE(flagsOf(shapes.marks, &OverlayMark::shown), QStringLiteral("TTTTF"));
        T12_PIECES(shapes.flown, {P1, P2, P3, P4});
        T12_PIECES(shapes.line);
        T12_PIECES(shapes.arrows);
        QCOMPARE(handleIds(shapes), (QList<int>{12, 13, 14}));
        T12_POINTS(handleAts(shapes), h12, h23, h34);
        T12_PIECES(shapes.toHome, {P4, P1});
    }
    /** T12 O3d: 지금 줄이 1이면 지나간 구간이 없고 경로 전체가 화살표 있는 선이에요(R5·R9·R11). */
    void test_T12_o3d_running_first()
    {
        OverlayInput input = listL(0);
        input.currentRow = 1;
        const OverlayShapes shapes = overlayShapes(input);
        QCOMPARE(statesOf(shapes.marks), QStringLiteral("CNNNN"));
        T12_PIECES(shapes.flown);
        T12_PIECES(shapes.line, {P1, P2, P3, P4});
        T12_PIECES(shapes.arrows, a12, a23, a34);
        // 표에 적지 않았지만 R10대로 끝 RTL의 점선은 그대로예요(O3·O3c와 같음).
        T12_PIECES(shapes.toHome, {P4, P1});
    }
    /** T12 O4: 기체 목록이 다르면 점(번호 = id, 지금 항목 초록, 기둥 없음)과 기체 선을 따로 그리고 초안은 진행 표시가 없어요(R5·R7·R13). */
    void test_T12_o4_vehicle_list()
    {
        OverlayInput input = listL(45);
        input.differs = true;
        input.currentRow = 2;
        input.selectedId = 12;
        input.vehiclePlaces = {spot(35.1587, 129.1604, 50, true, false, true), spot(35.1575, 129.1590, 30, true, true, false), RowPlace{},
                               spot(35.1580, 129.1570, 0, false, false, false), spot(35.1600, 129.1590, 30, true, true, false)};
        const OverlayShapes shapes = overlayShapes(input);
        QCOMPARE(statesOf(shapes.marks), QStringLiteral("NSNNN"));
        T12_PIECES(shapes.line, {T1, T2, T3, T4});
        T12_PIECES(shapes.toHome, {T4, QPointF(720, 500)});
        T12_PIECES(shapes.poles, {G1, T1}, {G2, T2}, {G3, T3}, {G4, T4});
        T12_PIECES(shapes.arrows, b12, b23, b34);
        T12_PIECES(shapes.flown);
        QCOMPARE(fieldOf(shapes.dots, &OverlayMark::id), (QList<int>{1, 2, 3, 4, 5}));
        QCOMPARE(fieldOf(shapes.dots, &OverlayMark::number), (QList<int>{1, 2, 3, 4, 5}));
        T12_POINTS(fieldOf(shapes.dots, &OverlayMark::at), QPointF(720, 463.3231), QPointF(583.5206, 572.1873), QPointF(),
                   QPointF(396.6625, 557.5756), QPointF(592.9626, 370.9612));
        QCOMPARE(flagsOf(shapes.dots, &OverlayMark::shown), QStringLiteral("TTFTT"));
        QCOMPARE(flagsOf(shapes.dots, &OverlayMark::lifted), QStringLiteral("TTFFT"));
        QCOMPARE(statesOf(shapes.dots), QStringLiteral("NCNNN"));
        T12_PIECES(shapes.vehicleLine, {QPointF(720, 463.3231), QPointF(583.5206, 572.1873), QPointF(592.9626, 370.9612)});
    }
    /** T12 O5: 편집기의 H는 맨 앞 표식이고, 자동 착륙 표식이 웨이포인트와 겹치면 누르기·끌기 모두 웨이포인트, 끌기에서만 H예요(R6·N3·N4). */
    void test_T12_o5_home_and_landing()
    {
        OverlayInput input = listL(0);
        input.entries[4].item.command = 21;
        input.entries[4].item.frame = 3;
        input.places[4] = spot(35.1570, 129.1640, 0, true, true, true);
        input.editing = true;
        input.homeOwned = true;
        const OverlayShapes shapes = overlayShapes(input);
        QCOMPARE(shapes.marks.size(), 6);
        const OverlayMark& home = shapes.marks.at(0);
        QCOMPARE(home.id, kgc::mission::kHomeRow);
        QCOMPARE(home.number, 0);
        QCOMPARE(home.state, MarkState::Normal);
        QVERIFY(samePoint(home.at, P1) && samePoint(home.ground, P1));
        QVERIFY(home.shown && !home.lifted && home.draggable && !home.automatic && std::isnan(home.altitudeM));
        const OverlayMark& landing = shapes.marks.at(5);
        QVERIFY(samePoint(landing.at, P4));
        QVERIFY(landing.automatic && std::isnan(landing.altitudeM));
        T12_PIECES(shapes.line, {P1, P2, P3, P4, P4});
        T12_PIECES(shapes.toHome);
        QCOMPARE(handleIds(shapes), (QList<int>{12, 13, 14}));
        T12_POINTS(handleAts(shapes), h12, h23, h34);
        T12_PIECES(shapes.arrows, a12, a23, a34);
        QCOMPARE(markIndexAt(shapes, P4, 22, false), 4);
        QCOMPARE(markIndexAt(shapes, P4, 22, true), 4);
        QCOMPARE(markIndexAt(shapes, P1, 22, false), 1);
        QCOMPARE(markIndexAt(shapes, P1, 22, true), 0);
    }
    /** T12 O5b: 기울기 45°에서 높이 0인 착륙은 땅 점에 그대로이고 꼭대기에서 땅 점으로 가는 구간에도 화살표가 있어요(R3·R7·R11). */
    void test_T12_o5b_tilted_landing()
    {
        OverlayInput input = listL(45);
        input.entries[4].item.command = 21;
        input.entries[4].item.frame = 3;
        input.places[4] = spot(35.1570, 129.1640, 0, true, true, true);
        input.editing = true;
        input.homeOwned = true;
        const OverlayShapes shapes = overlayShapes(input);
        const OverlayMark& landing = shapes.marks.at(5);
        QVERIFY(samePoint(landing.at, G4) && samePoint(landing.ground, G4) && !landing.lifted);
        T12_PIECES(shapes.line, {T1, T2, T3, T4, G4});
        T12_PIECES(shapes.poles, {G1, T1}, {G2, T2}, {G3, T3}, {G4, T4});
        QCOMPARE(handleIds(shapes), (QList<int>{12, 13, 14}));
        T12_POINTS(handleAts(shapes), H12, H23, H34);
        T12_PIECES(shapes.arrows, b12, b23, b34, {QPointF(1067.9090, 625.7992), QPointF(1073.0313, 640.5898), QPointF(1081.7904, 627.6175)});
    }
};
QTEST_GUILESS_MAIN(MissionOverlayTest)
#include "test_T12_mission_overlay.moc"
