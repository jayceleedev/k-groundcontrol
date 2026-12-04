// [0.8.0 4.6] specs/features/0.8.0-addon-code.md
#include "ShortcutMatch.h"
namespace kgc::addon {
ShortcutDecision shortcutDecision(bool pluginObject, Qt::ShortcutContext context, bool ownWindowFocused)
{
    // 앱 단축키는 앱·플러그인 어느 창에 초점이 있어도 살아요.
    if (!pluginObject) return ShortcutDecision::Delegate;
    // 플러그인 단축키는 자기 창에 초점이 있을 때 그 창 안에서만 맞아요(ApplicationShortcut도 막음).
    if (context != Qt::WindowShortcut) return ShortcutDecision::NoMatch;
    return ownWindowFocused ? ShortcutDecision::Delegate : ShortcutDecision::NoMatch;
}
}
