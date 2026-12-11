// [0.8.0 10.21] specs/features/0.8.0-addon-code.md
// [0.8.0 T21] specs/features/0.8.0-addon-code.md
#include "AddonLook.h"
#include <kgc/addon/Errors.h>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>
using namespace kgc::addon;
using kgc::app::errors::ErrorCode;
using kgc::app::errors::ModuleId;
class AddonTextsTest : public QObject {
    Q_OBJECT
private slots:
    void test_T21_error_text_data();
    void test_T21_error_text();
    void test_T21_source_texts_data();
    void test_T21_source_texts();
    void test_T21_preview_texts_data();
    void test_T21_preview_texts();
};

namespace {
// 표의 GitHub 출처 둘(릴리스·기본 가지)이에요. 시각은 지역 시각이에요.
SourceView source(const char* owner, const char* repo, bool release, const char* ref)
{
    const QString url = QStringLiteral("https://github.com/%1/%2").arg(QString::fromLatin1(owner), QString::fromLatin1(repo));
    return SourceView{url, QString::fromLatin1(owner), QString::fromLatin1(repo), release, QString::fromLatin1(ref),
                      QStringLiteral("3f2a9c1d0e8b7a6f5e4d3c2b1a0f9e8d7c6b5a49"),
                      QDateTime::fromString(QStringLiteral("2026-12-03T14:02:00"), Qt::ISODate)};
}

// 표의 입력 JSON을 PreviewFacts로 옮겨요. 없는 열쇠는 기본값이에요.
PreviewFacts previewOf(const QByteArray& json)
{
    const QJsonObject o = QJsonDocument::fromJson(json).object();
    PreviewFacts f;
    f.kind = o.value(QStringLiteral("kind")).toString();
    f.name = o.value(QStringLiteral("name")).toString();
    f.version = o.value(QStringLiteral("version")).toString();
    f.fromVersion = o.value(QStringLiteral("fromVersion")).toString();
    f.author = o.value(QStringLiteral("author")).toString();
    f.sourceText = o.value(QStringLiteral("sourceText")).toString();
    f.needs = o.value(QStringLiteral("needs")).toString();
    f.app = o.value(QStringLiteral("app")).toString();
    f.compatible = o.value(QStringLiteral("compatible")).toBool();
    f.refIgnored = o.value(QStringLiteral("refIgnored")).toBool();
    f.sourceChangesTag = o.value(QStringLiteral("sourceChangesTag")).toString();
    return f;
}
}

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
    QTest::newRow("V121") << 116 << 40 << QString() << QStringLiteral("GitHub 저장소 주소가 아님");
    QTest::newRow("V122") << 116 << 41 << QString() << QStringLiteral("저장소 없음 또는 비공개");
    QTest::newRow("V123") << 116 << 42 << QString() << QStringLiteral("GitHub 요청 한도 도달. %1 이후 재시도");
    QTest::newRow("V124") << 116 << 43 << QString() << QStringLiteral("받기 실패");
    QTest::newRow("V125") << 116 << 44 << QString() << QStringLiteral("받기 용량 초과");
    QTest::newRow("V126") << 116 << 45 << QString() << QStringLiteral("안전하지 않은 zip: %1");
    QTest::newRow("V127") << 116 << 46 << QString() << QStringLiteral("zip에 plugin.json 없음");
    QTest::newRow("V128") << 116 << 47 << QString() << QStringLiteral("앱 업데이트 필요");
    QTest::newRow("V129") << 116 << 48 << QString() << QStringLiteral("작업 실패: 폴더 사용 중");
    QTest::newRow("V130") << 116 << 49 << QString() << QStringLiteral("플러그인 id 불일치");
    QTest::newRow("V131") << 116 << 50 << QString() << QStringLiteral("GitHub에서 설치한 플러그인이 아님");
    QTest::newRow("V132") << 116 << 51 << QString() << QStringLiteral("이전 버전 없음");
    QTest::newRow("V133") << 116 << 52 << QString() << QStringLiteral("다른 플러그인 작업 진행 중");
    QTest::newRow("V134") << 116 << 53 << QString() << QStringLiteral("같은 id의 플러그인이 폴더에 이미 있음: %1");
    QTest::newRow("V135") << 116 << 54 << QString() << QStringLiteral("이전 버전은 이 앱에서 쓸 수 없음");
    QTest::newRow("V136") << 116 << 55 << QString() << QStringLiteral("플러그인 없이 시작됨");
    QTest::newRow("V137") << 115 << 1 << QString() << QString();
    QTest::newRow("V138") << 116 << 12 << QString() << QString();
    QTest::newRow("V139") << 116 << 5 << QStringLiteral("2.0") << QStringLiteral("API 2.0 필요");
    QTest::newRow("V140") << 116 << 42 << QStringLiteral("15:42") << QStringLiteral("GitHub 요청 한도 도달. 15:42 이후 재시도");
    QTest::newRow("V141") << 116 << 45 << QStringLiteral("entry ../x leaves the folder")
                          << QStringLiteral("안전하지 않은 zip: entry ../x leaves the folder");
    QTest::newRow("V142") << 116 << 53 << QStringLiteral("vehicle-glance") << QStringLiteral("같은 id의 플러그인이 폴더에 이미 있음: vehicle-glance");
    QTest::newRow("V143") << 116 << 43 << QStringLiteral("unused") << QStringLiteral("받기 실패");
}

