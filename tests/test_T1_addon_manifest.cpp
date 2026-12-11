// [0.8.3 12.1] specs/features/0.8.3-addon-code.md
// [0.8.0 T1] specs/features/0.8.0-addon-code.md
#include "Manifest.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>
using namespace kgc::addon;
namespace {
// 기준 M이에요. 줄마다 이 객체의 키 하나를 바꾸거나 빼요.
QJsonObject baseManifest()
{
    return {{"id", "vehicle-glance"}, {"name", "Glance"}, {"version", "1.0.0"}, {"apiVersion", "1.0"}, {"author", "Me"},
            {"panel", "Panel.qml"}};
}
QByteArray bytesOf(const QJsonObject& object) { return QJsonDocument(object).toJson(QJsonDocument::Compact); }
QByteArray with(const QString& key, const QJsonValue& value)
{
    auto object = baseManifest();
    object.insert(key, value);
    return bytesOf(object);
}
QByteArray without(const QString& key)
{
    auto object = baseManifest();
    object.remove(key);
    return bytesOf(object);
}
QByteArray withoutPanel(const QString& key, const QString& value)
{
    auto object = baseManifest();
    object.remove("panel");
    object.insert(key, value);
    return bytesOf(object);
}
// M에 키 둘을 더해요(검사 차례를 보는 줄).
QByteArray withTwo(const QString& first, const QJsonValue& firstValue, const QString& second, const QJsonValue& secondValue)
{
    auto object = baseManifest();
    object.insert(first, firstValue);
    object.insert(second, secondValue);
    return bytesOf(object);
}
// M 뒤에 빈칸을 채워 정확히 size 바이트로 만들어요.
QByteArray padded(qsizetype size)
{
    auto bytes = bytesOf(baseManifest());
    bytes.append(QByteArray(size - bytes.size(), ' '));
    return bytes;
}
// 표의 "결과" 칸과 같은 꼴로 써요: 성공은 "ok id=…", 실패는 "종류(field)"이고 NotJson은 "( line n)"까지요.
QString resultText(const std::expected<Manifest, ManifestProblem>& result)
{
    if (result) return QStringLiteral("ok id=") + result->id;
    static const QStringList names{"NotJson", "NotObject", "Missing", "BadId", "BadName", "BadVersion", "BadApiVersion",
                                   "BadAuthor", "BadPath", "NoPart", "TooLarge"};
    QString inside = result.error().field;
    if (result.error().failure == ManifestFailure::NotJson) inside += QStringLiteral(" line %1").arg(result.error().line);
    return names.at(static_cast<int>(result.error().failure)) + "(" + inside + ")";
}
const QString kOk = QStringLiteral("ok id=vehicle-glance");
// 크기·JSON·뿌리·id 줄이에요(A1~A18).
void addBasicRows()
{
    const QString ok;
    QTest::newRow("A1") << bytesOf(baseManifest()) << kOk << ok;
    QTest::newRow("A2") << QByteArray("\xEF\xBB\xBF") + bytesOf(baseManifest()) << kOk << ok;
    QTest::newRow("A3") << with("color", 1) << kOk << ok;
    QTest::newRow("A4") << QByteArray(R"({"id":"x","name":"Glance","version":"1.0.0","apiVersion":"1.0","author":"Me",)"
                                      R"("panel":"Panel.qml","id":"vehicle-glance"})") << kOk << ok;
    QTest::newRow("A5") << QByteArray("{\n\"id\": \"vehicle-glance\",\n\"name\": x\n}") << "NotJson( line 3)" << "not JSON at line 3";
    QTest::newRow("A6") << QByteArray("[]") << "NotObject()" << "not a JSON object";
    QTest::newRow("A7") << QByteArray() << "NotJson( line 1)" << "not JSON at line 1";
    QTest::newRow("A8") << padded(65537) << "TooLarge()" << "larger than 64 KiB";
    QTest::newRow("A9") << padded(65536) << kOk << ok;
    QTest::newRow("A10") << without("id") << "Missing(id)" << "id: missing";
    QTest::newRow("A11") << with("id", "ab") << "BadId(id)" << "id: bad value";
    QTest::newRow("A12") << with("id", "abc") << "ok id=abc" << ok;
    QTest::newRow("A13") << with("id", QString(40, 'a')) << "ok id=" + QString(40, 'a') << ok;
    QTest::newRow("A14") << with("id", QString(41, 'a')) << "BadId(id)" << "id: bad value";
    QTest::newRow("A15") << with("id", "-abc") << "BadId(id)" << "id: bad value";
    QTest::newRow("A16") << with("id", "Abc") << "BadId(id)" << "id: bad value";
    QTest::newRow("A17") << with("id", "a_b") << "BadId(id)" << "id: bad value";
    QTest::newRow("A18") << with("id", 7) << "BadId(id)" << "id: bad value";
}
// name·version·apiVersion·author·description 줄이에요(A19~A45).
void addTextRows()
{
    const QString ok;
    QTest::newRow("A19") << without("name") << "Missing(name)" << "name: missing";
    QTest::newRow("A20") << with("name", "") << "BadName(name)" << "name: bad value";
    QTest::newRow("A21") << with("name", "   ") << "BadName(name)" << "name: bad value";
    QTest::newRow("A22") << with("name", QString(60, QChar(0xAC00))) << kOk << ok;
    QTest::newRow("A23") << with("name", QString(61, QChar(0xAC00))) << "BadName(name)" << "name: bad value";
    QTest::newRow("A24") << with("name", QJsonObject{{"en", "A"}, {"ko", QStringLiteral(u"가")}}) << kOk << ok;
    QTest::newRow("A25") << with("name", QJsonObject{}) << "BadName(name)" << "name: bad value";
    QTest::newRow("A26") << with("name", QJsonObject{{"en", ""}}) << "BadName(name)" << "name: bad value";
    QTest::newRow("A27") << with("name", QJsonObject{{"en", 5}}) << "BadName(name)" << "name: bad value";
    QTest::newRow("A28") << with("name", 5) << "BadName(name)" << "name: bad value";
    QTest::newRow("A29") << with("version", "1.0") << "BadVersion(version)" << "version: bad value";
    QTest::newRow("A30") << with("version", "01.0.0") << "BadVersion(version)" << "version: bad value";
    QTest::newRow("A31") << with("version", "1.0.0-beta") << "BadVersion(version)" << "version: bad value";
    QTest::newRow("A32") << with("version", "99999.0.0") << kOk << ok;
    QTest::newRow("A33") << with("version", "100000.0.0") << "BadVersion(version)" << "version: bad value";
    QTest::newRow("A34") << with("apiVersion", 1.0) << "BadApiVersion(apiVersion)" << "apiVersion: bad value";
    QTest::newRow("A35") << with("apiVersion", "1") << "BadApiVersion(apiVersion)" << "apiVersion: bad value";
    QTest::newRow("A36") << with("apiVersion", "1.01") << "BadApiVersion(apiVersion)" << "apiVersion: bad value";
    QTest::newRow("A37") << with("apiVersion", "1.9999") << kOk << ok;
    QTest::newRow("A38") << with("apiVersion", "1.10000") << "BadApiVersion(apiVersion)" << "apiVersion: bad value";
    QTest::newRow("A39") << without("author") << "Missing(author)" << "author: missing";
    QTest::newRow("A40") << with("author", QString(100, 'a')) << kOk << ok;
    QTest::newRow("A41") << with("author", QString(101, 'a')) << "BadAuthor(author)" << "author: bad value";
    QTest::newRow("A42") << with("description", QString(500, 'd')) << kOk << ok;
    QTest::newRow("A43") << with("description", QString(501, 'd')) << "BadName(description)" << "description: bad value";
    QTest::newRow("A44") << with("description", "") << "BadName(description)" << "description: bad value";
    QTest::newRow("A45") << with("description", QJsonObject{{"ko", QStringLiteral(u"설명")}}) << kOk << ok;
}
// 경로와 부분 줄이에요(A46~A61).
void addPathRows()
{
    const QString ok;
    QTest::newRow("A46") << with("icon", "icon.png") << "BadPath(icon)" << "icon: bad path";
    QTest::newRow("A47") << with("icon", "img/icon.svg") << kOk << ok;
    QTest::newRow("A48") << with("panel", "/abs/Panel.qml") << "BadPath(panel)" << "panel: bad path";
    QTest::newRow("A49") << with("panel", "../Panel.qml") << "BadPath(panel)" << "panel: bad path";
    QTest::newRow("A50") << with("panel", "ui/./Panel.qml") << "BadPath(panel)" << "panel: bad path";
    QTest::newRow("A51") << with("panel", "ui//Panel.qml") << "BadPath(panel)" << "panel: bad path";
    QTest::newRow("A52") << with("panel", "ui\\Panel.qml") << "BadPath(panel)" << "panel: bad path";
    QTest::newRow("A53") << with("panel", "C:Panel.qml") << "BadPath(panel)" << "panel: bad path";
    QTest::newRow("A54") << with("panel", "Panel.QML") << "BadPath(panel)" << "panel: bad path";
    QTest::newRow("A55") << with("panel", "Panel.js") << "BadPath(panel)" << "panel: bad path";
    QTest::newRow("A56") << with("panel", QString(196, 'p') + ".qml") << kOk << ok;
    QTest::newRow("A57") << with("panel", QString(197, 'p') + ".qml") << "BadPath(panel)" << "panel: bad path";
    QTest::newRow("A58") << without("panel") << "NoPart()" << "no panel, background, mapLayer, window or cell";
    QTest::newRow("A59") << withoutPanel("background", "Bg.qml") << kOk << ok;
    QTest::newRow("A60") << withoutPanel("mapLayer", "Layer.qml") << kOk << ok;
    QTest::newRow("A61") << with("panel", QJsonValue::Null) << "BadPath(panel)" << "panel: bad path";
}
// 보이지 않거나 그려지지 않는 글자와 Windows 장치 이름 줄이에요(A62~A78).
void addInvisibleRows()
{
    const QString ok;
    QTest::newRow("A62") << with("name", QStringLiteral(u"Glance") + QChar(0x202E)) << "BadName(name)" << "name: bad value";
    QTest::newRow("A63") << with("name", "Gl\nance") << "BadName(name)" << "name: bad value";
    QTest::newRow("A64") << with("name", QJsonObject{{"en", QStringLiteral(u"Gl") + QChar(0x200B) + QStringLiteral(u"ance")}}) << "BadName(name)" << "name: bad value";
    QTest::newRow("A65") << with("author", QStringLiteral(u"Me") + QChar(0x2028)) << "BadAuthor(author)" << "author: bad value";
    QTest::newRow("A66") << with("description", QStringLiteral(u"d") + QChar(0x2066) + QStringLiteral(u"x")) << "BadName(description)" << "description: bad value";
    QTest::newRow("A67") << with("name", QStringLiteral(u"기체 한눈에 ✈")) << kOk << ok;
    QTest::newRow("A68") << with("id", "aux") << "BadId(id)" << "id: bad value";
    QTest::newRow("A69") << with("id", "com1") << "BadId(id)" << "id: bad value";
    QTest::newRow("A70") << with("id", "lpt0") << "BadId(id)" << "id: bad value";
    QTest::newRow("A71") << with("id", "con0") << "ok id=con0" << ok;
    QTest::newRow("A72") << with("id", "aux-tools") << "ok id=aux-tools" << ok;
    QTest::newRow("A73") << with("name", QString(QChar(0x3164))) << "BadName(name)" << "name: bad value";
    QTest::newRow("A74") << with("name", QStringLiteral(u"Glance") + QChar(0x2800)) << "BadName(name)" << "name: bad value";
    QTest::newRow("A75") << with("name", QJsonObject{{"ko", QString(QChar(0x115F)) + QChar(0x1160) + QStringLiteral(u"한눈에")}}) << "BadName(name)" << "name: bad value";
    QTest::newRow("A76") << with("author", QChar(0xFFA0) + QStringLiteral(u"Me")) << "BadAuthor(author)" << "author: bad value";
    QTest::newRow("A77") << with("description", QStringLiteral(u"d") + QChar(0x3164) + QStringLiteral(u"x")) << "BadName(description)" << "description: bad value";
    QTest::newRow("A78") << with("name", QStringLiteral(u"ㅎ 한눈에")) << kOk << ok;
}
// window·cell 줄이에요(A79~A93): 0.8.3이 만들 두 부분을 지금도 세고 경로를 검사해요.
void addWindowCellRows()
{
    const QString ok;
    auto cellOnly11 = baseManifest();
    cellOnly11.remove("panel");
    cellOnly11.insert("apiVersion", "1.1");
    cellOnly11.insert("cell", "Cell.qml");
    QTest::newRow("A79") << withoutPanel("window", "Window.qml") << kOk << ok;
    QTest::newRow("A80") << withoutPanel("cell", "Cell.qml") << kOk << ok;
    QTest::newRow("A81") << with("window", "Window.QML") << "BadPath(window)" << "window: bad path";
    QTest::newRow("A82") << with("cell", "../Cell.qml") << "BadPath(cell)" << "cell: bad path";
    QTest::newRow("A83") << with("window", QJsonValue::Null) << "BadPath(window)" << "window: bad path";
    QTest::newRow("A84") << with("cell", 5) << "BadPath(cell)" << "cell: bad path";
    QTest::newRow("A85") << withoutPanel("window", "") << "BadPath(window)" << "window: bad path";
    QTest::newRow("A86") << bytesOf(cellOnly11) << kOk << ok;
    QTest::newRow("A87") << withTwo("mapLayer", "x.txt", "window", "y.txt") << "BadPath(mapLayer)" << "mapLayer: bad path";
    QTest::newRow("A88") << withTwo("window", "y.txt", "cell", "z.txt") << "BadPath(window)" << "window: bad path";
    QTest::newRow("A89") << withTwo("description", QString(501, 'd'), "window", "y.txt") << "BadName(description)"
                         << "description: bad value";
    QTest::newRow("A90") << withTwo("window", "Panel.qml", "cell", "Panel.qml") << kOk << ok;
    QTest::newRow("A91") << with("window", QString(196, 'w') + ".qml") << kOk << ok;
    QTest::newRow("A92") << with("cell", QString(197, 'c') + ".qml") << "BadPath(cell)" << "cell: bad path";
    QTest::newRow("A93") << without("panel") << "NoPart()" << "no panel, background, mapLayer, window or cell";
}
}
class AddonManifestTest : public QObject {
    Q_OBJECT
private slots:
    void test_T1_manifest_data();
    void test_T1_manifest();
    void test_T1_text_in_data();
    void test_T1_text_in();
};

