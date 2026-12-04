// [0.8.0 5.3] specs/features/0.8.0-addon-code.md
#include "Coalescer.h"
#include "Constants.h"
#include <algorithm>
#include <ratio>
namespace kgc::addon {
namespace {
// 몫은 정수로 셈하려고 1/1000개 단위로 둬요(1 ms마다 kEveryPerSecond/1000개씩 차요).
constexpr qint64 kCreditPerItem = std::milli::den;
constexpr qint64 kCreditFull = kEveryPerSecond * kCreditPerItem;
}

size_t qHash(const DeliveryKey& key, size_t seed) noexcept
{
    return qHashMulti(seed, key.msgid, key.sysid, key.compid);
}

void Coalescer::offer(DeliveryKey key, qint64 nowMs)
{
    Q_UNUSED(nowMs);
    if (!pending_.contains(key)) pending_.append(key);
}

bool Coalescer::due(DeliveryKey key, qint64 nowMs) const
{
    if (!pending_.contains(key)) return false;
    const auto last = lastTake_.constFind(key);
    return last == lastTake_.cend() || nowMs - *last >= kCoalescePeriod.count();
}

void Coalescer::take(DeliveryKey key, qint64 nowMs)
{
    pending_.removeAll(key);
    lastTake_.insert(key, nowMs);
}

QList<DeliveryKey> Coalescer::pending() const
{
    return pending_;
}

bool Coalescer::admitEvery(qint64 nowMs)
{
    if (everyCredit_ < 0) {
        everyCredit_ = kCreditFull;
        everyAt_ = nowMs;
    } else if (nowMs > everyAt_) {
        everyCredit_ = std::min(kCreditFull, everyCredit_ + (nowMs - everyAt_) * kEveryPerSecond);
        everyAt_ = nowMs;
    }
    // 시간이 거꾸로 가면 차지 않고, 앞 시각을 그대로 두어 같은 시간을 두 번 채우지 않아요.
    if (everyCredit_ >= kCreditPerItem) {
        everyCredit_ -= kCreditPerItem;
        return true;
    }
    ++dropped_;
    return false;
}

int Coalescer::dropped() const
{
    return dropped_;
}

void Coalescer::clearDropped()
{
    dropped_ = 0;
}
}
