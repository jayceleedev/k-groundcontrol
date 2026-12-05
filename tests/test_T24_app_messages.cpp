// [0.8.0 T24] specs/features/0.8.0-addon-code.md
#include <kgc/vehicle/states/AppMessages.h>
#include <QtTest>
class AppMessagesTest : public QObject {
    Q_OBJECT
private slots:
    /** T24: 앱이 읽는 스트림은 열넷(22 PARAM_VALUE 포함)이고 오름차순·겹침 없이 이 번호들이며, 두 번 불러도 같은 목록(같은 주소)이에요. */
    void test_T24_app_read_message_ids()
    {
        const QList<std::uint32_t> expected{0, 1, 22, 24, 30, 33, 42, 46, 87, 148, 242, 245, 253, 360};
        const auto& ids = kgc::vehicle::states::appReadMessageIds();
        QCOMPARE(ids, expected);
        QCOMPARE(ids.size(), 14);
        for (qsizetype index = 1; index < ids.size(); ++index) QVERIFY(ids[index - 1] < ids[index]);
        QCOMPARE(&kgc::vehicle::states::appReadMessageIds(), &ids);
    }
};
QTEST_APPLESS_MAIN(AppMessagesTest)
#include "test_T24_app_messages.moc"
