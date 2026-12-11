// [0.8.0 T15 7.7] specs/features/0.8.0-addon-code.md
// [0.8.0 T15] specs/features/0.8.0-addon-code.md
#include "PluginOrder.h"
#include "ProblemLog.h"
#include "RecordFile.h"
#include "SettingsStore.h"
#include "SourceRecord.h"
#include <QDir>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QtTest>
#include <cmath>
#include <limits>
using namespace kgc::addon;
namespace {
QByteArray readAll(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}
void writeAll(const QString& path, const QByteArray& bytes)
{
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write(bytes);
}
// E-파일과 E-복사의 첫 항목이에요(세 번 합쳐짐). 앱처럼 지역 시각으로 만들어요: 오프셋 시각은 그대로 써도 +09:00이 붙어
// writeProblems의 오프셋 바꾸기를 보지 못해요(시험은 TZ를 한국 시각으로 두고 돌려요).
Problem mergedProblem()
{
    Problem p;
    p.time = QDateTime(QDate(2026, 12, 3), QTime(14, 5, 11));
    p.lastTime = QDateTime(QDate(2026, 12, 3), QTime(14, 7, 40));
    p.count = 3;
    p.version = QStringLiteral("1.2.0");
    p.app = QStringLiteral("0.8.0");
    p.file = QStringLiteral("main.qml");
    p.line = 42;
    p.kind = QStringLiteral("runtime");
    p.text = QStringLiteral("TypeError: x");
    return p;
}
// 깊이 levels단의 배열 또는 객체예요. 맨 안은 1이에요.
QVariant nested(int levels, bool map)
{
    QVariant value = 1;
    for (int i = 0; i < levels; ++i) value = map ? QVariant(QVariantMap{{"a", value}}) : QVariant(QVariantList{value});
    return value;
}
}
class AddonRecordsTest : public QObject {
    Q_OBJECT
private slots:
    void test_T15_parse_order_data();
    void test_T15_parse_order();
    void test_T15_write_order_data();
    void test_T15_write_order();
    void test_T15_record_version_data();
    void test_T15_record_version();
    void test_T15_write_record_data();
    void test_T15_write_record();
    void test_T15_problems_file();
    void test_T15_clip_problem_data();
    void test_T15_clip_problem();
    void test_T15_problems_text();
    void test_T15_settings_data();
    void test_T15_settings();
    void test_T15_parse_settings_drops_bad_keys();
    void test_T15_source_records();
};

void AddonRecordsTest::test_T15_parse_order_data()
{
    QTest::addColumn<QByteArray>("json");
    QTest::addColumn<QStringList>("order");
    QTest::addColumn<QStringList>("off");
    QTest::newRow("D18") << QByteArray(R"({"version":1,"order":["a","b"],"off":["b"]})") << QStringList{"a", "b"} << QStringList{"b"};
    QTest::newRow("D19") << QByteArray(R"({"version":1,"order":["a","b"]})") << QStringList{"a", "b"} << QStringList{};
    QTest::newRow("D20") << QByteArray(R"({"version":1,"order":["a",3,"a","","b"],"off":"b"})") << QStringList{"a", "b"} << QStringList{};
    QTest::newRow("D21") << QByteArray(R"({"version":2,"order":["a"]})") << QStringList{} << QStringList{};
    QTest::newRow("D22") << QByteArray(R"({"version":"1","order":["a"]})") << QStringList{} << QStringList{};
    QTest::newRow("D23") << QByteArray("not json") << QStringList{} << QStringList{};
}

/** T15: order.json은 판이 숫자 1일 때만 읽고, 글이 아닌 것·빈 글·겹친 이름은 버리며, off가 배열이 아니면 빈 목록이에요(D18~D23). */
void AddonRecordsTest::test_T15_parse_order()
{
    QFETCH(QByteArray, json);
    QFETCH(QStringList, order);
    QFETCH(QStringList, off);
    const auto record = parseOrder(json);
    QCOMPARE(record.order, order);
    QCOMPARE(record.off, off);
}

