// [0.8.0 T35d] specs/features/0.8.0-addon.md
// [0.8.0 4.5] specs/features/0.8.0-addon-code.md
#include "WindowGuard.h"
#include "ConsoleTap.h"
#include "Constants.h"
#include "Events.h"
#include "UrlPolicy.h"
#include "Watchdog.h"
#include <kgc/addon/ModuleId.h>
#include <kgc/app/log/Log.h>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QEvent>
#include <QFileInfo>
#include <QGuiApplication>
#include <QQmlEngine>
#include <QQuickItem>
namespace kgc::addon {
namespace {
// 객체에서 부모로 올라가며 처음 만나는 창이에요. Qt Quick 항목이면 그 항목이 놓인 창이에요(단축키 ShortcutMatch와 같은 규칙).
QWindow* guardOwnWindow(QObject* object)
{
    for (QObject* at = object; at; at = at->parent()) {
        if (at->isWindowType()) return static_cast<QWindow*>(at);
        if (auto* item = qobject_cast<QQuickItem*>(at)) return item->window();
    }
    return nullptr;
}
}

PanelGuardAction panelGuardAction(PanelInput event, qint64 nowMs, qint64 lastPressMs, Qt::WindowModality modality)
{
    switch (event) {
    case PanelInput::Press:
        return PanelGuardAction::NotePress;
    case PanelInput::Activated: {
        // 사용자가 패널 안을 막 눌렀을 때만 패널 창이 초점을 가져도 돼요. 시계가 거꾸로 가면 누름이 없던 것으로 봐요.
        const qint64 sincePress = nowMs - lastPressMs;
        const bool userGave = lastPressMs >= 0 && sincePress >= 0 && sincePress < kFocusPressWindow.count();
        return userGave ? PanelGuardAction::None : PanelGuardAction::GiveBackFocus;
    }
    case PanelInput::ModalityChanged:
        // 되돌린 뒤 오는 자기 신호(NonModal)는 그냥 지나가요.
        return modality != Qt::NonModal ? PanelGuardAction::MakeNonModal : PanelGuardAction::None;
    }
    return PanelGuardAction::None;
}

WindowGuard::WindowGuard(PluginOf pluginOf, Report report, StopWindow stopWindow, Delivering delivering, QObject* parent)
    : QObject(parent), pluginOf_(std::move(pluginOf)), report_(std::move(report)), stopWindow_(std::move(stopWindow)),
      delivering_(std::move(delivering))
{
}

WindowGuard::~WindowGuard()
{
    // file·qrc 처리기는 uninstall이 아니라 여기서 떼요. 앱 끝에 플러그인이 지워지며 돈 QML(onDestruction)의 Qt.openUrlExternally도
    // 처리기를 지나야 하므로 AddonHost가 모든 엔진을 멈춘 뒤 이 객체를 지워요. 지운 객체를 가리키지 않게 무엇보다 먼저 떼요.
    if (urlHandlers_) {
        QDesktopServices::unsetUrlHandler(QStringLiteral("qrc"));
        QDesktopServices::unsetUrlHandler(QStringLiteral("file"));
    }
    uninstall();
}

void WindowGuard::install()
{
    if (installed_) return;
    installed_ = true;
    urlHandlers_ = true;
    qApp->installEventFilter(this);
    QDesktopServices::setUrlHandler(QStringLiteral("file"), this, "openFileUrl");
    QDesktopServices::setUrlHandler(QStringLiteral("qrc"), this, "openQrcUrl");
    connect(qGuiApp, &QGuiApplication::focusWindowChanged, this, &WindowGuard::focusChanged);
}

void WindowGuard::uninstall()
{
    if (!installed_) return;
    installed_ = false;
    // 거르개·초점 연결만 install의 거꾸로 떼요. file·qrc 처리기는 소멸자가 떼요(앱 끝에 플러그인이 모두 멈춘 뒤).
    disconnect(qGuiApp, &QGuiApplication::focusWindowChanged, this, nullptr);
    qApp->removeEventFilter(this);
}

void WindowGuard::notePanelWindow(const QString& id, QQuickWindow* window, const QQmlEngine* engine)
{
    if (!window) return;
    panels_.insert(window, Panel{id, window, engine});
    // G4: 플러그인이 다시 보이기 전에 끝나도록 직접 연결로 곧바로 비모달로 되돌려요.
    connect(window, &QWindow::modalityChanged, this, [window](Qt::WindowModality modality) {
        if (panelGuardAction(PanelInput::ModalityChanged, 0, -1, modality) == PanelGuardAction::MakeNonModal)
            window->setModality(Qt::NonModal);
    }, Qt::DirectConnection);
    // 셸 창이 먼저 지워져 그 자식 창이 함께 지워져도 표에 남지 않게 해요(열쇠로만 써요).
    connect(window, &QObject::destroyed, this, [this, window] { panels_.remove(window); });
}

void WindowGuard::forgetPanelWindow(QQuickWindow* window)
{
    if (!window) return;
    panels_.remove(window);
    window->disconnect(this);
}

void WindowGuard::setPluginFolders(const QHash<QString, QString>& folderToId) { folders_ = folderToId; }

void WindowGuard::openFileUrl(const QUrl& url)
{
    // G5: 폴더는 다시 openUrl에 넘겨요(Qt가 처리기 안의 부름은 플랫폼으로 보내요). 파일은 열지 않아요.
    const QString path = url.toLocalFile();
    if (QFileInfo(path).isDir()) {
        QDesktopServices::openUrl(url);
        return;
    }
    KGC_LOG_WARN(kCategory, AddonEvent::FileOpenRefused, "File open refused: %1", path);
    const QString id = pluginOfFile(url.toString(), folders_);
    if (!id.isEmpty()) report_(id, QStringLiteral("runtime"), QStringLiteral("Opening files is not available to plugins: %1").arg(path));
}

void WindowGuard::openQrcUrl(const QUrl& url)
{
    // G5: 가로채기가 막아 돌린 주소(blockedRedirect)는 버리기만 해요. 그 문제와 로그는 가로채기가 이미 큐에 넣었어요: 엔진 객체가 살아 있는
    // 동안 GUI 스레드에서 남고, 다시 읽기의 멈춤은 엔진 객체를 지우기 전에 받아요. WorkerScript 멈춤은 엔진 객체를 붙잡아 두므로(park)
    // 그 보고가 다음 이벤트 고리 차례에 닿아요. 엔진 객체를 곧바로 지우는 멈춤(패널 닫기, 끄기, 응답 없음, 창, 앱 끝)에서는 지우며 돈
    // QML(onDestruction)이 연 주소의 보고가 닿기 전에 엔진 객체가 지워져 버려져요. 플랫폼에 넘기면 xdg-open(Windows는 셸)이 그 주소로 돌아요.
    // 플러그인이 그 모양의 주소를 글 그대로 열어도 문제 없이 버려져요(해는 없어요).
    // 다른 qrc: 주소는 다시 openUrl에 넘겨요: Qt가 처리기 안의 부름은 플랫폼으로 보내므로 처리기가 없을 때와 같아요.
    if (!blockedRedirect(url)) QDesktopServices::openUrl(url);
}

bool WindowGuard::eventFilter(QObject* watched, QEvent* event)
{
    Panel* panel = nullptr;
    if (watched->isWindowType() && !panels_.isEmpty()) {
        const auto found = panels_.find(static_cast<QWindow*>(watched));
        if (found != panels_.end()) panel = &found.value();
    }
    // G0: 맥박이 멈추면 감시가 이 표시의 플러그인부터 끊어 봐요. 거르지는 않아요.
    delivering_(receiverEngine(watched, panel));
    if (panel) return guardPanel(*panel, event);
    switch (event->type()) {
    case QEvent::Show:
        if (watched->isWindowType()) refuseWindow(static_cast<QWindow*>(watched));
        return false;
    case QEvent::FocusOut:
    case QEvent::WindowDeactivate:
    case QEvent::ActivationChange:
        return keepShellFocus(watched);
    case QEvent::Shortcut:
        return dropShortcut(watched);
    default:
        return false;
    }
}

const QQmlEngine* WindowGuard::receiverEngine(QObject* watched, const Panel* panel) const
{
    if (panel) return panel->engine;
    const QQmlEngine* engine = qmlEngine(watched);
    return engine && !pluginOf_(engine).isEmpty() ? engine : nullptr;
}

void WindowGuard::refuseWindow(QWindow* window)
{
    // G1: 플러그인 엔진의 창, 또는 패널 창에 전이 부모를 둔 창이에요. 패널 창은 C++이 만들어 qmlEngine이 없어요.
    QString id = pluginOf_(qmlEngine(window));
    if (id.isEmpty()) {
        const auto parent = panels_.constFind(window->transientParent());
        if (parent == panels_.constEnd()) return;
        id = parent->id;
    }
    report_(id, QStringLiteral("window"), QStringLiteral("Windows are not available to plugins: stopped"));
    KGC_LOG_WARN(kCategory, AddonEvent::PluginWindowRefused, "Plugin window refused: %1", id);
    // Qt는 Show 사건을 보낸 뒤에 플랫폼 창을 보이므로 거르개 안에서 숨기면 바깥 부름이 다시 보여요. 사건이 끝난 뒤 숨기고 멈춰요.
    // 멈춤이 엔진째 지우므로 그 창은 다시 보일 수 없고, 이미 멈춘 플러그인의 stop은 아무것도 하지 않아요.
    QMetaObject::invokeMethod(this, [this, shown = QPointer<QWindow>(window), id] {
        if (shown) shown->setVisible(false);
        stopWindow_(id);
    }, Qt::QueuedConnection);
}

bool WindowGuard::guardPanel(Panel& panel, QEvent* event)
{
    switch (event->type()) {
    case QEvent::MouseButtonPress:
    case QEvent::TouchBegin:
    case QEvent::TabletPress:
        // G2: 사용자가 패널 안을 눌렀어요. 이 누름 뒤의 초점과 글은 플러그인의 것이에요.
        // Windows는 같은 누름의 초점 바뀜을 누름보다 먼저 보내서(창 활성화가 마우스 사건보다 앞서요) G3이 이미 초점을
        // 셸 창에 돌려주기로 했을 수 있어요. 그래서 stolen이면 패널 창을 다시 활성화해요. 그 바뀜은 누름 뒤에 오므로 G3이 둬요.
        if (panelGuardAction(PanelInput::Press, Watchdog::nowMs(), panel.lastPressMs, Qt::NonModal) == PanelGuardAction::NotePress) {
            if (panel.stolen && panel.window) panel.window->requestActivate();
            panel.lastPressMs = Watchdog::nowMs();
            panel.stolen = false;
        }
        return false;
    case QEvent::KeyPress:
    case QEvent::KeyRelease:
    case QEvent::ShortcutOverride: {
        // G3b: 초점을 돌려주는 것은 창 시스템을 거쳐 늦어요. 그 사이 패널 창에 온 키는 셸 창으로 보내요.
        QWindow* shell = panel.window ? panel.window->parent() : nullptr;
        if (!panel.stolen || !shell) return false;
        QCoreApplication::sendEvent(shell, event);
        return true;
    }
    default:
        return false;
    }
}

bool WindowGuard::keepShellFocus(QObject* watched)
{
    // G3a: 누름 없이 패널 창이 초점을 가져갔을 때 셸 창의 초점 잃음을 삼켜요. 삼키지 않으면 Qt Quick이
    // 앱 단추의 누름을 놓아 길게 누르기가 다시 세요. Qt가 초점 창을 바꾼 뒤 앞 창에 이 사건을 보내요.
    const auto focused = panels_.constFind(QGuiApplication::focusWindow());
    if (focused == panels_.constEnd() || !focused->window || focused->window->parent() != watched) return false;
    const PanelGuardAction action = panelGuardAction(PanelInput::Activated, Watchdog::nowMs(), focused->lastPressMs, Qt::NonModal);
    return action == PanelGuardAction::GiveBackFocus;
}

void WindowGuard::focusChanged(QWindow* window)
{
    // G3: 패널 창이 누름 없이 초점을 얻으면 셸 창에 돌려주고, 돌려줄 때까지 그 창의 키를 셸 창으로 보내요.
    const auto found = panels_.find(window);
    if (found == panels_.end()) {
        for (Panel& panel : panels_) panel.stolen = false;
        return;
    }
    Panel& panel = found.value();
    const PanelGuardAction action = panelGuardAction(PanelInput::Activated, Watchdog::nowMs(), panel.lastPressMs, Qt::NonModal);
    QWindow* shell = window->parent();
    if (action != PanelGuardAction::GiveBackFocus || !shell) {
        panel.stolen = false;
        return;
    }
    panel.stolen = true;
    shell->requestActivate();
}

bool WindowGuard::dropShortcut(QObject* watched) const
{
    // G6: Controls의 Action·단추 & 줄임키는 단축키 판정 감싸기를 거치지 않아요. 플러그인 객체로 가는 단축키는
    // 그 객체의 창에 초점이 없으면 버려요.
    const QQmlEngine* engine = qmlEngine(watched);
    if (!engine || pluginOf_(engine).isEmpty()) return false;
    QWindow* own = guardOwnWindow(watched);
    return !own || QGuiApplication::focusWindow() != own;
}
}
