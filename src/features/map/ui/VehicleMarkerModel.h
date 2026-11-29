// [0.6.2 5.3 T3 T4 T5 T6 T7 T9] specs/features/0.6.2-vehicle-motion.md
// [0.6.1 5.6 T7] specs/features/0.6.1-map-tilt.md
// [0.6.0 5.9 T26] specs/features/0.6.0-fly.md
// [0.5.0 5.6.9 T18 T20] specs/features/0.5.0-map.md
#pragma once
#include "MotionMath.h"
#include <QAbstractListModel>
#include <QElapsedTimer>
#include <QGeoCoordinate>
#include <QList>
#include <QPointer>
namespace kgc::vehicle::registry { class Vehicle; class VehicleRegistry; }
namespace kgc::map {
/** 지도 레이어가 그릴 기체 표식 목록과 기체마다의 이어 그리기예요(기체마다 한 줄, 등록부의 기체 순서, 앱에 하나).
 * 입력: 기체 등록부예요. 기체의 위치·자세·비행 상태와 활성 기체를 들어요. 받을 때 시동 상태를 읽어요.
 * 출력: 역할 sysid·coordinate·heading·active·homeCoordinate·hasHome·hasPosition·altitudeText·altitudeRelM·landed·
 *       shownCoordinate·shownHeightM·shownHeading이에요.
 *       heading은 자세의 yaw, 없으면 위치의 기수 방향, 그것도 없으면 0이에요. 위치 없음((0, 0)·NaN)은 hasPosition·hasHome이 거짓이에요.
 *       altitudeText는 홈 기준 고도를 정수로 반올림한 "30 m"이고, 고도를 모르면 빈 값이에요.
 *       altitudeRelM은 홈 기준 고도(m) 숫자이고, 모르면 NaN 그대로예요.
 *       landed는 착륙 상태(EXTENDED_SYS_STATE landed_state)가 1(땅)일 때만 참이고, 모르면(−1·0) 거짓이에요.
 *       shownCoordinate·shownHeightM·shownHeading은 그릴 자리·높이·기수예요(받은 값까지 이어 그려요). 그리기만 읽어요.
 *       판정·송신·글은 늘 받은 값(coordinate·altitudeText·기체 상태)을 읽어요.
 * 실패: 없어요. 기체 상태 값은 바꾸지 않아요.
 */
class VehicleMarkerModel : public QAbstractListModel {
    Q_OBJECT
public:
/** 등록부의 지금 기체로 줄을 만들고 바뀜을 듣기 시작해요.
 * 입력: 기체 등록부 registry와 부모 parent예요.
 * 출력: 이어 그리기 시계(QElapsedTimer)를 시작해요.
 *       기체가 생기거나 없어지면 줄을 넣고 빼고, 위치·자세·비행 상태가 바뀌면 그 줄의 dataChanged를 내요.
 * 실패: 없어요.
 */
    VehicleMarkerModel(kgc::vehicle::registry::VehicleRegistry& registry, QObject* parent);
    /** 입력: 부모 색인 parent(목록이라 쓰지 않아요). 출력: 기체 수예요. 실패: 없어요. */
    int rowCount(const QModelIndex& parent = QModelIndex()) const override;
    /** 입력: 줄 index와 역할 role이에요. 출력: 그 기체의 표식 값이며, 없는 줄은 빈 값이에요. 실패: 없어요. */
    QVariant data(const QModelIndex& index, int role) const override;
    /** 입력: 없어요. 출력: Qt::UserRole + 1부터의 열셋 역할 이름이에요. 실패: 없어요. */
    QHash<int, QByteArray> roleNames() const override;
/** 모든 기체의 그릴 값을 지금 때로 옮겨요(MapController.advance가 화면 프레임마다 불러요).
 * 입력: 없어요. 때는 이어 그리기 시계에서 한 번 읽어요.
 * 출력: 바뀐 줄의 dataChanged·shownChanged와 닿은 궤적 점의 trailPointReached를 내고, 이어 그리거나 이어 도는 기체가 없으면 moving을 꺼요.
 * 실패: 없어요. 지난 때로 셈하므로 몇 번 불러도 빨라지지 않고, 오래 멈췄으면 한 번에 따라잡아요.
 */
    void advance();
    /** 움직이는 기체가 있는지 읽어요. 입력: 없어요. 출력: 이어 그리거나 이어 도는 기체가 있으면 참이에요. 실패: 없어요. */
    bool moving() const { return moving_; }
/** 기체 한 대를 그리는 자리를 읽어요.
 * 입력: 기체 번호 sysid예요.
 * 출력: 마지막으로 내놓은 그릴 자리예요(표식의 shownCoordinate와 같은 값).
 * 실패: 없는 기체나 위치 없음이면 무효 좌표예요.
 */
    QGeoCoordinate shownOf(int sysid) const;
/** 궤적에 더해진 점을 그린 기체가 닿을 때까지 붙들어 둬요(MapService::trailPointAdded가 불러요).
 * 입력: 기체 번호 sysid와 받은 점 coordinate예요.
 * 출력: 그 기체 줄의 붙들어 둔 점 끝에 넣어요. 닿으면 trailPointReached로 내보내요.
 * 실패: 없는 기체의 점은 버려요.
 */
    void holdTrailPoint(int sysid, const QGeoCoordinate& coordinate);
/** 그린 기체가 아직 닿지 않은 궤적 점 수를 읽어요.
 * 입력: 기체 번호 sysid예요.
 * 출력: 그 기체의 붙들어 둔 점 수예요.
 * 실패: 없는 기체면 0이에요.
 */
    int heldOf(int sysid) const;
/** 모든 기체의 붙들어 둔 궤적 점을 버려요(궤적을 지울 때).
 * 입력: 없어요.
 * 출력: 버린 점은 trailPointReached로 나오지 않아요.
 * 실패: 없어요.
 */
    void dropHeld();
signals:
/** 기체 한 대의 그린 자리가 바뀌었음을 알려요.
 * 입력: 기체 번호 sysid예요.
 * 출력: 같은 사건의 dataChanged 바로 뒤에 나므로, 듣는 쪽(따라가기)이 표식과 같은 값을 읽어요.
 * 실패: 없어요.
 */
    void shownChanged(int sysid);
    /** moving이 바뀌었음을 알려요. 입력: 없어요. 출력: moving을 다시 읽도록 알려요. 실패: 없어요. */
    void movingChanged();
/** 붙들어 둔 궤적 점에 그린 기체가 닿았음을 알려요.
 * 입력: 기체 번호 sysid와 받은 점 coordinate예요.
 * 출력: 붙든 순서대로, 같은 사건의 dataChanged·shownChanged 뒤에 나므로 선이 그린 기체보다 앞서지 않아요.
 * 실패: 없어요.
 */
    void trailPointReached(int sysid, const QGeoCoordinate& coordinate);
private:
    // 붙들어 둔 궤적 점과 받은 때예요.
    struct HeldPoint { qint64 atMs = 0; QGeoCoordinate coordinate; };
    struct Row {
        QPointer<kgc::vehicle::registry::Vehicle> vehicle;
        MotionTrack track;
        TurnTrack turn;
        MotionPose shown;         // 마지막으로 내놓은 그릴 자리예요.
        double shownHeading = 0;  // 마지막으로 내놓은 그릴 기수예요.
        QList<HeldPoint> held;
    };
    void add(kgc::vehicle::registry::Vehicle* vehicle);
    void remove(kgc::vehicle::registry::Vehicle* vehicle);
    void changed(const kgc::vehicle::registry::Vehicle* vehicle, const QList<int>& roles);
    int rowOf(int sysid) const;
    void receive(const kgc::vehicle::registry::Vehicle* vehicle);
    void publish(int at, qint64 nowMs);
    void setMoving(bool moving);
    kgc::vehicle::registry::VehicleRegistry& registry_;
    QList<Row> rows_;
    QElapsedTimer clock_;
    bool moving_ = false;
};
}
