// [0.8.0 T16] specs/features/0.8.0-addon-code.md
#include "ShortcutMatch.h"
#include "WindowGuard.h"
#include <QtTest>
#include <vector>
using namespace kgc::addon;
using Action = PanelGuardAction;
namespace {
// 패널 창 사건 열의 한 걸음이에요. 같은 묶음(점 앞 이름)의 앞 걸음이 lastPress를 남겨요.
struct GuardRow { const char* id; PanelInput input; qint64 now; Qt::WindowModality modality; qint64 lastPress; Action action; };
const std::vector<GuardRow> kRows{
    {"f1.1", PanelInput::Activated, 5000, Qt::NonModal, -1, Action::GiveBackFocus},
    {"f2.1", PanelInput::Press, 1000, Qt::NonModal, -1, Action::NotePress},
    {"f2.2", PanelInput::Activated, 1010, Qt::NonModal, 1000, Action::None},
    {"f3.1", PanelInput::Press, 1000, Qt::NonModal, -1, Action::NotePress},
    {"f3.2", PanelInput::Activated, 1299, Qt::NonModal, 1000, Action::None},
    {"f3.3", PanelInput::Activated, 1300, Qt::NonModal, 1000, Action::GiveBackFocus},
    {"f4.1", PanelInput::Press, 1000, Qt::NonModal, -1, Action::NotePress},
    {"f4.2", PanelInput::Activated, 1301, Qt::NonModal, 1000, Action::GiveBackFocus},
    {"f5.1", PanelInput::Press, 1000, Qt::NonModal, -1, Action::NotePress},
    {"f5.2", PanelInput::Activated, 1050, Qt::NonModal, 1000, Action::None},
    {"f5.3", PanelInput::Activated, 9000, Qt::NonModal, 1000, Action::GiveBackFocus},
    {"f6.1", PanelInput::Press, 1000, Qt::NonModal, -1, Action::NotePress},
    {"f6.2", PanelInput::Activated, 999, Qt::NonModal, 1000, Action::GiveBackFocus},
    {"f7.1", PanelInput::Press, 1000, Qt::NonModal, -1, Action::NotePress},
    {"f7.2", PanelInput::Press, 4000, Qt::NonModal, 1000, Action::NotePress},
    {"f7.3", PanelInput::Activated, 4200, Qt::NonModal, 4000, Action::None},
    {"f8.1", PanelInput::Press, 1000, Qt::NonModal, -1, Action::NotePress},
    {"f8.2", PanelInput::Activated, 1000, Qt::NonModal, 1000, Action::None},
    {"m1.1", PanelInput::ModalityChanged, 0, Qt::ApplicationModal, -1, Action::MakeNonModal},
    {"m1.2", PanelInput::ModalityChanged, 0, Qt::NonModal, -1, Action::None},
    {"m2.1", PanelInput::ModalityChanged, 0, Qt::WindowModal, -1, Action::MakeNonModal},
    {"m3.1", PanelInput::ModalityChanged, 0, Qt::NonModal, -1, Action::None},
};
QByteArray groupOf(const char* id) { return QByteArray(id).split('.').first(); }
}
class WindowGuardsTest : public QObject {
    Q_OBJECT
private slots:
    void test_T16_panel_guard_data()
    {
        QTest::addColumn<int>("index");
        for (int i = 0; i < static_cast<int>(kRows.size()); ++i) QTest::newRow(kRows[i].id) << i;
    }
    /** T16: 패널 창 지킴 P1~P3 — 누름은 시각을 남기고, 누른 뒤 300 ms 안의 활성화는 두며, 300 ms 이상·누름 없음·시계가
     *  거꾸로 간 활성화는 초점을 셸 창에 돌려주고, 모달이 되면 비모달로 되돌려요(f1.1~f8.2, m1.1~m3.1; 같은 묶음의 앞 걸음을 이어 받음). */
    void test_T16_panel_guard()
    {
        QFETCH(int, index);
        qint64 lastPress = -1;
        for (int i = 0; i < index; ++i) {
            const GuardRow& before = kRows[i];
            if (groupOf(before.id) != groupOf(kRows[index].id)) continue;
            if (panelGuardAction(before.input, before.now, lastPress, before.modality) == Action::NotePress) lastPress = before.now;
        }
        const GuardRow& row = kRows[index];
        QCOMPARE(lastPress, row.lastPress);
        QCOMPARE(panelGuardAction(row.input, row.now, lastPress, row.modality), row.action);
    }
    void test_T16_shortcut_data()
    {
        QTest::addColumn<bool>("pluginObject");
        QTest::addColumn<Qt::ShortcutContext>("context");
        QTest::addColumn<bool>("ownWindowFocused");
        QTest::addColumn<ShortcutDecision>("decision");
        QTest::newRow("k1") << false << Qt::WindowShortcut << false << ShortcutDecision::Delegate;
        QTest::newRow("k2") << false << Qt::ApplicationShortcut << false << ShortcutDecision::Delegate;
        QTest::newRow("k3") << false << Qt::WidgetShortcut << false << ShortcutDecision::Delegate;
        QTest::newRow("k4") << false << Qt::WidgetWithChildrenShortcut << false << ShortcutDecision::Delegate;
        QTest::newRow("k5") << true << Qt::WindowShortcut << false << ShortcutDecision::NoMatch;
        QTest::newRow("k6") << true << Qt::WindowShortcut << true << ShortcutDecision::Delegate;
        QTest::newRow("k7") << true << Qt::ApplicationShortcut << false << ShortcutDecision::NoMatch;
        QTest::newRow("k8") << true << Qt::ApplicationShortcut << true << ShortcutDecision::NoMatch;
        QTest::newRow("k9") << true << Qt::WidgetShortcut << false << ShortcutDecision::NoMatch;
        QTest::newRow("k10") << true << Qt::WidgetShortcut << true << ShortcutDecision::NoMatch;
        QTest::newRow("k11") << true << Qt::WidgetWithChildrenShortcut << false << ShortcutDecision::NoMatch;
        QTest::newRow("k12") << true << Qt::WidgetWithChildrenShortcut << true << ShortcutDecision::NoMatch;
    }
    /** T16: 단축키 K1~K4 — 앱 객체는 Qt의 판정에 그대로 맡기고, 플러그인 객체는 Window 문맥이고 자기 창에 초점이 있을 때만
     *  맡기며 그 밖은 맞지 않음이에요(k1~k12; 앱 객체의 "–"는 거짓). */
    void test_T16_shortcut()
    {
        QFETCH(bool, pluginObject);
        QFETCH(Qt::ShortcutContext, context);
        QFETCH(bool, ownWindowFocused);
        QFETCH(ShortcutDecision, decision);
        QCOMPARE(shortcutDecision(pluginObject, context, ownWindowFocused), decision);
    }
};
QTEST_APPLESS_MAIN(WindowGuardsTest)
#include "test_T16_window_guards.moc"
