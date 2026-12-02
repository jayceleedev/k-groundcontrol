// [0.7.0 6.5] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/mission/MissionEditor.h>
#include <kgc/mission/MissionTypes.h>
#include <QAbstractListModel>
#include <QByteArray>
#include <QHash>
#include <QList>
#include <QMetaObject>
#include <QVariant>
namespace kgc::mission {
/** 미션 탭의 줄 목록을 QML ListView에 주는 모델이에요(초안 줄과 가짜 줄 둘).
 * 입력: 전역 편집기(초안·줄 셈·종류·관계·서비스), 묶인 서비스의 동기 묶음과 그 기체의 시동, 유도 한계 설정 둘이에요.
 * 출력: 위 가짜 줄(보일 때), 초안 줄, 아래 가짜 줄(보일 때)마다 역할 rowId·number·kind·title·value·warning·current·movableUp·movableDown·removable이에요.
 *       글은 읽을 때마다 그때 언어로 만들어요.
 * 실패: 없어요.
 */
class MissionRowModel : public QAbstractListModel {      // 초안 줄과 가짜 줄 둘을 보여요
    Q_OBJECT
public:
    /** 모델의 역할이에요. 입력: 없어요. 출력: Qt::UserRole + 1부터 차례인 번호예요. 실패: 없어요. */
    enum Role { RowIdRole = Qt::UserRole + 1, NumberRole, KindRole, TitleRole, ValueRole, WarningRole, CurrentRole, MovableUpRole, MovableDownRole, RemovableRole };
    /** 편집기에 묶인 모델을 만들어요.
     * 입력: 전역 편집기 editor와 부모 parent(MissionEditController)예요.
     * 출력: 편집기·서비스·설정의 바뀜을 듣고 지금 초안을 보이는 모델이에요.
     * 실패: 없어요.
     */
    MissionRowModel(MissionEditor& editor, QObject* parent);
    /** 줄 수를 읽어요. 입력: 부모 parent예요(목록이라 늘 비어요). 출력: 가짜 줄을 더한 줄 수예요. 실패: 부모가 있으면 0이에요. */
    int rowCount(const QModelIndex& parent = {}) const override;
    /** 역할 값을 읽어요. 입력: 줄 index와 역할 role이에요. 출력: 그 줄의 값이에요(글은 지금 언어). 실패: 범위 밖이나 모르는 역할은 빈 값이에요. */
    QVariant data(const QModelIndex& index, int role) const override;
    /** 역할 이름을 읽어요. 입력: 없어요. 출력: QML에서 쓰는 이름표예요. 실패: 없어요. */
    QHash<int, QByteArray> roleNames() const override;
private:
    // 줄 값을 정하는 것들이에요. 글은 여기서 만들지 않고 data가 읽을 때 만들어요.
    struct Snapshot {
        QList<MissionEntry> entries;
        MissionRows rows;
        bool relative = false;              // relativeTakeoff(rules, 종류)의 값이에요
        double minAltitudeM = 0, maxAltitudeM = 0;
        int currentRow = 0;                 // 강조할 지금 줄이에요. 0 = 없음
        QList<int> ids;                     // 모델 줄마다의 rowId예요
    };
    Snapshot snapshot() const;
    static QVariant valueOf(const Snapshot& snapshot, int row, int role);
    void refresh();
    void rebindService();
    MissionEditor& editor_;
    Snapshot snapshot_;
    QList<QMetaObject::Connection> serviceLinks_;
};
}
