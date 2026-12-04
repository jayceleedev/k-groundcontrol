// [0.8.0 4.6] specs/features/0.8.0-addon-code.md
#pragma once
#include <qnamespace.h>
namespace kgc::addon {
// 단축키 판정: Delegate = Qt Controls의 원래 판정에 맡김, NoMatch = 맞지 않음.
enum class ShortcutDecision { Delegate, NoMatch };
ShortcutDecision shortcutDecision(bool pluginObject, Qt::ShortcutContext context, bool ownWindowFocused);
}
