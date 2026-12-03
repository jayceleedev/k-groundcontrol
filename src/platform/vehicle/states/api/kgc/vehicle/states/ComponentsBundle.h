// [0.8.0 2.7] specs/features/0.8.0-addon-code.md
#pragma once
#include <QList>
#include <QObject>
namespace kgc::vehicle::states {
/** 이 기체에서 HEARTBEAT를 보내는 자동조종기 밖 컴포넌트(compid ≠ 1)의 목록을 전달해요.
 * 입력: 같은 sysid의 compid ≠ 1 HEARTBEAT예요.
 * 출력: compids는 오름차순 compid, types는 같은 차례의 HEARTBEAT type(MAV_TYPE), seenMs는 같은 차례의 마지막 HEARTBEAT 시각
 *       (소유자 시계, 화면에 내지 않음)이에요. 5초 동안 HEARTBEAT가 오지 않은 컴포넌트는 빠져요.
 * 실패: 없어요.
 */
struct ComponentsBundle {
    Q_GADGET
    Q_PROPERTY(QList<int> compids MEMBER compids)
    Q_PROPERTY(QList<int> types MEMBER types)
public:
    QList<int> compids;     // 오름차순
    QList<int> types;       // 같은 차례의 HEARTBEAT type(MAV_TYPE)
    QList<qint64> seenMs;   // 같은 차례의 마지막 HEARTBEAT 시각(소유자 시계, 화면에 내지 않음)
};
}
Q_DECLARE_METATYPE(kgc::vehicle::states::ComponentsBundle)
