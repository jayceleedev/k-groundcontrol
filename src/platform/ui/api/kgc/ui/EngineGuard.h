// [0.8.0 2.5.1] specs/features/0.8.0-addon-code.md
#pragma once
#include <QQmlEngine>
namespace kgc::ui {
/** 앱 엔진을 표시해 두어 앱의 형 있는 싱글턴이 그 엔진에서만 생기게 해요.
 * 입력: 앱 엔진이에요. Composition이 어떤 QML도 돌기 전에 GUI 스레드에서 한 번 불러요.
 * 출력: 없음. 그 뒤 isAppEngine이 이 엔진에서만 참이에요.
 * 실패: 두 번 부르면 프로그래밍 오류로 멈춰요(Q_ASSERT).
 */
void markAppEngine(QQmlEngine& engine);
/** 그 엔진이 표시한 앱 엔진인지 알려줘요.
 * 입력: 엔진(nullptr도 받아요)이에요.
 * 출력: 표시한 엔진일 때만 참이에요.
 * 실패: nullptr이나 아직 아무 엔진도 표시하지 않았으면 거짓이에요.
 */
bool isAppEngine(const QQmlEngine* engine);
/** 형 있는 싱글턴의 create()가 앱 엔진에서만 객체를 내주게 해요(플러그인 엔진에서는 null).
 * 입력: Qt가 create()에 넘긴 엔진과 C++가 만든 객체예요.
 * 출력: 앱 엔진이면 C++ 소유로 둔 그 객체, 아니면 nullptr이에요.
 * 실패: 앱 엔진인데 객체가 없거나 다른 스레드의 객체면 프로그래밍 오류로 멈춰요(Q_ASSERT).
 */
template <class T> T* appEngineOnly(QQmlEngine* engine, T* instance)
{
    if (!isAppEngine(engine)) return nullptr;
    Q_ASSERT(instance && instance->thread() == engine->thread());
    QQmlEngine::setObjectOwnership(instance, QQmlEngine::CppOwnership);
    return instance;
}
}