void AddonRecordsTest::test_T15_write_order_data()
{
    QTest::addColumn<QStringList>("order");
    QTest::addColumn<QStringList>("off");
    QTest::addColumn<QByteArray>("json");
    QTest::newRow("D24") << QStringList{"vehicle-glance", "gimbal-pad"} << QStringList{"gimbal-pad"}
                         << QByteArray(R"({"off":["gimbal-pad"],"order":["vehicle-glance","gimbal-pad"],"version":1})");
}

/** T15: writeOrder는 키를 이름순으로 한 줄에 써요(D24). */
void AddonRecordsTest::test_T15_write_order()
{
    QFETCH(QStringList, order);
    QFETCH(QStringList, off);
    QFETCH(QByteArray, json);
    QCOMPARE(writeOrder({order, off}), json);
}

void AddonRecordsTest::test_T15_record_version_data()
{
    QTest::addColumn<QByteArray>("json");
    QTest::addColumn<RecordVersion>("version");
    QTest::newRow("D25") << QByteArray(R"({"version":1,"order":[]})") << RecordVersion::Readable;
    QTest::newRow("D26") << QByteArray(R"({"version":2,"order":["a"]})") << RecordVersion::Newer;
    QTest::newRow("D27") << QByteArray(R"({"version":"1","order":["a"]})") << RecordVersion::Unreadable;
    QTest::newRow("D28") << QByteArray("not json") << RecordVersion::Unreadable;
    QTest::newRow("D29") << QByteArray(R"({"version":1.5})") << RecordVersion::Unreadable;
    QTest::newRow("D30") << QByteArray(R"({"version":0})") << RecordVersion::Unreadable;
    QTest::newRow("D31") << QByteArray("[1]") << RecordVersion::Unreadable;
    QTest::newRow("D32") << QByteArray() << RecordVersion::Unreadable;
}

/** T15: 기록 파일의 판은 1이면 읽음, 1보다 큰 정수면 새 판, 그 밖(글·소수·0·배열·빈 파일)은 읽을 수 없음이에요(D25~D32). */
void AddonRecordsTest::test_T15_record_version()
{
    QFETCH(QByteArray, json);
    QFETCH(RecordVersion, version);
    QCOMPARE(recordVersion(json), version);
}

void AddonRecordsTest::test_T15_write_record_data()
{
    QTest::addColumn<QByteArray>("before");
    QTest::addColumn<QByteArray>("unreadableBefore");
    QTest::addColumn<RecordVersion>("found");
    QTest::addColumn<bool>("noPath");
    QTest::addColumn<bool>("result");
    QTest::addColumn<QByteArray>("after");
    QTest::addColumn<QByteArray>("unreadableAfter");
    const QByteArray fresh = R"({"values":{"k":1},"version":1})";
    const QByteArray newer = R"({"values":{"a":1},"version":2})";
    QTest::newRow("W1") << newer << QByteArray() << RecordVersion::Newer << false << false << newer << QByteArray();
    QTest::newRow("W2") << QByteArray("not json") << QByteArray() << RecordVersion::Unreadable << false << true << fresh
                        << QByteArray("not json");
    QTest::newRow("W3") << QByteArray("not json") << QByteArray("old") << RecordVersion::Unreadable << false << true << fresh
                        << QByteArray("old");
    QTest::newRow("W4") << QByteArray() << QByteArray() << RecordVersion::Readable << false << true << fresh << QByteArray();
    QTest::newRow("W5") << QByteArray(R"({"values":{"a":1},"version":1})") << QByteArray() << RecordVersion::Readable << false
                        << true << fresh << QByteArray();
    QTest::newRow("W6") << QByteArray() << QByteArray() << RecordVersion::Readable << true << false << QByteArray() << QByteArray();
}

