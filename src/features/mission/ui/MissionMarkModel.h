// [0.7.0 6.5] specs/features/0.7.0-mission-code.md
#pragma once
#include "OverlayShapes.h"
#include <QAbstractListModel>
#include <QByteArray>
#include <QHash>
#include <QList>
#include <QVariant>
namespace kgc::mission {
/** 지도 부품 하나의 표식·점·손잡이를 QML Repeater에 주는 목록 모델이에요.
 * 입력: MissionOverlay가 셈할 때마다 set으로 넣는 표식 목록이에요(손잡이는 id = beforeId, shown 참인 표식으로 넣어요).
 * 출력: 역할 markId·number·atX·atY·groundX·groundY·lifted·shown·markState(MarkState 값)·atHome·label("50 m", 없으면 빈 글)·kind(RowKind 값)예요.
 * 실패: 없어요.
 */
class MissionMarkModel : public QAbstractListModel {     // 지도 부품 하나의 표식·점·손잡이를 줘요
    Q_OBJECT
public:
    /** 모델의 역할이에요. 입력: 없어요. 출력: Qt::UserRole + 1부터 차례인 번호예요. 실패: 없어요. */
    enum Role { MarkIdRole = Qt::UserRole + 1, NumberRole, XRole, YRole, GroundXRole, GroundYRole, LiftedRole, ShownRole, StateRole, AtHomeRole, LabelRole, KindRole };
    using QAbstractListModel::QAbstractListModel;
    /** 표식 목록을 바꿔요.
     * 입력: 새 표식 목록 marks예요.
     * 출력: id 차례가 같으면 값이 바뀐 줄만 dataChanged, 다르면 통째로 reset이에요(같은 표식의 대리자가 끄는 동안 사라지지 않게).
     * 실패: 없어요.
     */
    void set(QList<OverlayMark> marks);                  // 같은 id 차례면 dataChanged를, 아니면 reset을 내요
    /** 줄 수를 읽어요. 입력: 부모 parent예요(목록이라 늘 비어요). 출력: 표식 수예요. 실패: 부모가 있으면 0이에요. */
    int rowCount(const QModelIndex& parent = {}) const override;
    /** 역할 값을 읽어요. 입력: 줄 index와 역할 role이에요. 출력: 그 표식의 값이에요. 실패: 범위 밖이나 모르는 역할은 빈 값이에요. */
    QVariant data(const QModelIndex& index, int role) const override;
    /** 역할 이름을 읽어요. 입력: 없어요. 출력: QML에서 쓰는 이름표예요. 실패: 없어요. */
    QHash<int, QByteArray> roleNames() const override;
private:
    QList<OverlayMark> marks_;
};
}
