// [0.8.0 2.7] specs/features/0.8.0-addon-code.md
#include "ComponentsUpdater.h"
#include "NavTargetUpdater.h"
#include "Constants.h"
#include <algorithm>
namespace kgc::vehicle::states {
bool seeComponent(ComponentsBundle& bundle, int compid, int mavType, qint64 nowMs)
{
    const auto at = std::lower_bound(bundle.compids.cbegin(), bundle.compids.cend(), compid);
    const auto index = at - bundle.compids.cbegin();
    if (at == bundle.compids.cend() || *at != compid) {
        // 세 목록이 같은 자리를 지켜야 compid로 type과 시각을 찾을 수 있어요.
        bundle.compids.insert(index, compid);
        bundle.types.insert(index, mavType);
        bundle.seenMs.insert(index, nowMs);
        return true;
    }
    bundle.seenMs[index] = nowMs;
    if (bundle.types[index] == mavType) return false;
    bundle.types[index] = mavType;
    return true;
}
bool expireComponents(ComponentsBundle& bundle, qint64 nowMs)
{
    bool removed = false;
    // 뒤에서부터 지워 앞의 자리가 밀리지 않게 해요.
    for (auto index = bundle.compids.size() - 1; index >= 0; --index) {
        if (!isStale(bundle.seenMs[index], nowMs, kComponentStale)) continue;
        bundle.compids.removeAt(index);
        bundle.types.removeAt(index);
        bundle.seenMs.removeAt(index);
        removed = true;
    }
    return removed;
}
}