/** T15: writeRecord는 새 판의 파일을 바이트 그대로 두고, 읽을 수 없던 파일은 .unreadable로 옮긴 뒤 쓰되 있던 .unreadable은
 *  그대로 두며, 기록 폴더를 모르면(빈 경로) 쓰지 않아요(W1~W6; 폴더의 파일은 이름순으로 봐요). */
void AddonRecordsTest::test_T15_write_record()
{
    QFETCH(QByteArray, before);
    QFETCH(QByteArray, unreadableBefore);
    QFETCH(RecordVersion, found);
    QFETCH(bool, noPath);
    QFETCH(bool, result);
    QFETCH(QByteArray, after);
    QFETCH(QByteArray, unreadableAfter);
    QTemporaryDir dir;
    const QString path = dir.filePath("settings.json");
    if (!before.isEmpty()) writeAll(path, before);
    if (!unreadableBefore.isEmpty()) writeAll(path + ".unreadable", unreadableBefore);
    QCOMPARE(writeRecord(noPath ? QString() : path, R"({"values":{"k":1},"version":1})", found), result);
    QStringList expected;
    if (!after.isEmpty()) expected << "settings.json";
    if (!unreadableAfter.isEmpty()) expected << "settings.json.unreadable";
    QCOMPARE(QDir(dir.path()).entryList(QDir::Files, QDir::Name), expected);
    QCOMPARE(readAll(path), after);
    QCOMPARE(readAll(path + ".unreadable"), unreadableAfter);
}

/** T15: problems.json은 한 줄에 키 이름순으로 쓰고(지역 시각도 +09:00을 붙여 씀), 읽을 때는 틀린 항목(시각 "bad", count 0)만
 *  버리며, 판 2의 파일은 읽지 않고 새 판으로 남겨요(E-파일). */
void AddonRecordsTest::test_T15_problems_file()
{
    const QByteArray bytes = writeProblems({mergedProblem()});
    QCOMPARE(bytes, QByteArray(R"({"problems":[{"app":"0.8.0","count":3,"file":"main.qml","kind":"runtime",)"
                               R"("lastTime":"2026-12-03T14:07:40+09:00","line":42,"text":"TypeError: x",)"
                               R"("time":"2026-12-03T14:05:11+09:00","version":"1.2.0"}],"version":1})"));
    const auto back = parseProblems(bytes);
    QCOMPARE(back.size(), 1);
    QCOMPARE(back.first().count, 3);
    QVERIFY(!back.first().sinceLoad);
    auto object = QJsonDocument::fromJson(bytes).object();
    auto list = object.value("problems").toArray();
    auto badTime = list.at(0).toObject();
    badTime.insert("time", "bad");
    auto zeroCount = list.at(0).toObject();
    zeroCount.insert("count", 0);
    list.append(badTime);
    list.append(zeroCount);
    object.insert("problems", list);
    QCOMPARE(parseProblems(QJsonDocument(object).toJson(QJsonDocument::Compact)).size(), 1);
    object.insert("version", 2);
    const QByteArray newer = QJsonDocument(object).toJson(QJsonDocument::Compact);
    QCOMPARE(parseProblems(newer).size(), 0);
    QCOMPARE(recordVersion(newer), RecordVersion::Newer);
}

void AddonRecordsTest::test_T15_clip_problem_data()
{
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("file");
    QTest::addColumn<int>("textPoints");
    QTest::addColumn<int>("textUnits");
    QTest::addColumn<QString>("textLast");
    QTest::addColumn<int>("filePoints");
    QTest::addColumn<QString>("fileLast");
    const QString smile = QString::fromUcs4(U"\U0001F600");
    QTest::newRow("E14") << QString(10000, 'x') << "main.qml" << 2000 << 2000 << QStringLiteral(u"…") << 8 << "l";
    QTest::newRow("E15") << QString(2000, 'x') << "main.qml" << 2000 << 2000 << "x" << 8 << "l";
    QTest::newRow("E16") << smile.repeated(2001) << QString(600, 'f') << 2000 << 3999 << QStringLiteral(u"…") << 500
                         << QStringLiteral(u"…");
    QTest::newRow("E17") << "TypeError: x" << QString(500, 'f') << 12 << 12 << "x" << 500 << "f";
}

