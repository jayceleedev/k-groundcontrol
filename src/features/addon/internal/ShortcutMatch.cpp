// [0.8.0 4.6] specs/features/0.8.0-addon-code.md
#include "ShortcutMatch.h"
#include <QGuiApplication>
#include <QObject>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QWindow>
// Qt Quick이 내보내지만 어느 헤더에도 선언하지 않은 두 함수예요(qtdeclarative v6.12.0 src/quick/util/qquickshortcut.cpp:84-97).
// Qt 자신도 qtquicktemplates2plugin.cpp에서 같은 꼴로 선언해 써요. 이 저장소에서 이 이름이 나오는 곳은 이 파일뿐이에요(검사 qt_private).
// Qt를 올릴 때마다 두 함수, QtQuick.Templates가 자기 판정(QQuickShortcutContext::matcher)을 까는 자리,
// Action·단추가 넘기는 판정을 다시 읽어요.
typedef bool (*ContextMatcher)(QObject*, Qt::ShortcutContext);
Q_DECL_IMPORT ContextMatcher qt_quick_shortcut_context_matcher();
Q_DECL_IMPORT void qt_quick_set_shortcut_context_matcher(ContextMatcher matcher);
namespace kgc::addon {
namespace {
// 감싸기 전에 깔려 있던 판정(보통 QtQuick.Templates의 것)과 플러그인 엔진을 가리는 함수예요. GUI 스레드만 써요.
ContextMatcher previousMatcher = nullptr;
std::function<bool(const QQmlEngine* engine)> pluginEngineTest;

// 객체에서 부모로 올라가며 처음 만나는 창이에요. Qt Quick 항목이면 그 항목이 놓인 창이에요.
QWindow* shortcutOwnWindow(QObject* object)
{
    for (QObject* at = object; at; at = at->parent()) {
        if (at->isWindowType()) return static_cast<QWindow*>(at);
        if (auto* item = qobject_cast<QQuickItem*>(at)) return item->window();
    }
    return nullptr;
}

// 플러그인의 단축키는 자기 창에 초점이 있고 WindowShortcut일 때만 원래 판정에 맡겨요. 자식 창의 isActive()는
// 부모 창을 따르므로 원래 판정만으로는 앱에 초점이 있을 때도 플러그인 단축키가 살아요.
bool addonShortcutMatcher(QObject* object, Qt::ShortcutContext context)
{
    const QQmlEngine* engine = qmlEngine(object);
    const bool plugin = engine && pluginEngineTest && pluginEngineTest(engine);
    QWindow* own = plugin ? shortcutOwnWindow(object) : nullptr;
    const bool focused = own && QGuiApplication::focusWindow() == own;
    if (shortcutDecision(plugin, context, focused) != ShortcutDecision::Delegate) return false;
    return previousMatcher && previousMatcher(object, context);
}
}

ShortcutDecision shortcutDecision(bool pluginObject, Qt::ShortcutContext context, bool ownWindowFocused)
{
    // 앱 단축키는 앱·플러그인 어느 창에 초점이 있어도 살아요.
    if (!pluginObject) return ShortcutDecision::Delegate;
    // 플러그인 단축키는 자기 창에 초점이 있을 때 그 창 안에서만 맞아요(ApplicationShortcut도 막음).
    if (context != Qt::WindowShortcut) return ShortcutDecision::NoMatch;
    return ownWindowFocused ? ShortcutDecision::Delegate : ShortcutDecision::NoMatch;
}

void ensureShortcutMatch(std::function<bool(const QQmlEngine* engine)> isPluginEngine)
{
    // QQuickShortcut은 addShortcut 때 판정을 복사하므로, 플러그인 단축키가 생기기 전(엔진의 첫 QML 전)에 깔아요.
    // 셸 창이 Controls를 불러 Templates가 제 판정을 깐 뒤라 그것을 감싸요. Templates는 프로세스에 한 번만 깔아요.
    pluginEngineTest = std::move(isPluginEngine);
    const ContextMatcher current = qt_quick_shortcut_context_matcher();
    if (current == &addonShortcutMatcher) return;
    previousMatcher = current;
    qt_quick_set_shortcut_context_matcher(&addonShortcutMatcher);
}

void dropShortcutMatch()
{
    // 이미 등록된 단축키는 우리 판정을 복사해 두었어요. 엔진 판별을 비워 모두 원래 판정으로 넘기게 해요.
    pluginEngineTest = nullptr;
    if (previousMatcher && qt_quick_shortcut_context_matcher() == &addonShortcutMatcher)
        qt_quick_set_shortcut_context_matcher(previousMatcher);
}
}
