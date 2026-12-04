// [0.8.0 2.5.1] specs/features/0.8.0-addon-code.md
#include <kgc/ui/EngineGuard.h>
namespace kgc::ui {
namespace {
// 표시한 앱 엔진 하나예요. GUI 스레드에서만 읽고 써서 잠금이 필요 없어요.
const QQmlEngine* markedEngine = nullptr;
}
void markAppEngine(QQmlEngine& engine)
{
    Q_ASSERT_X(!markedEngine, "markAppEngine", "app engine marked twice");
    markedEngine = &engine;
}
bool isAppEngine(const QQmlEngine* engine) { return engine && engine == markedEngine; }
}
