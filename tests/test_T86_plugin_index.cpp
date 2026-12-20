// [0.8.3 F1 F2 F3 F7 F8 T86 T87] specs/features/0.8.3-addon-search.md
#include "PluginIndex.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QtTest>
using namespace kgc::addon;
namespace {
// 스펙 §4의 예시 그대로예요.
const char* const kExample = R"({
  "format": 1,
  "plugins": [
    {
      "id": "kgc-plugin-test",
      "repo": "jayceleedev/kgc-plugin-test",
      "name": {"en": "Plugin test", "ko": "플러그인 시험"},
      "description": {"en": "The example plugin that is installed from GitHub", "ko": "GitHub에서 설치하는 예제 플러그인"},
      "author": "K-GroundControl"
    }
  ]
})";
// 읽은 결과를 한 줄로 적어요: "BadShape", "Newer", 또는 "<id>@<주인>/<저장소> … | skipped <수>".
QString indexText(const QByteArray& json)
{
    const auto file = parsePluginIndex(json);
    if (!file) return file.error() == IndexFailure::Newer ? "Newer" : file.error() == IndexFailure::BadShape ? "BadShape" : "other failure";
    QString text;
    for (const IndexEntry& entry : file->entries) text += entry.id + u'@' + entry.owner + u'/' + entry.repo + u' ';
    return text + QStringLiteral("| skipped %1").arg(file->skipped);
}
// 바른 항목에서 칸 하나만 바꾼 배열 칸이에요(Undefined를 넣으면 그 칸이 빠져요).
QJsonObject pluginWith(const QString& key = {}, const QJsonValue& value = {})
{
    QJsonObject object{{"id", "aaa"}, {"repo", "o/aaa"}, {"name", "Alpha"}, {"description", "First"}, {"author", "Maker"}};
    if (!key.isEmpty()) object.insert(key, value);
    return object;
}
QJsonObject pluginNamed(const QString& id, const QString& repo)
{
    QJsonObject object = pluginWith("id", id);
    object.insert("repo", repo);
    return object;
}
QByteArray indexOf(const QJsonArray& plugins)
{
    return QJsonDocument(QJsonObject{{"format", 1}, {"plugins", plugins}}).toJson();
}
IndexEntry searchEntry(const QString& id, const QString& owner, const QString& repo, const QJsonValue& name,
                       const QJsonValue& description = "x", const QString& author = "Maker")
{
    return {id, owner, repo, name, description, author};
}
QJsonObject twoTexts(const char* english, const char* korean) { return {{"en", QString::fromUtf8(english)}, {"ko", QString::fromUtf8(korean)}}; }
// 영어와 한국어에서 이름 차례가 뒤집히는 둘(Alpha·하늘, Beta·가람)과 글 하나짜리 이름이에요.
// "joystick"은 영어 이름에만, "하늘"은 한국어 이름에만 있어요: 그 낱말로 찾으면 다른 칸이 대신 맞을 수 없어요.
const QList<IndexEntry> kPlugins{
    searchEntry("beta-pad", "example-labs", "kgc-beta", twoTexts("Beta joystick", "가람 조작"), twoTexts("Moves the gimbal", "짐벌을 움직임")),
    searchEntry("alpha-view", "Sky-Works", "viewer", twoTexts("Alpha view", "하늘 보기"), twoTexts("Shows the battery", "배터리를 보임"), "Jane Doe"),
    searchEntry("zeta", "o", "zeta-tool", "Zeta", "One text only"),
};
QString foundIds(const QList<IndexEntry>& entries, const QString& query, const QString& language)
{
    QStringList ids;
    for (const IndexEntry& entry : searchIndex(entries, query, language)) ids << entry.id;
    return ids.join(u' ');
}
}
class PluginIndexTest : public QObject {
    Q_OBJECT
private slots:
    void test_T86_file_shape_data();
    void test_T86_file_shape();
    void test_T86_bad_field_data();
    void test_T86_bad_field();
    void test_T86_same_plugin_data();
    void test_T86_same_plugin();
    void test_T86_entry_values();
    void test_T87_search_data();
    void test_T87_search();
    void test_T87_order();
};
void PluginIndexTest::test_T86_file_shape_data()
{
    QTest::addColumn<QByteArray>("json");
    QTest::addColumn<QString>("result");
    const QByteArray example(kExample);
    QTest::newRow("example") << example << "kgc-plugin-test@jayceleedev/kgc-plugin-test | skipped 0";
    QTest::newRow("no-format") << QByteArray(R"({"plugins":[]})") << "BadShape";
    QTest::newRow("format-text") << QByteArray(R"({"format":"1","plugins":[]})") << "BadShape";
    QTest::newRow("format-0") << QByteArray(R"({"format":0,"plugins":[]})") << "BadShape";
    QTest::newRow("format-negative") << QByteArray(R"({"format":-1,"plugins":[]})") << "BadShape";
    QTest::newRow("format-1.5") << QByteArray(R"({"format":1.5,"plugins":[]})") << "BadShape";
    QTest::newRow("format-2.5") << QByteArray(R"({"format":2.5,"plugins":[]})") << "BadShape";
    QTest::newRow("format-2") << QByteArray(R"({"format":2,"plugins":[]})") << "Newer";
    QTest::newRow("format-2-no-plugins") << QByteArray(R"({"format":2})") << "Newer";
    QTest::newRow("format-2-plugins-object") << QByteArray(R"({"format":2,"plugins":{}})") << "Newer";
    QTest::newRow("empty-body") << QByteArray() << "BadShape";
    QTest::newRow("not-json") << QByteArray("<html>") << "BadShape";
    QTest::newRow("cut-json") << example.chopped(3) << "BadShape";
    QTest::newRow("array") << QByteArray(R"([{"format":1,"plugins":[]}])") << "BadShape";
    QTest::newRow("bom") << QByteArray("\xEF\xBB\xBF") + example << "BadShape";
    QTest::newRow("no-plugins") << QByteArray(R"({"format":1})") << "BadShape";
    QTest::newRow("plugins-object") << QByteArray(R"({"format":1,"plugins":{}})") << "BadShape";
    QTest::newRow("plugins-null") << QByteArray(R"({"format":1,"plugins":null})") << "BadShape";
    QTest::newRow("empty-list") << QByteArray(R"({"format":1,"plugins":[]})") << "| skipped 0";
    QTest::newRow("unknown-field") << QByteArray(R"({"format":1,"plugins":[],"updated":"2026-12-20"})") << "| skipped 0";
}
/** T86: 맨 위가 객체이고 format이 1, plugins가 배열일 때만 목록이에요. 1보다 큰 정수는 Newer이고 그때는 다른 칸을 보지 않으며, 앞의 BOM은 JSON이 아니에요. */
void PluginIndexTest::test_T86_file_shape()
{
    QFETCH(QByteArray, json);
    QFETCH(QString, result);
    QCOMPARE(indexText(json), result);
}
void PluginIndexTest::test_T86_bad_field_data()
{
    QTest::addColumn<QJsonValue>("bad");
    const auto row = [](const char* name, const QJsonValue& bad) { QTest::newRow(name) << bad; };
    for (const char* key : {"id", "repo", "name", "description", "author"}) {
        QTest::addRow("%s-missing", key) << QJsonValue(pluginWith(key, QJsonValue(QJsonValue::Undefined)));
        QTest::addRow("%s-number", key) << QJsonValue(pluginWith(key, 1));
        QTest::addRow("%s-empty", key) << QJsonValue(pluginWith(key, ""));
    }
    row("id-upper", pluginWith("id", "Aaa"));
    row("id-device", pluginWith("id", "con"));
    row("id-short", pluginWith("id", "aa"));
    row("name-61", pluginWith("name", QString(61, u'n')));
    row("name-invisible", pluginWith("name", QStringLiteral(u"\u3164\u200B")));
    row("name-empty-object", pluginWith("name", QJsonObject()));
    row("name-61-in-korean", pluginWith("name", QJsonObject{{"en", "Alpha"}, {"ko", QString(61, u'n')}}));
    row("description-501", pluginWith("description", QString(501, u'd')));
    row("author-101", pluginWith("author", QString(101, u'a')));
    row("author-object", pluginWith("author", QJsonObject{{"en", "Maker"}}));
    row("repo-address", pluginWith("repo", "https://github.com/o/aaa"));
    row("repo-host", pluginWith("repo", "github.com/o/aaa"));
    row("repo-three", pluginWith("repo", "o/aaa/tree/main"));
    row("repo-one", pluginWith("repo", "aaa"));
    row("repo-dots", pluginWith("repo", "o/.."));
    row("repo-git", pluginWith("repo", "a/b.git"));
    row("repo-only-git", pluginWith("repo", "a/.git"));
    row("repo-end-slash", pluginWith("repo", "o/aaa/"));
    row("repo-spaces", pluginWith("repo", " o/aaa "));
    row("repo-owner", pluginWith("repo", "-o/aaa"));
    row("not-object", "o/aaa");
    row("null", QJsonValue());
}
/** T86: 칸이 하나라도 없거나 규칙에 어긋난 항목은 그 항목만 빠지고(빠짐 1), 같은 id·repo의 뒤 항목은 들어가요. */
void PluginIndexTest::test_T86_bad_field()
{
    QFETCH(QJsonValue, bad);
    const QJsonArray plugins{pluginNamed("before", "o/before"), bad, pluginWith()};
    QCOMPARE(indexText(indexOf(plugins)), "before@o/before aaa@o/aaa | skipped 1");
}
void PluginIndexTest::test_T86_same_plugin_data()
{
    QTest::addColumn<QJsonArray>("plugins");
    QTest::addColumn<QString>("result");
    const QJsonObject first = pluginNamed("aaa", "o/one");
    QTest::newRow("same-id") << QJsonArray{first, pluginNamed("aaa", "o/two")} << "aaa@o/one | skipped 1";
    QTest::newRow("same-repo") << QJsonArray{first, pluginNamed("bbb", "o/one")} << "aaa@o/one | skipped 1";
    QTest::newRow("repo-case") << QJsonArray{first, pluginNamed("bbb", "O/ONE")} << "aaa@o/one | skipped 1";
    QTest::newRow("twice") << QJsonArray{first, first, first} << "aaa@o/one | skipped 2";
    // 겹쳐서 빠진 둘째(bbb·o/one)와 셋째(aaa·o/two)는 뒤의 bbb·o/two를 막지 않아요.
    QTest::newRow("skipped-does-not-hold") << QJsonArray{first, pluginNamed("bbb", "o/one"), pluginNamed("aaa", "o/two"), pluginNamed("bbb", "o/two")}
                                           << "aaa@o/one bbb@o/two | skipped 2";
    QTest::newRow("same-name-other-owner") << QJsonArray{first, pluginNamed("bbb", "p/one")} << "aaa@o/one bbb@p/one | skipped 0";
}
/** T86: id가 같거나 repo가 같으면(대소문자 무시) 앞에서 받아들인 것만 남고, 빠진 수는 배열 칸마다 하나예요. */
void PluginIndexTest::test_T86_same_plugin()
{
    QFETCH(QJsonArray, plugins);
    QFETCH(QString, result);
    QCOMPARE(indexText(indexOf(plugins)), result);
}
/** T86: 항목의 이름·설명은 적힌 값 그대로(글 또는 언어 → 글), 길이는 한도까지 들어가고, 항목의 모르는 칸은 무시해요. */
void PluginIndexTest::test_T86_entry_values()
{
    QJsonObject plugin = pluginWith("name", twoTexts("Alpha", "알파"));
    plugin.insert("description", QString(500, u'd'));
    plugin.insert("author", QString(100, u'a'));
    plugin.insert("stars", 5);
    const auto file = parsePluginIndex(indexOf({plugin, pluginNamed("long-name", "Owner/Repo.Name_1")}));
    QVERIFY(file);
    QCOMPARE(file->skipped, 0);
    QCOMPARE(file->entries.size(), 2);
    QCOMPARE(file->entries.at(0).name, QJsonValue(twoTexts("Alpha", "알파")));
    QCOMPARE(file->entries.at(0).description.toString().size(), 500);
    QCOMPARE(file->entries.at(0).author.size(), 100);
    QCOMPARE(file->entries.at(1).owner, "Owner");
    QCOMPARE(file->entries.at(1).repo, "Repo.Name_1");
}
void PluginIndexTest::test_T87_search_data()
{
    QTest::addColumn<QString>("query");
    QTest::addColumn<QString>("language");
    QTest::addColumn<QString>("ids");
    const QString all = QStringLiteral("alpha-view beta-pad zeta");
    QTest::newRow("empty") << "" << "en" << all;
    QTest::newRow("spaces") << "  \t " << "en" << all;
    QTest::newRow("wide-space") << QStringLiteral(u"\u3000") << "en" << all;
    QTest::newRow("name") << "alpha" << "en" << "alpha-view";
    QTest::newRow("case") << "ALPHA" << "en" << "alpha-view";
    QTest::newRow("korean-name-in-english") << "하늘" << "en" << "alpha-view";
    QTest::newRow("english-name-in-korean") << "joystick" << "ko" << "beta-pad";
    QTest::newRow("description") << "gimbal" << "en" << "beta-pad";
    QTest::newRow("korean-description-in-english") << "배터리" << "en" << "alpha-view";
    QTest::newRow("author") << "jane" << "en" << "alpha-view";
    QTest::newRow("owner") << "example-labs" << "en" << "beta-pad";
    QTest::newRow("repo") << "sky-works/viewer" << "en" << "alpha-view";
    QTest::newRow("id") << "beta-pad" << "en" << "beta-pad";
    QTest::newRow("two-words") << "  maker   gimbal " << "en" << "beta-pad";
    QTest::newRow("two-words-two-languages") << "가람 moves" << "en" << "beta-pad";
    QTest::newRow("two-words-one-missing") << "alpha gimbal" << "en" << "";
    QTest::newRow("part-of-word") << "et" << "en" << "beta-pad zeta";
    QTest::newRow("two-words-wide-space") << QStringLiteral(u"maker\u3000zeta") << "en" << "zeta";
    QTest::newRow("no-match") << "nothing" << "en" << "";
}
/** T87: 공백으로 나눈 낱말이 모두 든 항목만 보여요. 어느 언어의 화면이든 두 언어의 이름·설명과 만든 이·저장소·id를 대소문자 없이 봐요. */
void PluginIndexTest::test_T87_search()
{
    QFETCH(QString, query);
    QFETCH(QString, language);
    QFETCH(QString, ids);
    QCOMPARE(foundIds(kPlugins, query, language), ids);
}
/** T87: 차례는 지금 언어의 이름이고(영어와 한국어에서 뒤집혀요), 이름이 같으면 "주인/저장소" 온 글이에요. */
void PluginIndexTest::test_T87_order()
{
    const QList<IndexEntry> two = kPlugins.first(2);
    QCOMPARE(foundIds(two, "", "en"), "alpha-view beta-pad");
    QCOMPARE(foundIds(two, "", "ko"), "beta-pad alpha-view");
    const QList<IndexEntry> sameName{searchEntry("second", "beta", "apple", "Same"), searchEntry("first", "alpha", "zebra", "Same")};
    QCOMPARE(foundIds(sameName, "", "en"), "first second");
    QCOMPARE(foundIds({}, "alpha", "en"), "");
}
QTEST_APPLESS_MAIN(PluginIndexTest)
#include "test_T86_plugin_index.moc"
