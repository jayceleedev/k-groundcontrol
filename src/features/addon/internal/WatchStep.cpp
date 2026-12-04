// [0.8.0 4.7] specs/features/0.8.0-addon-code.md
#include "WatchStep.h"
#include "Constants.h"
#include <algorithm>
#include <numeric>
#include <ratio>
namespace kgc::addon {
namespace {
using Phase = WatchState::Phase;

WatchStepResult probingStep(const WatchState& state, qint64 nowMs, qint64 lastPulseMs, int candidates)
{
    WatchStepResult result{state};
    if (lastPulseMs != state.pulseAtProbeMs) {
        // 끊은 뒤 곧바로 맥박이 돌아왔으면 그 엔진이 GUI를 붙잡고 있던 것이에요.
        result.next.phase = Phase::Waiting;
        result.candidate = state.candidate;
        const qint64 resumed = lastPulseMs - state.probeAtMs;
        if (resumed >= 0 && resumed <= kWatchResumeWindow.count()) {
            result.action = WatchAction::Blame;
        } else {
            result.action = WatchAction::Clear;
            result.clear = state.candidate;
        }
        return result;
    }
    if (nowMs - state.probeAtMs <= kWatchProbe.count()) return result;
    if (state.candidate + 1 < candidates) {
        result.next.candidate = state.candidate + 1;
        result.next.probeAtMs = nowMs;
        result.action = WatchAction::Interrupt;
        result.candidate = state.candidate + 1;
        result.clear = state.candidate;
        return result;
    }
    result.next.phase = Phase::Waiting;
    result.action = WatchAction::GiveUp;
    result.candidate = state.candidate;
    result.clear = state.candidate;
    return result;
}
}

WatchStepResult watchStep(const WatchState& state, qint64 nowMs, qint64 lastPulseMs, int candidates)
{
    // 첫 맥박 전에는 앱이 아직 이벤트 고리를 돌지 않은 것이라 아무것도 하지 않아요.
    if (lastPulseMs == 0) return {state};
    switch (state.phase) {
    case Phase::Watching: {
        if (candidates <= 0 || nowMs - lastPulseMs <= kWatchLimit.count()) return {state};
        WatchStepResult result;
        result.next = {Phase::Probing, 0, nowMs, lastPulseMs};
        result.action = WatchAction::Interrupt;
        result.candidate = 0;
        return result;
    }
    case Phase::Probing:
        return probingStep(state, nowMs, lastPulseMs, candidates);
    case Phase::Waiting:
        if (lastPulseMs != state.pulseAtProbeMs) return {WatchState{}};
        return {state};
    }
    return {state};
}

std::vector<int> probeOrder(const std::vector<qint64>& touchMs, int marked)
{
    std::vector<int> order(touchMs.size());
    std::iota(order.begin(), order.end(), 0);
    // 같은 시각은 add 차례로 두려고 안정 정렬을 써요.
    std::ranges::stable_sort(order, [&touchMs](int a, int b) { return touchMs[a] > touchMs[b]; });
    const auto first = std::ranges::find(order, marked);
    if (first != order.end()) std::rotate(order.begin(), first, first + 1);
    return order;
}

int BusyMeter::tick(bool late)
{
    const auto size = static_cast<std::size_t>(kGuiBusyWindow / kWatchTick);
    window_.push_back(late);
    late_ += late ? 1 : 0;
    if (window_.size() > size) {
        late_ -= window_.front() ? 1 : 0;
        window_.pop_front();
    }
    if (window_.size() < size) return -1;
    // 백분율(1/100 단위)이라 std::centi의 분모를 써요.
    return static_cast<int>(late_ * std::centi::den / static_cast<std::intmax_t>(size));
}
}