/** T15: clipProblem은 글을 코드 포인트 2000개, 파일을 500개까지 두고 넘으면 앞 1999·499개에 …를 붙여요(대리 쌍을 가르지 않음; E14~E17). */
void AddonRecordsTest::test_T15_clip_problem()
{
    QFETCH(QString, text);
    QFETCH(QString, file);
    QFETCH(int, textPoints);
    QFETCH(int, textUnits);
    QFETCH(QString, textLast);
    QFETCH(int, filePoints);
    QFETCH(QString, fileLast);
    Problem p = mergedProblem();
    p.text = text;
    p.file = file;
    const Problem clipped = clipProblem(p);
    QCOMPARE(clipped.text.toUcs4().size(), textPoints);
    QCOMPARE(clipped.text.size(), textUnits);
    QCOMPARE(clipped.text.right(1), textLast);
    QCOMPARE(clipped.file.toUcs4().size(), filePoints);
    QCOMPARE(clipped.file.right(1), fileLast);
    QCOMPARE(clipped.time, p.time);
    QCOMPARE(clipped.kind, p.kind);
}

/** T15: "문제 복사" 글은 머리 넷 줄 뒤 문제마다 지역 시각·판·자리(파일 없으면 -)·글과, 두 번 이상이면 (×n)을 한 줄씩 써요. */
void AddonRecordsTest::test_T15_problems_text()
{
    Problem console = mergedProblem();
    console.count = 1;
    console.kind = QStringLiteral("console");
    console.file = QStringLiteral("Background.qml");
    console.line = 0;
    console.time = console.time.addMSecs(200);
    Problem unresponsive = mergedProblem();
    unresponsive.count = 1;
    unresponsive.kind = QStringLiteral("unresponsive");
    unresponsive.file.clear();
    unresponsive.line = 0;
    unresponsive.text = QStringLiteral("Not responding: stopped after 3148 ms");
    unresponsive.time = unresponsive.time.addMSecs(300);
    const QString text = problemsText("vehicle-glance", {mergedProblem(), console, unresponsive},
                                      {"1.2.0", "1.0", "0.8.0", "1.0", "folder"});
    QCOMPARE(text, QStringLiteral(u"Plugin: vehicle-glance 1.2.0 (API 1.0)\n"
                                  u"App: K-GroundControl 0.8.0 (plugin API 1.0)\n"
                                  u"Source: folder\n"
                                  u"Problems:\n"
                                  u"2026-12-03 14:05:11  v1.2.0  main.qml:42  TypeError: x  (×3)\n"
                                  u"2026-12-03 14:05:11  v1.2.0  Background.qml  TypeError: x\n"
                                  u"2026-12-03 14:05:11  v1.2.0  -  Not responding: stopped after 3148 ms\n"));
}

