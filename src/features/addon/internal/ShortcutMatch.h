// [0.8.0 4.6] specs/features/0.8.0-addon-code.md
#pragma once
#include <functional>
#include <qnamespace.h>
class QQmlEngine;
namespace kgc::addon {
// 단축키 판정: Delegate = Qt Controls의 원래 판정에 맡김, NoMatch = 맞지 않음.
enum class ShortcutDecision { Delegate, NoMatch };
ShortcutDecision shortcutDecision(bool pluginObject, Qt::ShortcutContext context, bool ownWindowFocused);
// Qt Quick의 단축키 판정을 감싸 깔아요(엔진을 만들 때마다 E9; 이미 감쌌으면 판정 함수만 바꿔요).
void ensureShortcutMatch(std::function<bool(const QQmlEngine* engine)> isPluginEngine);
// 감싸기를 풀어요(앱 끝). 이미 복사된 판정은 모든 객체를 앱 객체처럼 원래 판정에 넘겨요.
void dropShortcutMatch();
}
