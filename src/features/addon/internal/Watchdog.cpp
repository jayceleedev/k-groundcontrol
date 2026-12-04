// [0.8.0 4.7] specs/features/0.8.0-addon-code.md
#include "Watchdog.h"
#include "Constants.h"
#include "WatchStep.h"
#include <kgc/app/scheduler/Scheduler.h>
#include <QMutex>
#include <QMutexLocker>
#include <QQmlEngine>
#include <QThread>
#include <atomic>
#include <chrono>
#include <vector>
namespace kgc::addon {
namespace {
// 감시하는 엔진 하나예요. touchMs는 마지막으로 그 플러그인 코드를 부른 때(−1 = 아직 없음)예요.
struct WatchEntry {
    QString id;
    QQmlEngine* engine = nullptr;
    qint64 touchMs = -1;
};
}

struct Watchdog::Private {
    QThread thread;
    QObject* worker = nullptr;              // 감시 스레드에 사는 작업 문맥
    std::atomic<qint64> lastPulse{0};       // GUI 스레드가 쓰고 감시 스레드가 읽어요
    // 지금 사건을 받는 플러그인 엔진(창 지킴 G0)이에요. GUI 스레드만 쓰고, 감시 스레드는 값만 견주고 따라가지 않아요.
    std::atomic<const QQmlEngine*> delivering{nullptr};
    bool started = false;
    // 아래는 모두 mutex 아래예요: GUI 스레드의 add·remove·touch와 감시 스레드의 걸음이 함께 만져요.
    QMutex mutex;
    std::vector<WatchEntry> entries;        // add 차례
    std::vector<WatchEntry> snapshot;       // 이 회차의 끊는 차례; remove된 자리는 engine이 null
    QString markedId;                       // 이 회차의 표시된 플러그인(맥박이 멈출 때 사건을 받던 엔진), 없으면 ""
    WatchState state;
    BusyMeter busy;
    qint64 busyLoggedMs = -1;

    void takeSnapshot()
    {
        std::vector<qint64> touches;
        touches.reserve(entries.size());
        int marked = -1;
        const QQmlEngine* receiving = delivering.load(std::memory_order_relaxed);
        for (const WatchEntry& entry : entries) {
            // 맥박이 멈춰 GUI 스레드가 서 있으므로 표시는 멈출 때 사건을 받던 객체의 플러그인 엔진이에요.
            if (receiving && entry.engine == receiving) marked = static_cast<int>(touches.size());
            touches.push_back(entry.touchMs);
        }
        markedId = marked >= 0 ? entries[static_cast<std::size_t>(marked)].id : QString();
        snapshot.clear();
        // 표시된 엔진을 먼저, 그다음 마지막으로 부른 차례로 끊어요(앱이 부르지 않는 플러그인의 멈춤을 남 탓으로 돌리지 않게).
        for (const int index : probeOrder(touches, marked)) snapshot.push_back(entries[static_cast<std::size_t>(index)]);
    }

    void interrupt(int index, bool on)
    {
        if (index < 0 || index >= static_cast<int>(snapshot.size())) return;
        // remove가 비운 자리는 엔진이 이미 지워졌을 수 있어 아무것도 하지 않아요(시간만 흘러요).
        if (QQmlEngine* engine = snapshot[static_cast<std::size_t>(index)].engine) engine->setInterrupted(on);
    }

    QString idAt(int index) const
    {
        if (index < 0 || index >= static_cast<int>(snapshot.size())) return {};
        return snapshot[static_cast<std::size_t>(index)].id;
    }

    void step(Watchdog* owner)
    {
        const qint64 now = nowMs();
        const qint64 pulse = lastPulse.load();
        QMutexLocker lock(&mutex);
        const bool watching = state.phase == WatchState::Phase::Watching;
        const int candidates = static_cast<int>(watching ? entries.size() : snapshot.size());
        const WatchStepResult result = watchStep(state, now, pulse, candidates);
        if (watching && result.next.phase == WatchState::Phase::Probing) takeSnapshot();
        const qint64 stallMs = now - result.next.pulseAtProbeMs;
        state = result.next;
        interrupt(result.clear, false);
        switch (result.action) {
        case WatchAction::Interrupt: interrupt(result.candidate, true); break;
        // 시그널은 감시 스레드에서 나가므로 GUI 쪽 받는 객체에는 큐로 닿아요.
        case WatchAction::Blame: emit owner->blamed(idAt(result.candidate), stallMs); break;
        // 끊을 수 없는 멈춤: 표시된 플러그인이 있으면 맥박이 돌아온 뒤 그것을 멈추고, 없으면 탓하지 않아요.
        case WatchAction::GiveUp:
            if (!markedId.isEmpty()) emit owner->uninterruptible(markedId, result.next.pulseAtProbeMs);
            else emit owner->unattributed(stallMs);
            break;
        default: break;
        }
        if (pulse == 0) return;
        const int share = busy.tick(now - pulse > kGuiLateAge.count());
        if (share > kGuiBusyShare && (busyLoggedMs < 0 || now - busyLoggedMs >= kGuiBusyLogPeriod.count())) {
            busyLoggedMs = now;
            emit owner->guiBusy(share);
        }
    }
};

Watchdog::Watchdog(kgc::app::scheduler::Scheduler& scheduler, QObject* parent)
    : QObject(parent), d_(std::make_unique<Private>())
{
    d_->thread.setObjectName(QStringLiteral("addonWatchdog"));
    d_->worker = new QObject;
    d_->worker->moveToThread(&d_->thread);
    d_->thread.start();
    scheduler.registerTask(QStringLiteral("addonPulse"), kWatchPulse, this, this, [this] {
        d_->lastPulse.store(nowMs());
        if (!d_->started) {
            d_->started = true;
            emit started();
        }
        emit pulsed();
    });
    scheduler.registerTask(QStringLiteral("addonWatchdog"), kWatchTick, d_->worker, d_->worker, [this] { d_->step(this); });
}

Watchdog::~Watchdog()
{
    // 작업 문맥을 제 스레드에서 지워 그 안의 타이머가 제 스레드에서 멈추게 한 뒤 스레드를 끝내요.
    QObject* worker = d_->worker;
    QMetaObject::invokeMethod(worker, [worker] { delete worker; }, Qt::BlockingQueuedConnection);
    d_->thread.quit();
    d_->thread.wait();
}

void Watchdog::add(const QString& id, QQmlEngine* engine)
{
    QMutexLocker lock(&d_->mutex);
    d_->entries.push_back({id, engine, -1});
}

void Watchdog::remove(const QString& id)
{
    QMutexLocker lock(&d_->mutex);
    std::erase_if(d_->entries, [&id](const WatchEntry& entry) { return entry.id == id; });
    for (WatchEntry& entry : d_->snapshot) {
        if (entry.id == id) entry.engine = nullptr;
    }
}

void Watchdog::touch(const QString& id)
{
    const qint64 now = nowMs();
    QMutexLocker lock(&d_->mutex);
    for (WatchEntry& entry : d_->entries) {
        if (entry.id == id) entry.touchMs = now;
    }
}

void Watchdog::noteDelivery(const QQmlEngine* engine) { d_->delivering.store(engine, std::memory_order_relaxed); }

qint64 Watchdog::nowMs()
{
    // 두 스레드가 같은 시계를 읽어요. 첫 맥박 전의 0과 헷갈리지 않게 1부터 세요.
    const auto since = std::chrono::steady_clock::now().time_since_epoch();
    return std::chrono::duration_cast<std::chrono::milliseconds>(since).count() + 1;
}
}
