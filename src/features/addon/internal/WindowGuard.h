// [0.8.0 T35d] specs/features/0.8.0-addon.md
// [0.8.0 4.5] specs/features/0.8.0-addon-code.md
#pragma once
#include <QHash>
#include <QObject>
#include <QPointer>
#include <QQuickWindow>
#include <QString>
#include <QUrl>
#include <QtGlobal>
#include <functional>
#include <qnamespace.h>
class QQmlEngine;
namespace kgc::addon {
// 패널 창이 받은 사건 가운데 지킴이 보는 셋이에요.
enum class PanelInput { Press, Activated, ModalityChanged };
enum class PanelGuardAction { None, NotePress, GiveBackFocus, MakeNonModal };
PanelGuardAction panelGuardAction(PanelInput event, qint64 nowMs, qint64 lastPressMs, Qt::WindowModality modality);
// 앱 전체의 사건 거르개예요: 플러그인 엔진이 띄운 창을 숨기고 그 플러그인을 멈추고, 패널 창의 초점·모달을 지키며,
// 사건마다 받는 플러그인을 감시에 알리고, file: 주소는 폴더만 열고, 가로채기가 막아 돌린 qrc: 주소는 버려요(플러그인을 켰을 때만 있어요).
class WindowGuard : public QObject {
    Q_OBJECT
public:
    using PluginOf = std::function<QString(const QQmlEngine* engine)>;                                // "" = 앱 엔진·모름
    using Report = std::function<void(const QString& id, const QString& kind, const QString& text)>;   // GUI 스레드
    using StopWindow = std::function<void(const QString& id)>;                                       // GUI 스레드, G1이 큐로 부름
    using Delivering = std::function<void(const QQmlEngine* engine)>;                                // GUI 스레드, 사건마다(G0)
    WindowGuard(PluginOf pluginOf, Report report, StopWindow stopWindow, Delivering delivering, QObject* parent);
    ~WindowGuard() override;   // install이 건 file·qrc 처리기를 먼저 떼요
    void install();            // 거르개, file·qrc 처리기, 초점 연결
    void uninstall();          // 초점 연결과 거르개만 거꾸로 떼요. 처리기는 앱 끝에 플러그인이 모두 멈출 때까지 남아요
    void notePanelWindow(const QString& id, QQuickWindow* window, const QQmlEngine* engine);
    void forgetPanelWindow(QQuickWindow* window);
    void setPluginFolders(const QHash<QString, QString>& folderToId);   // canonical folder → id
public slots:
    void openFileUrl(const QUrl& url);
    void openQrcUrl(const QUrl& url);
protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
private:
    struct Panel { QString id; QPointer<QQuickWindow> window; const QQmlEngine* engine = nullptr; qint64 lastPressMs = -1; bool stolen = false; };   // stolen: G3 G3b
    const QQmlEngine* receiverEngine(QObject* watched, const Panel* panel) const;   // G0
    void refuseWindow(QWindow* window);                                              // G1
    bool guardPanel(Panel& panel, QEvent* event);                                    // G2 G3b
    bool keepShellFocus(QObject* watched);                                           // G3a
    void focusChanged(QWindow* window);                                              // G3
    bool dropShortcut(QObject* watched) const;                                       // G6
    PluginOf pluginOf_;
    Report report_;
    StopWindow stopWindow_;
    Delivering delivering_;
    QHash<QWindow*, Panel> panels_;
    QHash<QString, QString> folders_;
    bool installed_ = false;
    bool urlHandlers_ = false;   // install이 file·qrc 처리기를 걸었어요(소멸자가 남의 처리기를 떼지 않게)
};
}