/** T21: errorText가 오류 1~11, 보내기 거절 20~32, [0.8.2] GitHub 설치 40~55의 글을 내고, 다른 모듈과 모르는 번호는 빈 글,
 *  세부가 있으면 %1을 한 번 채우고 %1이 없는 글은 세부를 버리는지 봐요(§10.21 V97~V143). */
void AddonTextsTest::test_T21_error_text()
{
    QFETCH(int, module);
    QFETCH(int, code);
    QFETCH(QString, detail);
    QFETCH(QString, expected);
    const ErrorCode error{ModuleId{static_cast<std::uint16_t>(module)}, static_cast<std::uint16_t>(code)};
    QCOMPARE(errorText(error, detail), expected);
}

void AddonTextsTest::test_T21_source_texts_data()
{
    QTest::addColumn<int>("function");   // 0 sourceText, 1 sourceLine, 2 previousLine
    QTest::addColumn<std::optional<SourceView>>("view");
    QTest::addColumn<QString>("expected");
    const std::optional<SourceView> none;
    const auto gimbal = std::optional(source("example-labs", "kgc-gimbal", true, "v1.2.0"));
    const auto search = std::optional(source("sar-lab", "kgc-search", false, "main"));
    QTest::newRow("V83") << 0 << none << QStringLiteral("폴더에 직접 넣음");
    QTest::newRow("V84") << 1 << none << QStringLiteral("폴더에 직접 넣음");
    QTest::newRow("V85") << 0 << gimbal << QStringLiteral("example-labs/kgc-gimbal · 릴리스 v1.2.0");
    QTest::newRow("V86") << 1 << gimbal
                         << QStringLiteral("github.com/example-labs/kgc-gimbal · 릴리스 v1.2.0 · 커밋 3f2a9c1 · 2026-12-03 14:02 설치");
    QTest::newRow("V87") << 0 << search << QStringLiteral("sar-lab/kgc-search · 기본 가지 main");
    QTest::newRow("V88") << 1 << search << QStringLiteral("github.com/sar-lab/kgc-search · 가지 main · 커밋 3f2a9c1 · 2026-12-03 14:02 설치");
    QTest::newRow("V89") << 2 << none << QStringLiteral("1.0.0 (2026-11-28 10:15 설치) 보관 중");
}

/** T21 [0.8.2]: 출처 글 — 손으로 넣은 플러그인은 "폴더에 직접 넣음", GitHub 출처는 줄·확인 창에 "주인/저장소 · 릴리스(기본 가지) 이름",
 *  자세히에 https://를 뗀 주소·릴리스/가지·커밋 앞 7자·지역 설치 시각을 보이고, 보관 버전은 "판 (시각 설치) 보관 중"이에요(V83~V89). */
void AddonTextsTest::test_T21_source_texts()
{
    QFETCH(int, function);
    QFETCH(std::optional<SourceView>, view);
    QFETCH(QString, expected);
    if (function == 0) QCOMPARE(sourceText(view), expected);
    if (function == 1) QCOMPARE(sourceLine(view), expected);
    if (function == 2)
        QCOMPARE(previousLine(QStringLiteral("1.0.0"), QDateTime::fromString(QStringLiteral("2026-11-28T10:15:00"), Qt::ISODate)),
                 expected);
}

