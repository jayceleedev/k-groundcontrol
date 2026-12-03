// [0.8.0 T8] specs/features/0.8.0-addon-code.md
#include "updaters/ComponentsUpdater.h"
#include <QtTest>
using kgc::vehicle::states::ComponentsBundle;
namespace {
// 표 §10.8의 한 줄이에요: 부름(see는 compid·type·시각, expire는 시각만), 돌려줌, 그 뒤 묶음.
struct Step {
    const char* name;
    enum Kind { None, See, Expire } kind;
    int compid;
    int type;
    qint64 nowMs;
    bool returned;
    QList<int> compids;
    QList<int> types;
    QList<qint64> seenMs;
};
const QList<Step>& steps()
{
    static const QList<Step> table = {
        {"C0", Step::None, 0, 0, 0, false, {}, {}, {}},
        {"C1", Step::See, 154, 26, 1000, true, {154}, {26}, {1000}},
        {"C2", Step::See, 100, 30, 1200, true, {100, 154}, {30, 26}, {1200, 1000}},
        {"C3", Step::See, 154, 26, 2000, false, {100, 154}, {30, 26}, {1200, 2000}},
        {"C4", Step::See, 191, 18, 2500, true, {100, 154, 191}, {30, 26, 18}, {1200, 2000, 2500}},
        {"C5", Step::See, 154, 27, 3000, true, {100, 154, 191}, {30, 27, 18}, {1200, 3000, 2500}},
        {"C6", Step::Expire, 0, 0, 6200, false, {100, 154, 191}, {30, 27, 18}, {1200, 3000, 2500}},
        {"C7", Step::Expire, 0, 0, 6201, true, {154, 191}, {27, 18}, {3000, 2500}},
        {"C8", Step::Expire, 0, 0, 8000, true, {154}, {27}, {3000}},
        {"C9", Step::See, 191, 18, 8100, true, {154, 191}, {27, 18}, {3000, 8100}},
        {"C10", Step::Expire, 0, 0, 8001, true, {191}, {18}, {8100}},
        {"C11", Step::Expire, 0, 0, 8200, false, {191}, {18}, {8100}},
        {"C12", Step::See, 0, 6, 8300, true, {0, 191}, {6, 18}, {8300, 8100}},
        {"C13", Step::See, 255, 6, 8300, true, {0, 191, 255}, {6, 18, 6}, {8300, 8100, 8300}},
    };
    return table;
}
bool apply(ComponentsBundle& bundle, const Step& step)
{
    if (step.kind == Step::See)
        return kgc::vehicle::states::seeComponent(bundle, step.compid, step.type, step.nowMs);
    if (step.kind == Step::Expire) return kgc::vehicle::states::expireComponents(bundle, step.nowMs);
    return false;
}
}
class ComponentsTest : public QObject {
    Q_OBJECT
private slots:
    void test_T8_components_data()
    {
        QTest::addColumn<int>("last");
        for (int index = 0; index < steps().size(); ++index) QTest::newRow(steps()[index].name) << index;
    }
    /** T8: 컴포넌트 목록은 새 compid를 오름차순 자리에 넣고, type이 바뀐 때만 알리며, 5초(5000 ms)를 넘긴 것만 한꺼번에 빼요.
     *  표 §10.8의 줄을 새 묶음에 처음부터 차례로 부르고, 그 줄의 돌려줌과 그 뒤 묶음을 봐요. */
    void test_T8_components()
    {
        QFETCH(int, last);
        ComponentsBundle bundle;
        bool returned = false;
        for (int index = 0; index <= last; ++index) returned = apply(bundle, steps()[index]);
        const auto& expected = steps()[last];
        if (expected.kind != Step::None) QCOMPARE(returned, expected.returned);
        QCOMPARE(bundle.compids, expected.compids);
        QCOMPARE(bundle.types, expected.types);
        QCOMPARE(bundle.seenMs, expected.seenMs);
    }
};
QTEST_APPLESS_MAIN(ComponentsTest)
#include "test_T8_components.moc"