void AddonRecordsTest::test_T15_settings_data()
{
    QTest::addColumn<bool>("full");
    QTest::addColumn<QString>("key");
    QTest::addColumn<QVariant>("value");
    QTest::addColumn<SettingWrite>("result");
    QTest::addColumn<QByteArray>("file");
    QTest::addColumn<int>("size");
    const auto written = [](const QByteArray& inner) { return R"({"values":{)" + inner + R"(},"version":1})"; };
    const QByteArray none;
    QTest::newRow("F1") << false << "count" << QVariant(12) << SettingWrite::Written << written(R"("count":12)") << -1;
    QTest::newRow("F2") << false << "units" << QVariant("m") << SettingWrite::Written << written(R"("units":"m")") << -1;
    QTest::newRow("F3") << false << "a.b_c-D9" << QVariant(true) << SettingWrite::Written << written(R"("a.b_c-D9":true)") << -1;
    QTest::newRow("F4") << false << "" << QVariant(1) << SettingWrite::BadKey << none << -1;
    QTest::newRow("F5") << false << QString(64, 'k') << QVariant(1) << SettingWrite::Written
                        << written("\"" + QByteArray(64, 'k') + "\":1") << -1;
    QTest::newRow("F6") << false << QString(65, 'k') << QVariant(1) << SettingWrite::BadKey << none << -1;
    QTest::newRow("F7") << false << "with space" << QVariant(1) << SettingWrite::BadKey << none << -1;
    QTest::newRow("F8") << false << QStringLiteral(u"한글") << QVariant(1) << SettingWrite::BadKey << none << -1;
    QTest::newRow("F9") << false << "x" << QVariant() << SettingWrite::NotJson << none << -1;
    QTest::newRow("F10") << false << "x" << QVariant::fromValue(nullptr) << SettingWrite::Written << written(R"("x":null)") << -1;
    const double nan = std::numeric_limits<double>::quiet_NaN();
    QTest::newRow("F11") << false << "x" << QVariant(nan) << SettingWrite::NotJson << none << -1;
    QTest::newRow("F12") << false << "x" << QVariant(QVariantList{1, "a", QVariant::fromValue(nullptr)}) << SettingWrite::Written
                         << written(R"("x":[1,"a",null])") << -1;
    QTest::newRow("F13") << false << "x" << QVariant(QVariantList{1, QVariant()}) << SettingWrite::NotJson << none << -1;
    const QVariantMap map{{"a", 1}, {"b", QVariantMap{{"c", QVariantList{2}}}}};
    QTest::newRow("F14") << false << "x" << QVariant(map) << SettingWrite::Written << written(R"("x":{"a":1,"b":{"c":[2]}})") << -1;
    QTest::newRow("F15") << false << "x" << QVariant(QVariantMap{{"a", nan}}) << SettingWrite::NotJson << none << -1;
    QTest::newRow("F16") << false << "x" << QVariant(QDateTime::currentDateTime()) << SettingWrite::NotJson << none << -1;
    QTest::newRow("F17") << false << "x" << QVariant(std::pow(2.0, 53) + 2) << SettingWrite::Written
                         << written(R"("x":9007199254740994)") << -1;
    QTest::newRow("F18") << true << "k000" << QVariant(7) << SettingWrite::Written << written(R"("k000":7)") << -1;
    QTest::newRow("F19") << true << "k256" << QVariant(7) << SettingWrite::TooMany << none << -1;
    QTest::newRow("F20") << false << "big" << QVariant(QString(65503, 'x')) << SettingWrite::Written << none << 65536;
    QTest::newRow("F21") << false << "big" << QVariant(QString(65504, 'x')) << SettingWrite::TooLarge << none << -1;
    QTest::newRow("F22") << false << "deep" << nested(32, false) << SettingWrite::Written << none << 97;
    QTest::newRow("F23") << false << "deep" << nested(33, false) << SettingWrite::NotJson << none << -1;
    QTest::newRow("F24") << false << "deep" << nested(32, true) << SettingWrite::Written << none << 225;
    QTest::newRow("F25") << false << "deep" << nested(33, true) << SettingWrite::NotJson << none << -1;
}

/** T15: 자기 설정은 키 [A-Za-z0-9._-] 1~64자, JSON으로 쓸 수 있는 값(undefined·NaN·Date는 안 됨, 2^53+2는 그대로), 깊이 32단,
 *  키 256개(있는 키는 바꿈), 파일 64 KiB(정확히 65 536은 됨)까지 받아요(F1~F25; F18·F19는 k000~k255가 든 표에서). */
