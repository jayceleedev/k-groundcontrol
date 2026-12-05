// [0.0.1 T1] specs/features/0.0.1-shell.md
#include <kgc/app/log/Log.h>
#include <QLocale>
#include <QScopeGuard>
#include <QtTest>
using kgc::app::log::detail::formatMessage;

class LogFormatTest : public QObject {
    Q_OBJECT
private slots:
    /** 글과 수를 메시지의 자리에 차례대로 넣어요. */
    void test_log_format_values()
    {
        QCOMPARE(formatMessage("Link lost: %1, reconnecting in %2s", "COM7", 3), QString("Link lost: COM7, reconnecting in 3s"));
    }
    /** 값 안의 %2·%1은 뒤 값으로 바뀌지 않고 쓴 그대로 남아요(플러그인 파일 이름 같은 값). */
    void test_log_format_percent_in_value()
    {
        QCOMPARE(formatMessage("Plugin problem: %1, %2:%3, %4", "a", "Panel%2.qml", 13, "x%1"),
                 QString("Plugin problem: a, Panel%2.qml:13, x%1"));
    }
    /** 실수는 QString::arg가 쓰던 글 그대로예요. */
    void test_log_format_double()
    {
        QCOMPARE(formatMessage("%1", 2.5), QString("2.5"));
        QCOMPARE(formatMessage("%1", 0.1 + 0.2), QString("%1").arg(0.1 + 0.2));
    }
    /** 같은 번호의 자리가 여럿이면 모두 같은 값이 돼요. */
    void test_log_format_same_marker()
    {
        QCOMPARE(formatMessage("%1 and %1", "v"), QString("v and v"));
    }
    /** 값이 없으면 메시지를 그대로 써요(자리 표시가 있어도요). */
    void test_log_format_no_values()
    {
        QCOMPARE(formatMessage("Bot started"), QString("Bot started"));
        QCOMPARE(formatMessage("Left as %1"), QString("Left as %1"));
    }
    /** 로그가 넘기는 여러 형의 값 하나는 QString::arg(value)와 같은 글이 돼요. */
    void test_log_format_same_as_arg()
    {
        enum Plain { First = 7 };
        const QString pattern("x %1 y");
        QCOMPARE(formatMessage("x %1 y", qint64(-5)), pattern.arg(qint64(-5)));
        QCOMPARE(formatMessage("x %1 y", quint32(42)), pattern.arg(quint32(42)));
        QCOMPARE(formatMessage("x %1 y", qsizetype(9)), pattern.arg(qsizetype(9)));
        QCOMPARE(formatMessage("x %1 y", true), pattern.arg(true));
        QCOMPARE(formatMessage("x %1 y", First), pattern.arg(First));
        QCOMPARE(formatMessage("x %1 y", 1e-7), pattern.arg(1e-7));
        QCOMPARE(formatMessage("x %1 y", QStringLiteral("p%1q")), pattern.arg(QStringLiteral("p%1q")));
        QCOMPARE(formatMessage("x %1 y", QLatin1StringView("abc")), pattern.arg(QLatin1StringView("abc")));
        const char* text = "c-text";
        QCOMPARE(formatMessage("x %1 y", text), pattern.arg(text));
    }
    /** 로그 글은 어느 PC에서나 같아야 해서, 기본 지역 설정이 자리 구분(1.234)을 쓰는 곳이어도 수는 지역 설정 없이 써요. */
    void test_log_format_no_locale()
    {
        const QLocale previous;
        const auto restore = qScopeGuard([previous] { QLocale::setDefault(previous); });
        QLocale::setDefault(QLocale(QLocale::German, QLocale::Germany));
        QCOMPARE(formatMessage("%1", 1234), QString("1234"));
        QCOMPARE(formatMessage("%1", 12345.5), QString("%1").arg(12345.5));
    }
};
QTEST_GUILESS_MAIN(LogFormatTest)
#include "test_log_format.moc"