void AddonTextsTest::test_T21_preview_texts_data()
{
    QTest::addColumn<QByteArray>("input");
    QTest::addColumn<QByteArray>("expected");
    QTest::newRow("V90") << QByteArray(R"({"kind": "install", "name": "짐벌 조작", "version": "1.2.0", "fromVersion": "", "author": "Example Labs", "sourceText": "example-labs/kgc-gimbal · 릴리스 v1.2.0", "needs": "1.2", "app": "1.3", "compatible": true})")
                         << QByteArray(R"({"title": "플러그인 설치", "name": "짐벌 조작 1.2.0", "author": "Example Labs", "source": "example-labs/kgc-gimbal · 릴리스 v1.2.0", "compat": "필요한 API 1.2 · 이 앱 1.3", "verdict": "이 앱에서 쓸 수 있음", "verdictOk": true, "confirm": "설치", "dismiss": "취소", "note": ""})");
    QTest::newRow("V91") << QByteArray(R"({"kind": "install", "name": "열화상", "version": "3.0.0", "fromVersion": "", "author": "Thermo", "sourceText": "thermo/kgc-ir · 릴리스 v3.0.0", "needs": "2.0", "app": "1.3", "compatible": false})")
                         << QByteArray(R"({"title": "플러그인 설치", "name": "열화상 3.0.0", "author": "Thermo", "source": "thermo/kgc-ir · 릴리스 v3.0.0", "compat": "필요한 API 2.0 · 이 앱 1.3", "verdict": "이 앱에서 쓸 수 없음: 앱 업데이트 필요", "verdictOk": false, "confirm": "", "dismiss": "닫기", "note": ""})");
    QTest::newRow("V92") << QByteArray(R"({"kind": "update", "name": "RTK 상태", "version": "2.1.0", "fromVersion": "2.0.0", "author": "GNSS Tools", "sourceText": "gnss-tools/kgc-rtk · 릴리스 v2.1.0", "needs": "1.3", "app": "1.3", "compatible": true})")
                         << QByteArray(R"({"title": "플러그인 업데이트", "name": "RTK 상태 2.0.0 → 2.1.0", "author": "", "source": "gnss-tools/kgc-rtk · 릴리스 v2.1.0", "compat": "필요한 API 1.3 · 이 앱 1.3", "verdict": "이 앱에서 쓸 수 있음 · 2.0.0 버전은 되돌리기용으로 보관", "verdictOk": true, "confirm": "업데이트", "dismiss": "취소", "note": ""})");
    QTest::newRow("V93") << QByteArray(R"({"kind": "install", "name": "짐벌 조작", "version": "1.2.0", "fromVersion": "", "author": "Example Labs", "sourceText": "example-labs/kgc-gimbal · 릴리스 v1.2.0", "needs": "1.1", "app": "1.1", "compatible": true, "refIgnored": true})")
                         << QByteArray(R"({"title": "플러그인 설치", "name": "짐벌 조작 1.2.0", "author": "Example Labs", "source": "example-labs/kgc-gimbal · 릴리스 v1.2.0", "compat": "필요한 API 1.1 · 이 앱 1.1", "verdict": "이 앱에서 쓸 수 있음", "verdictOk": true, "confirm": "설치", "dismiss": "취소", "note": "주소의 가지/태그 사용 안 됨"})");
    QTest::newRow("V94") << QByteArray(R"({"kind": "update", "name": "탐색 패턴", "version": "1.2.0", "fromVersion": "1.1.0", "author": "SAR Lab", "sourceText": "sar-lab/kgc-search · 릴리스 v1.2.0", "needs": "1.1", "app": "1.1", "compatible": true, "sourceChangesTag": "v1.2.0"})")
                         << QByteArray(R"({"title": "플러그인 업데이트", "name": "탐색 패턴 1.1.0 → 1.2.0", "author": "", "source": "sar-lab/kgc-search · 릴리스 v1.2.0", "compat": "필요한 API 1.1 · 이 앱 1.1", "verdict": "이 앱에서 쓸 수 있음 · 1.1.0 버전은 되돌리기용으로 보관", "verdictOk": true, "confirm": "업데이트", "dismiss": "취소", "note": "업데이트 후 출처: 릴리스 v1.2.0"})");
    QTest::newRow("V95") << QByteArray(R"({"kind": "update", "name": "RTK 상태", "version": "3.0.0", "fromVersion": "2.0.0", "author": "GNSS Tools", "sourceText": "gnss-tools/kgc-rtk · 릴리스 v3.0.0", "needs": "2.0", "app": "1.1", "compatible": false})")
                         << QByteArray(R"({"title": "플러그인 업데이트", "name": "RTK 상태 2.0.0 → 3.0.0", "author": "", "source": "gnss-tools/kgc-rtk · 릴리스 v3.0.0", "compat": "필요한 API 2.0 · 이 앱 1.1", "verdict": "이 앱에서 쓸 수 없음: 앱 업데이트 필요", "verdictOk": false, "confirm": "", "dismiss": "닫기", "note": ""})");
    QTest::newRow("V96") << QByteArray(R"({"kind": "rollback", "name": "탐색 패턴", "version": "1.0.0", "fromVersion": "1.1.0", "author": "SAR Lab", "sourceText": "sar-lab/kgc-search · 기본 가지 main", "needs": "2.0", "app": "1.1", "compatible": false})")
                         << QByteArray(R"({"title": "이전 버전으로 되돌리기", "name": "탐색 패턴 1.0.0", "author": "", "source": "sar-lab/kgc-search · 기본 가지 main", "compat": "필요한 API 2.0 · 이 앱 1.1", "verdict": "이전 버전은 이 앱에서 쓸 수 없음", "verdictOk": false, "confirm": "", "dismiss": "닫기", "note": ""})");
}

/** T21 [0.8.2]: 확인 창 글 — 설치 ⑥(만든 이 있음), 쓸 수 없는 설치·업데이트 ⑦(확인 단추 없이 "닫기"), 업데이트 ⑧("이름 앞판 → 새판",
 *  보관 안내), 안내 둘(주소의 가지/태그, 업데이트 후 출처), 쓸 수 없는 보관 버전의 되돌리기 창이 표의 맵과 열쇠·값까지 같아요(V90~V96). */
void AddonTextsTest::test_T21_preview_texts()
{
    QFETCH(QByteArray, input);
    QFETCH(QByteArray, expected);
    const QVariantMap texts = previewTexts(previewOf(input));
    QCOMPARE(texts, QJsonDocument::fromJson(expected).object().toVariantMap());
}

QTEST_APPLESS_MAIN(AddonTextsTest)
#include "test_T21_addon_texts.moc"