void AddonRecordsTest::test_T15_settings()
{
    QFETCH(bool, full);
    QFETCH(QString, key);
    QFETCH(QVariant, value);
    QFETCH(SettingWrite, result);
    QFETCH(QByteArray, file);
    QFETCH(int, size);
    QJsonObject values;
    if (full)
        for (int i = 0; i < 256; ++i) values.insert(QStringLiteral("k%1").arg(i, 3, 10, QLatin1Char('0')), i);
    QJsonObject updated;
    QCOMPARE(checkSetting(values, key, value, &updated), result);
    if (result != SettingWrite::Written) return;
    const QByteArray bytes = writeSettings(full ? QJsonObject{{key, updated.value(key)}} : updated);
    if (!file.isEmpty()) QCOMPARE(bytes, file);
    if (size >= 0) QCOMPARE(writeSettings(updated).size(), size);
    if (key == QLatin1String("deep")) QVERIFY(parseSettings(writeSettings(updated)).contains("deep"));
    if (full) QCOMPARE(updated.size(), 256);
}

/** T15: parseSettings는 규칙에 맞지 않는 키를 버려요({"ok":1,"bad key":2} → [ok]). */
void AddonRecordsTest::test_T15_parse_settings_drops_bad_keys()
{
    QCOMPARE(parseSettings(R"({"version":1,"values":{"ok":1,"bad key":2}})").keys(), QStringList{"ok"});
}

/** T15 H-출처: source.json·previous.json(keptAt)을 이름순 Compact로 쓰고 다시 읽어요. url이 주인·저장소와 다르거나 kind가 틀리면 읽지 않고,
 *  pluginVersion이 지금 plugin.json의 version과 다르면 그 출처를 쓰지 않아요(손으로 바꾼 폴더). */
void AddonRecordsTest::test_T15_source_records()
{
    const QByteArray source(R"({"commit":"3f2a9c1d5e7b8a90c1d2e3f4a5b6c7d8e9f0a1b2","installedAt":"2026-12-03T14:02:00+09:00",)"
                            R"("kind":"branch","owner":"sar-lab","pluginVersion":"1.1.0","ref":"main","repo":"kgc-search",)"
                            R"("url":"https://github.com/sar-lab/kgc-search","version":1})");
    const QByteArray previous(R"({"commit":"3f2a9c1d5e7b8a90c1d2e3f4a5b6c7d8e9f0a1b2","installedAt":"2026-12-03T14:02:00+09:00",)"
                              R"("keptAt":"2026-12-04T09:30:00+09:00","kind":"branch","owner":"sar-lab","pluginVersion":"1.1.0",)"
                              R"("ref":"main","repo":"kgc-search","url":"https://github.com/sar-lab/kgc-search","version":1})");
    SourceRecord record{"https://github.com/sar-lab/kgc-search", "sar-lab", "kgc-search", "branch", "main",
                        "3f2a9c1d5e7b8a90c1d2e3f4a5b6c7d8e9f0a1b2", QDateTime(QDate(2026, 12, 3), QTime(14, 2)), "1.1.0", {}};
    QCOMPARE(writeSource(record), source);
    record.keptAt = QDateTime(QDate(2026, 12, 4), QTime(9, 30));
    QCOMPARE(writeSource(record), previous);
    const auto read = parseSource(source);
    QVERIFY(read.has_value());
    QCOMPARE(writeSource(*read), source);
    QCOMPARE(parseSource(previous)->keptAt, record.keptAt);
    QVERIFY(!parseSource(QByteArray(source).replace("https://github.com/sar-lab/kgc-search", "https://github.com/other/x")));
    QVERIFY(!parseSource(QByteArray(source).replace(R"("kind":"branch")", R"("kind":"tag")")));
    Manifest manifest;
    manifest.version = QStringLiteral("1.1.0");
    QVERIFY(sourceApplies(*read, manifest));
    manifest.version = QStringLiteral("1.2.0");
    QVERIFY(!sourceApplies(*read, manifest));
}

QTEST_APPLESS_MAIN(AddonRecordsTest)
#include "test_T15_addon_records.moc"
