// [0.8.0 5.3] specs/features/0.8.0-addon-code.md
#pragma once
#include <QHash>
#include <QList>
#include <QtGlobal>
#include <cstddef>
namespace kgc::addon {
// 같은 메시지를 묶는 열쇠예요(msgid, 보낸 기체, 보낸 컴포넌트).
struct DeliveryKey {
    quint32 msgid = 0;
    int sysid = 0;
    int compid = 0;
    bool operator==(const DeliveryKey&) const = default;
};
size_t qHash(const DeliveryKey& key, size_t seed = 0) noexcept;
// 플러그인 하나의 받기 한도예요: 같은 열쇠는 50 ms에 하나, every는 초당 kEveryPerSecond개.
class Coalescer {
public:
    void offer(DeliveryKey key, qint64 nowMs);           // 새 값이 옴: 기다림에 넣음
    bool due(DeliveryKey key, qint64 nowMs) const;       // 기다리고, 처음이거나 마지막 take에서 kCoalescePeriod 이상
    void take(DeliveryKey key, qint64 nowMs);            // 지금 전함: 기다림에서 뺌
    QList<DeliveryKey> pending() const;                  // 처음 offer한 차례
    bool admitEvery(qint64 nowMs);                       // every 몫(초당 kEveryPerSecond), 거짓이면 dropped + 1
    int dropped() const;
    void clearDropped();
private:
    QList<DeliveryKey> pending_;
    QHash<DeliveryKey, qint64> lastTake_;
    qint64 everyCredit_ = -1;                            // 1/1000 개 단위, −1 = 아직 안 씀
    qint64 everyAt_ = 0;
    int dropped_ = 0;
};
}