void AddonManifestTest::test_T1_manifest_data()
{
    QTest::addColumn<QByteArray>("json");
    QTest::addColumn<QString>("result");
    QTest::addColumn<QString>("detail");
    addBasicRows();
    addTextRows();
    addPathRows();
    addInvisibleRows();
    addWindowCellRows();
}

/** T1: plugin.json 바이트를 parseManifest로 읽은 결과(성공이면 id, 실패면 먼저 걸린 검사·필드·줄)와
 *  Found.detail로 쓰는 manifestDetail 글이 표 A1~A78과 0.8.3 코드 스펙 §12.1의 A79~A93(window·cell)과 같아요. */
void AddonManifestTest::test_T1_manifest()
{
    QFETCH(QByteArray, json);
    QFETCH(QString, result);
    QFETCH(QString, detail);
    const auto parsed = parseManifest(json);
    QCOMPARE(resultText(parsed), result);
    QCOMPARE(parsed ? QString() : manifestDetail(parsed.error()), detail);
}

void AddonManifestTest::test_T1_text_in_data()
{
    QTest::addColumn<QByteArray>("text");
    QTest::addColumn<QString>("language");
    QTest::addColumn<QString>("result");
    const QByteArray both = R"({"en":"Glance","ko":"한눈에"})";
    QTest::newRow("X1") << QByteArray(R"("Glance")") << "ko" << "Glance";
    QTest::newRow("X2") << both << "ko" << QStringLiteral(u"한눈에");
    QTest::newRow("X3") << both << "en" << "Glance";
    QTest::newRow("X4") << both << "fr" << "Glance";
    QTest::newRow("X5") << QByteArray(R"({"ko":"한눈에","de":"Blick"})") << "en" << "Blick";
    QTest::newRow("X6") << QByteArray(R"({"zh":"一览"})") << "en" << QStringLiteral(u"一览");
}

/** T1: textIn은 앱 언어 → "en" → 이름순 첫 키 차례로 글을 골라요(X1~X6; 객체는 쓴 차례와 상관없어요). */
void AddonManifestTest::test_T1_text_in()
{
    QFETCH(QByteArray, text);
    QFETCH(QString, language);
    QFETCH(QString, result);
    // 글 하나도 JSON 값으로 읽으려고 배열 하나에 싸서 꺼내요.
    const auto value = QJsonDocument::fromJson("[" + text + "]").array().at(0);
    QCOMPARE(textIn(value, language), result);
}

QTEST_APPLESS_MAIN(AddonManifestTest)
#include "test_T1_addon_manifest.moc"
