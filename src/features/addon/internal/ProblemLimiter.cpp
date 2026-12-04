// [0.8.0 6.5] specs/features/0.8.0-addon-code.md
#include "ProblemLimiter.h"
#include "Constants.h"
namespace kgc::addon {
Admit ProblemLimiter::admit(const ProblemKey& key, qint64 nowMs)
{
    // 같은 문제는 창 수를 쓰지 않고 합쳐요: 매 프레임 같은 경고를 내는 플러그인이 새 문제를 가리지 않게요.
    if (kept_.contains(key)) return Admit::Merged;
    const bool windowOver = windowStart_ < 0 || nowMs - windowStart_ >= kProblemWindow.count();
    // 막은 것이 있는 창은 요약(endWindow → resetWindow)이 날 때까지 이어져요.
    if (windowOver && suppressed_ == 0) {
        windowStart_ = nowMs;
        fresh_ = 0;
    }
    if (fresh_ >= kProblemBurst) {
        ++suppressed_;
        return Admit::Suppressed;
    }
    ++fresh_;
    kept_.append(key);
    if (kept_.size() > kProblemMax) kept_.removeFirst();
    return Admit::New;
}

int ProblemLimiter::suppressed() const
{
    return suppressed_;
}

void ProblemLimiter::resetWindow(qint64 nowMs)
{
    suppressed_ = 0;
    windowStart_ = nowMs;
    fresh_ = 0;
}
}
