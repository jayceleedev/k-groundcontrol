// [0.8.0 4.7] specs/features/0.8.0-addon-code.md
#pragma once
#include <QtGlobal>
#include <deque>
#include <vector>
namespace kgc::addon {
// 응답 없음 감시의 상태예요: 지켜봄 → 끊어 봄 → 맥박이 돌아오기를 기다림.
struct WatchState {
    enum class Phase { Watching, Probing, Waiting } phase = Phase::Watching;
    int candidate = -1;
    qint64 probeAtMs = 0;
    qint64 pulseAtProbeMs = 0;
};
enum class WatchAction { None, Interrupt, Clear, Blame, GiveUp };
struct WatchStepResult {
    WatchState next;
    WatchAction action = WatchAction::None;
    int candidate = -1;   // Interrupt·Blame·GiveUp·Clear의 대상
    int clear = -1;       // 이 걸음에서 먼저 풀 후보(앞 후보), 없으면 −1
};
WatchStepResult watchStep(const WatchState& state, qint64 nowMs, qint64 lastPulseMs, int candidates);
// 회차의 끊는 차례(add 차례의 번호): marked(맥박이 멈출 때 사건을 받던 엔진, 없으면 −1)가 있으면 먼저,
// 그다음 touchMs가 늦은 차례(−1 = 부른 적 없음), 같으면 add 차례
std::vector<int> probeOrder(const std::vector<qint64>& touchMs, int marked);
class BusyMeter {                     // GUI 바쁨: 지난 kGuiBusyWindow의 늦은 틱 비율
public:
    int tick(bool late);              // %, 창(400틱)이 차기 전에는 −1
private:
    std::deque<bool> window_;
    int late_ = 0;
};
}
