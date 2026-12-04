// [0.8.0 T17] specs/features/0.8.0-addon-code.md
#include <kgc/ui/RuntimePanelRegistry.h>
#include <kgc/ui/PanelProvider.h>
#include <kgc/ui/Errors.h>
#include <QtTest>
#include <functional>
using kgc::ui::RuntimePanelEntry;
using kgc::ui::RuntimePanelRegistry;
namespace {
// 창을 만들지 않고 부름만 적는 가짜 공급자예요(엔진·창 없이 등록부의 규칙만 봐요).
class FakeProvider : public kgc::ui::PanelProvider {
public:
    QStringList calls;
    QQuickWindow* panelWindow(const QString& id) override
    {
        calls.append("panelWindow " + id);
        return nullptr;
    }
    void releasePanel(const QString& id) override { calls.append("releasePanel " + id); }
};
RuntimePanelEntry entryA() { return {.id = "addon:a", .title = "A", .tint = "addon", .subtitle = "1.0.0 · X"}; }
RuntimePanelEntry entryB()
{
    return {.id = "addon:b", .title = "B", .tint = "addon", .hasItem = false, .detailPanel = "appSettings",
            .detailArg = "addons/b"};
}
RuntimePanelEntry entryC()
{
    return {.id = "addon:c", .title = "C", .statusText = "API 2.0 필요", .statusKind = "dim", .enabled = false};
}
RuntimePanelEntry entryB2()
{
    auto entry = entryB();
    entry.title = "B2";
    entry.statusKind = "error";
    entry.statusText = "Error";
    return entry;
}
// §10.17 표의 한 줄: 할 일, 그 뒤 행 id 차례, 그 뒤 사건이에요.
struct Step {
    const char* name;
    std::function<void()> act;
    QStringList rows;
    QStringList events;
};
// 지금 행의 id를 차례대로 읽어요.
QStringList rowIds(const RuntimePanelRegistry& registry)
{
    QStringList ids;
    for (int row = 0; row < registry.rowCount(); ++row)
        ids.append(registry.data(registry.index(row), registry.roleNames().key("id")).toString());
    return ids;
}
// 결과가 그 오류로 실패했는지 봐요.
bool failsWith(const kgc::app::errors::Result<void>& result, kgc::ui::UiError error)
{
    return !result.has_value() && result.error() == kgc::ui::make(error);
}
// 한 행의 역할 값을 이름으로 읽어요.
QString roleText(const RuntimePanelRegistry& registry, int row, const QByteArray& name)
{
    return registry.data(registry.index(row), registry.roleNames().key(name)).toString();
}
// P1~P10: 쪽 정하기, 더하기, 고치기, 차례 바꾸기예요(§10.17 표의 줄 그대로).
QList<Step> modelSteps(RuntimePanelRegistry& registry)
{
    const QStringList abc{"addon:a", "addon:b", "addon:c"};
    const QStringList cab{"addon:c", "addon:a", "addon:b"};
    return {
        {"P1", [&registry] { registry.setPage({"플러그인", QUrl("qrc:/kgc/icons/puzzle.svg"), "addon",
                                                QUrl("qrc:/qt/qml/Kgc/Addon/ui/AddonPageHeader.qml"),
                                                QUrl("qrc:/qt/qml/Kgc/Addon/ui/AddonPageEmpty.qml")});
                             QCOMPARE(registry.pageTitleKey(), QString("플러그인"));
                             QCOMPARE(registry.pageTint(), QString("addon")); },
         {}, {"pageChanged"}},
        {"P2", [&registry] { QVERIFY(registry.add(entryA()).has_value()); }, {"addon:a"}, {"rowsInserted 0-0"}},
        {"P3", [&registry] { QVERIFY(registry.add(entryB()).has_value()); QVERIFY(registry.add(entryC()).has_value()); },
         abc, {"rowsInserted 1-1", "rowsInserted 2-2"}},
        {"P4", [&registry] { QVERIFY(failsWith(registry.add(entryA()), kgc::ui::UiError::DuplicateId)); }, abc, {}},
        {"P5", [&registry] { QVERIFY(registry.update(entryB2()).has_value());
                             QCOMPARE(roleText(registry, 1, "title"), QString("B2"));
                             QCOMPARE(roleText(registry, 1, "statusKind"), QString("error")); },
         abc, {"dataChanged 1-1"}},
        {"P6", [&registry] { QVERIFY(failsWith(registry.update({.id = "addon:z"}), kgc::ui::UiError::UnknownId)); }, abc, {}},
        {"P7", [&registry] { registry.setOrder({"addon:c", "addon:x", "addon:a"}); }, cab, {"layoutChanged"}},
        {"P8", [&registry] { registry.setOrder({"addon:c", "addon:a"}); }, cab, {}},
        {"P9", [&registry] { registry.setOrder({}); }, cab, {}},
        {"P10", [&registry] { registry.setOrder({"addon:b", "addon:b", "addon:a"}); },
         {"addon:b", "addon:a", "addon:c"}, {"layoutChanged"}},
    };
}
}
class RuntimePanelsTest : public QObject {
    Q_OBJECT
private slots:
    /** T17: 둘째 쪽 등록부의 모델 규칙(더하기·고치기·차례·지우기·창 주고받기·떼기 요청이 먼저 처리됨)을 §10.17의 P0~P18 차례대로 확인해요.
     * 엔진을 만들지 않고 가짜 공급자로 봐요(앱 엔진 지킴은 앱 항목 B11·T35a ①이 봐요).
     */
    void test_T17_runtime_panels()
    {
        RuntimePanelRegistry registry(nullptr);
        FakeProvider provider;
        QStringList events;
        recordEvents(registry, events);
        // P0: 새 등록부는 비어 있고, 역할 이름은 UserRole+1부터 열두 개예요.
        const QList<QByteArray> names{"id", "title", "icon", "tint", "statusText", "statusKind", "enabled", "hasItem",
                                      "subtitle", "problemText", "detailPanel", "detailArg"};
        const auto roles = registry.roleNames();
        QCOMPARE(roles.size(), names.size());
        for (int i = 0; i < names.size(); ++i) QCOMPARE(roles.value(Qt::UserRole + 1 + i), names[i]);
        QCOMPARE(rowIds(registry), QStringList{});
        QCOMPARE(events, QStringList{});
        for (const auto& step : modelSteps(registry)) runStep(step, registry, events);
        checkWindows(registry, provider, events);
        const QStringList bac{"addon:b", "addon:a", "addon:c"};
        // P15: resetItem은 itemReset만 내고 차례는 그대로예요.
        runStep({"P15", [&registry] { registry.resetItem("addon:a"); }, bac, {"itemReset addon:a"}}, registry, events);
        // P16: 보이는 창이 없으면 그림 주소는 비어요.
        QVERIFY(registry.snapshot("addon:a").isEmpty());
        runStep({"P17", [&registry] { QVERIFY(registry.remove("addon:c").has_value()); }, {"addon:b", "addon:a"},
                 {"rowsRemoved 2-2", "removed addon:c"}}, registry, events);
        runStep({"P18", [&registry] { QVERIFY(failsWith(registry.remove("addon:c"), kgc::ui::UiError::UnknownId)); },
                 {"addon:b", "addon:a"}, {}}, registry, events);
    }
private:
    // 받은 신호를 §10.17의 사건 글로 적어요.
    static void recordEvents(RuntimePanelRegistry& registry, QStringList& events)
    {
        const auto range = [](const char* name, int first, int last) {
            return QString("%1 %2-%3").arg(QString::fromLatin1(name)).arg(first).arg(last);
        };
        connect(&registry, &QAbstractItemModel::rowsInserted, &registry,
                [&events, range](const QModelIndex&, int first, int last) { events.append(range("rowsInserted", first, last)); });
        connect(&registry, &QAbstractItemModel::rowsRemoved, &registry,
                [&events, range](const QModelIndex&, int first, int last) { events.append(range("rowsRemoved", first, last)); });
        connect(&registry, &QAbstractItemModel::dataChanged, &registry,
                [&events, range](const QModelIndex& from, const QModelIndex& to) {
                    events.append(range("dataChanged", from.row(), to.row()));
                });
        connect(&registry, &QAbstractItemModel::layoutChanged, &registry, [&events] { events.append("layoutChanged"); });
        connect(&registry, &RuntimePanelRegistry::removed, &registry, [&events](const QString& id) { events.append("removed " + id); });
        connect(&registry, &RuntimePanelRegistry::detachRequested, &registry,
                [&events](const QString& id) { events.append("detachRequested " + id); });
        connect(&registry, &RuntimePanelRegistry::itemReset, &registry, [&events](const QString& id) { events.append("itemReset " + id); });
        connect(&registry, &RuntimePanelRegistry::pageChanged, &registry, [&events] { events.append("pageChanged"); });
    }
    // 한 줄을 돌리고 그 줄의 사건과 행 차례를 견줘요.
    static void runStep(const Step& step, const RuntimePanelRegistry& registry, QStringList& events)
    {
        events.clear();
        step.act();
        QVERIFY2(events == step.events, qPrintable(QString("%1: %2").arg(step.name, events.join(", "))));
        QVERIFY2(rowIds(registry) == step.rows, qPrintable(QString("%1: %2").arg(step.name, rowIds(registry).join(", "))));
    }
    // P11~P14: 창 주고받기와 떼기 요청이에요.
    static void checkWindows(RuntimePanelRegistry& registry, FakeProvider& provider, QStringList& events)
    {
        // P11: 공급자가 없으면 공급자를 부르지 않고 nullptr예요.
        QCOMPARE(registry.window("addon:a"), nullptr);
        // P12: hasItem 거짓(b)과 모르는 id(q)는 공급자를 부르지 않아요.
        registry.setProvider(&provider);
        QCOMPARE(registry.window("addon:a"), nullptr);
        QCOMPARE(registry.window("addon:b"), nullptr);
        QCOMPARE(registry.window("addon:q"), nullptr);
        QCOMPARE(provider.calls, QStringList{"panelWindow addon:a"});
        // P13: release는 모르는 id도 공급자에 늘 넘겨요.
        provider.calls.clear();
        registry.release("addon:a");
        registry.release("addon:q");
        QCOMPARE(provider.calls, (QStringList{"releasePanel addon:a", "releasePanel addon:q"}));
        // P14: detach가 돌아오기 전에 detachRequested 처리기가 끝나고, 공급자는 불리지 않아요.
        provider.calls.clear();
        events.clear();
        QStringList order;
        const auto handler = connect(&registry, &RuntimePanelRegistry::detachRequested, &registry,
                                     [&order](const QString& id) { order.append("처리기 " + id); });
        registry.detach("addon:a");
        order.append("끝");
        disconnect(handler);
        QCOMPARE(order, (QStringList{"처리기 addon:a", "끝"}));
        QCOMPARE(events, QStringList{"detachRequested addon:a"});
        QCOMPARE(provider.calls, QStringList{});
    }
};
QTEST_GUILESS_MAIN(RuntimePanelsTest)
#include "test_T17_runtime_panels.moc"
