// [0.7.0 6.3 T12] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/map/Projection.h>
#include <kgc/mission/MissionTypes.h>
#include <QList>
#include <QPointF>
#include <limits>
namespace kgc::mission {
/** 표식을 그리는 모양이에요.
 * 입력: 없어요(overlayShapes가 정해요).
 * 출력: Normal은 보통, Selected는 고른 줄, Current는 기체의 지금 항목, Flown은 지나간 줄이에요.
 * 실패: 없어요.
 */
enum class MarkState { Normal, Selected, Current, Flown };
/** 지도에 그릴 표식 하나예요(초안 줄, 편집기의 H, 기체 목록의 점).
 * 입력: 없어요(overlayShapes가 만들어요).
 * 출력: 줄 id(H는 kHomeRow, 점은 줄 번호), 번호, 줄 종류, 모양, 그린 자리 at(3D면 기둥 꼭대기)와 땅 점 ground,
 *       기둥 위인지 lifted, 보이는지 shown, 끌 수 있는지 draggable, 자동 자리인지 automatic, 고른 줄인지 selected,
 *       H와 같은 자동 이륙인지 atHome(홈 색 고리), 표식 옆 고도 altitudeM(NaN = 글 없음)이에요.
 * 실패: 카메라 뒤나 자리를 모르면 at·ground가 (0, 0)이고 shown이 거짓이에요.
 */
struct OverlayMark {
    int id = 0;                                 // 줄 id예요. H는 kHomeRow, 점(dots)은 줄 번호를 써요
    int number = 0;                             // 줄 번호이고, H는 0이에요
    RowKind kind = RowKind::Other;
    MarkState state = MarkState::Normal;
    QPointF at, ground;                         // 그린 자리(3D면 기둥 꼭대기)와 땅 점이에요
    bool lifted = false, shown = false, draggable = false, automatic = false;   // lifted는 기둥 위에 그렸으면 참이에요
    bool selected = false, atHome = false;      // 고른 줄인지, H와 같은 자동 이륙인지예요(홈 색 고리)
    double altitudeM = std::numeric_limits<double>::quiet_NaN();                // 표식 옆 고도 글이에요. NaN = 글 없음
};
/** 구간 가운데의 + 손잡이 하나예요.
 * 입력: 없어요(overlayShapes가 만들어요).
 * 출력: 구간 둘째 줄의 id beforeId와 그린 자리 at이에요.
 * 실패: 없어요.
 */
struct OverlayHandle { int beforeId = 0; QPointF at; };       // 구간 둘째 줄의 id와 자리예요
/** 그림 셈에 쓰는 화면 크기들이에요(px).
 * 입력: 없어요(부르는 쪽이 Theme 토큰과 고정값으로 채워요).
 * 출력: 기둥 최소 길이 poleMinLength, 손잡이를 두는 가장 짧은 구간 handleMinLength, 화살표 크기 arrowSize, 선을 자르는 화면 밖 여백 clipMargin이에요.
 * 실패: 없어요.
 */
struct OverlaySizes { double poleMinLength = 0, handleMinLength = 0, arrowSize = 0, clipMargin = 0; };
/** 지도 부품 하나가 그릴 것을 셈하는 데 드는 전부예요.
 * 입력: 없어요(MissionOverlay가 편집기와 서비스에서 채워요).
 * 출력: 보는 곳 view, 크기 sizes, 초안 entries와 그 줄 셈 rows·자리 places, 쓰는 H home, H를 편집기가 그리는지 homeOwned,
 *       고른 것 selectedId, 편집 중인지 editing, 이륙 고도를 높이로 보는지 relativeTakeoff, 기체 목록을 따로 그리는지 differs,
 *       기체 목록의 자리 vehiclePlaces, 기체 목록의 지금 줄 currentRow(0 = 강조 없음)예요.
 * 실패: 없어요.
 */
struct OverlayInput {
    kgc::map::MapView view;
    OverlaySizes sizes;
    QList<MissionEntry> entries;                // 초안의 줄이에요
    MissionRows rows;
    QList<RowPlace> places;                     // 초안 줄마다 하나씩 있어요
    PlanPlace home;                             // 쓰는 H예요
    bool homeOwned = false;                     // H를 편집기가 그리면 참이에요
    int selectedId = 0;
    bool editing = false;
    bool relativeTakeoff = false;               // 이륙 줄의 고도가 프레임과 상관없이 높이면 참이에요(§6.2)
    bool differs = false;                       // 기체 목록을 따로 그리면 참이에요
    QList<RowPlace> vehiclePlaces;              // 기체 목록 줄마다 하나씩 있어요
    int currentRow = 0;                         // 기체 목록의 지금 줄이에요. 0 = 강조 없음
};
/** 지도 부품 하나에 그릴 것이에요.
 * 입력: 없어요(overlayShapes가 만들어요).
 * 출력: 초안 표식 marks(H가 있으면 맨 앞), 기체 목록의 점 dots, 손잡이 handles, 선 조각들 line(앞으로 갈 구간)·flown(지나간 구간)·
 *       toHome(RTL 점선)·poles(기둥)·arrows(화살표 세모)·vehicleLine(기체 목록의 선)이에요.
 * 실패: 그릴 것이 없으면 빈 목록이에요.
 */
struct OverlayShapes {
    QList<OverlayMark> marks, dots;             // 초안 표식과 기체 목록의 점이에요
    QList<OverlayHandle> handles;
    QList<QList<QPointF>> line, flown, toHome, poles, arrows, vehicleLine;
};
/** 초안과 기체 목록을 지도 부품 하나의 화면 점·선으로 셈해요(순수 함수, 코드 스펙 §6.3 R1~R13).
 * 입력: 그릴 것의 전부 input이에요.
 * 출력: 표식·점·손잡이·선이에요. 줄 점은 projectPoints 한 번, 선은 routePieces로 잘라요.
 * 실패: 자리를 모르거나 카메라 뒤인 줄은 보이지 않는 표식이고 선과 손잡이에서 빠져요.
 */
OverlayShapes overlayShapes(const OverlayInput& input);
/** 화면 점에서 누르거나 끌 표식을 골라요(코드 스펙 §6.3 N1~N4).
 * 입력: 그린 것 shapes, 화면 점 at, 반지름 radius(px), 끌기인지 drag예요.
 * 출력: marks의 자리예요. 가장 가까운 보이는 줄 표식이고, 1 px 안으로 같으면 끌 수 있는 것·고른 것·자기 자리·뒤의 것 차례로 이겨요.
 *       끌기에서 줄 표식이 없으면 반지름 안의 보이는 H예요.
 * 실패: 없으면 −1이에요.
 */
int markIndexAt(const OverlayShapes& shapes, QPointF at, double radius, bool drag);   // marks의 자리를 돌려줘요. −1 = 없음
/** 화면 점에서 누를 손잡이를 골라요(코드 스펙 §6.3 N5).
 * 입력: 그린 것 shapes, 화면 점 at, 반지름 radius(px)예요.
 * 출력: 반지름 안에서 가장 가까운 손잡이의 자리예요. 거리가 같으면 뒤의 것이에요.
 * 실패: 없으면 −1이에요.
 */
int handleIndexAt(const OverlayShapes& shapes, QPointF at, double radius);            // handles의 자리를 돌려줘요. −1 = 없음
}
