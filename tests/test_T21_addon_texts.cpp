// [0.8.0 10.21] specs/features/0.8.0-addon-code.md
// [0.8.0 T21] specs/features/0.8.0-addon-code.md
#include <kgc/addon/Errors.h>
#include <QtTest>
using namespace kgc::addon;
using kgc::app::errors::ErrorCode;
using kgc::app::errors::ModuleId;
class AddonTextsTest : public QObject {
    Q_OBJECT
private slots:
    void test_T21_error_text_data();
    void test_T21_error_text();
};

void AddonTextsTest::test_T21_error_text_data()
{
    QTest::addColumn<int>("module");
    QTest::addColumn<int>("code");
    QTest::addColumn<QString>("detail");
    QTest::addColumn<QString>("expected");
    QTest::newRow("V97") << 116 << 1 << QString() << QStringLiteral("plugin.json 오류");
    QTest::newRow("V98") << 116 << 2 << QString() << QStringLiteral("파일 없음");
    QTest::newRow("V99") << 116 << 3 << QString() << QStringLiteral("폴더 이름과 id 다름");
    QTest::newRow("V100") << 116 << 4 << QString() << QStringLiteral("네이티브 코드");
    QTest::newRow("V101") << 116 << 5 << QString() << QStringLiteral("API %1 필요");
    QTest::newRow("V102") << 116 << 6 << QString() << QStringLiteral("불러오기 실패");
    QTest::newRow("V103") << 116 << 7 << QString() << QStringLiteral("잘못된 루트 형식");
    QTest::newRow("V104") << 116 << 8 << QString() << QStringLiteral("응답 없음");
    QTest::newRow("V105") << 116 << 9 << QString() << QStringLiteral("플러그인 기록 저장 안 됨");
    QTest::newRow("V106") << 116 << 10 << QString() << QStringLiteral("링크 포함");
    QTest::newRow("V107") << 116 << 11 << QString() << QStringLiteral("WorkerScript 사용 불가");
    QTest::newRow("V108") << 116 << 20 << QString() << QStringLiteral("앱이 거부");
    QTest::newRow("V109") << 116 << 21 << QString() << QStringLiteral("알 수 없는 기체");
    QTest::newRow("V110") << 116 << 22 << QString() << QStringLiteral("알 수 없는 컴포넌트");
    QTest::newRow("V111") << 116 << 23 << QString() << QStringLiteral("시동 중 사용 불가");
    QTest::newRow("V112") << 116 << 24 << QString() << QStringLiteral("작업 중");
    QTest::newRow("V113") << 116 << 25 << QString() << QStringLiteral("알 수 없는 모드");
    QTest::newRow("V114") << 116 << 26 << QString() << QStringLiteral("착륙 상태에서만 선택 가능한 모드");
    QTest::newRow("V115") << 116 << 27 << QString() << QStringLiteral("허용되지 않는 메시지");
    QTest::newRow("V116") << 116 << 28 << QString() << QStringLiteral("잘못된 메시지 필드");
    QTest::newRow("V117") << 116 << 29 << QString() << QStringLiteral("요청 횟수 초과");
    QTest::newRow("V118") << 116 << 30 << QString() << QStringLiteral("알 수 없는 파라미터");
    QTest::newRow("V119") << 116 << 31 << QString() << QStringLiteral("파라미터 쓰기 실패");
    QTest::newRow("V120") << 116 << 32 << QString() << QStringLiteral("알 수 없는 명령");
    QTest::newRow("V137") << 115 << 1 << QString() << QString();
    QTest::newRow("V138") << 116 << 12 << QString() << QString();
    QTest::newRow("V139") << 116 << 5 << QStringLiteral("2.0") << QStringLiteral("API 2.0 필요");
}

/** T21(0.8.0·0.8.1): errorText가 오류 1~11과 보내기 거절 20~32의 글을 내고, 다른 모듈과 모르는 번호는 빈 글, 세부가 있으면
 *  %1을 한 번 채우는지 봐요(§10.21 V97~V120·V137~V139). */
void AddonTextsTest::test_T21_error_text()
{
    QFETCH(int, module);
    QFETCH(int, code);
    QFETCH(QString, detail);
    QFETCH(QString, expected);
    const ErrorCode error{ModuleId{static_cast<std::uint16_t>(module)}, static_cast<std::uint16_t>(code)};
    QCOMPARE(errorText(error, detail), expected);
}

QTEST_APPLESS_MAIN(AddonTextsTest)
#include "test_T21_addon_texts.moc"
