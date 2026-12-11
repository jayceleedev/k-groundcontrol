// [0.8.0 T12] specs/features/0.8.0-addon-code.md
#include "ZipExtract.h"
#include "ZipRules.h"
#include <QDirIterator>
#include <QTemporaryDir>
#include <QtTest>
#include <atomic>
using namespace kgc::addon;
namespace {
constexpr quint64 kMiB = 1024 * 1024;
QString ruleName(ZipRule rule)
{
    static const QStringList names{"TooMany", "NotUtf8", "BadName", "LongName", "Special", "Encrypted", "Method", "Layout",
        "NoManifest", "Duplicate", "TooLarge", "TotalTooLarge", "Native", "Crc", "SizeMismatch", "NoCommit"};
    return names.at(static_cast<int>(rule));
}
// (나)의 항목: 만든 체계 20, deflate, 암호화 없음, 따로 적지 않으면 외부 속성 0·크기 1이에요.
ZipEntry entry(const QString& name, quint64 size = 1, quint32 attr = 0)
{
    return ZipEntry{name.toUtf8(), 20, attr, 8, false, size};
}
// 이름을 바이트 그대로 넣는 항목이에요(UTF-8이 아닌 이름을 만들 때 써요).
ZipEntry rawEntry(const QByteArray& name)
{
    return ZipEntry{name, 20, 0, 8, false, 1};
}
struct PlanRow { const char* name; QList<ZipEntry> entries; QString result; };
// "t/plugin.json"과 그 뒤 한 항목이에요.
QList<ZipEntry> withManifest(const QString& name, quint64 size = 1, quint32 attr = 0)
{
    return {entry(QStringLiteral("t/plugin.json")), entry(name, size, attr)};
}
QList<ZipEntry> manyEntries(int count)
{
    QList<ZipEntry> entries{entry(QStringLiteral("t/plugin.json"))};
    for (int i = 1; i < count; ++i) entries.append(entry(QStringLiteral("t/f%1.qml").arg(i)));
    return entries;
}
QList<ZipEntry> fourBig(quint64 manifestSize)
{
    QList<ZipEntry> entries{entry(QStringLiteral("t/plugin.json"), manifestSize)};
    for (int i = 0; i < 4; ++i) entries.append(entry(QStringLiteral("t/p%1").arg(i), 16 * kMiB));
    return entries;
}
QList<PlanRow> planRows()
{
    const QString a100(100, u'a');
    const QString b100(100, u'b');
    const QString top(120, u'x');
    const QString ok = QStringLiteral("ok files [plugin.json,%1] folders []");
    const QString bad = QStringLiteral("BadName — name not allowed: %1");
    QList<PlanRow> rows{
        {"J26", manyEntries(2000), "ok, 2000 files"},
        {"J27", manyEntries(2001), "TooMany — more than 2000 entries (2001)"},
        {"J28", withManifest("t/big", 16 * kMiB), ok.arg("big")},
        {"J29", withManifest("t/big", 16 * kMiB + 1), "TooLarge — file larger than 16 MiB: t/big"},
        {"J30", fourBig(0), "ok files [plugin.json,p0,p1,p2,p3] folders []"},
        {"J31", fourBig(1), "TotalTooLarge — files larger than 64 MiB in total"},
        {"J51", withManifest("t/plugin.json/"), "Duplicate — same name twice: plugin.json"},
        {"J52", {entry("t/"), entry("t/plugin.json"), entry("t/sub/"), entry("t/sub/a.qml")},
         "ok files [plugin.json,sub/a.qml] folders [sub]"},
        {"J53", withManifest("t/s/" + a100), ok.arg("s/" + a100)},
        {"J54", withManifest("t/" + QString(99, u'a') + "/" + b100), ok.arg(QString(99, u'a') + "/" + b100)},
        {"J55", withManifest("t/" + a100 + "/" + b100), "LongName — name too long: " + a100 + "/" + b100},
        {"J56", withManifest("t/x", 1, 0x41ED0000), ok.arg("x")},
        {"J57", withManifest("t/x", 1, 0x81A40000), ok.arg("x")},
        {"J58", withManifest("t/x", 1, 0x11B60000), "Special — link or special file: t/x"},
        {"J59", withManifest("t/x", 1, 0xA1FF0000), "Special — link or special file: t/x"},
        {"J60", withManifest("t/x", 1, 0x10), ok.arg("x")},
        {"J61", {entry("plugin.json"), entry("top/a.qml")}, ok.arg("top/a.qml")},
        {"J62", {entry("t/plugin.json"), entry("t/A/x.qml"), entry("t/a/y.qml")}, "ok files [plugin.json,A/x.qml,a/y.qml] folders []"},
        {"J63", withManifest("t/lib/thing.DLL"), "Native — native code: lib/thing.DLL"},
        {"J64", withManifest("t/lib/thing.dylib"), "Native — native code: lib/thing.dylib"},
        {"J65", withManifest("t/lib/thing.so.1"), ok.arg("lib/thing.so.1")},
        {"J66", {}, "NoManifest — no plugin.json"},
        {"J69", withManifest("t/" + QString(90, u'한') + ".qml"), "LongName — name too long: " + QString(90, u'한') + ".qml"},
        {"J70", withManifest("t/" + QString(80, u'한') + ".qml"), ok.arg(QString(80, u'한') + ".qml")},
        {"J71", {entry(top + "/plugin.json"), entry(top + "/Panel.qml")}, ok.arg("Panel.qml")},
        {"J72", {entry(top + "/plugin.json"), entry(top + "/" + QString(101, u'a') + ".qml")},
         "LongName — name too long: " + QString(101, u'a') + ".qml"},
        {"J73", withManifest("t/Panel.qmlc"), "Native — native code: Panel.qmlc"},
        {"J74", withManifest("t/lib/util.jsc"), "Native — native code: lib/util.jsc"},
        {"J75", withManifest("t/lib/util.mjsc"), "Native — native code: lib/util.mjsc"},
    };
    const QList<std::pair<const char*, QString>> badNames{{"J32", "t/aux"}, {"J33", "t/Aux.txt"}, {"J34", "t/COM1.qml"},
        {"J35", "t/lpt9"}, {"J36", "t/COM¹"}, {"J37", "t/CONIN$"}, {"J38", "t/conout$.log"}, {"J41", "t/a<b"}, {"J42", "t/a|b"},
        {"J43", "t/a?b"}, {"J44", "t/a*b"}, {"J45", "t/a\"b"}, {"J48", "t/space "}, {"J49", "t/./x"}, {"J50", "t//x"},
        {"J67", "t/nul .txt"}, {"J68", "t/COM1 .qml"}};
    for (const auto& [name, path] : badNames) rows.append({name, withManifest(path), bad.arg(path)});
    rows.append({"J46", withManifest(QStringLiteral("t/a\x01" "b")), bad.arg("t/a\\x01b")});
    rows.append({"J47", withManifest(QStringLiteral("t/a\x7f" "b")), bad.arg("t/a\\x7Fb")});
    // 끝에서 잘린 다바이트 글자는 짧은 이름으로 빠지지 않고 NotUtf8이에요. 너무 긴 꼴(C0 AF)도 그대로 오류예요(PM 메모 14).
    const QString notUtf8 = QStringLiteral("NotUtf8 — name is not UTF-8: entry 1");
    rows.append({"N14-cut-3byte", {entry("t/plugin.json"), rawEntry("t/x\xE2\x82")}, notUtf8});
    rows.append({"N14-cut-manifest", {entry("t/a.qml"), rawEntry("t/plugin.json\xC3")}, notUtf8});
    rows.append({"N14-overlong", {entry("t/plugin.json"), rawEntry("t/\xC0\xAF")}, notUtf8});
    rows.append({"J39", withManifest("t/CON0"), ok.arg("CON0")});
    rows.append({"J40", withManifest("t/COMX"), ok.arg("COMX")});
    return rows;
}
QString planText(const std::expected<ZipPlan, ZipFault>& plan)
{
    if (!plan) return ruleName(plan.error().rule) + QStringLiteral(" — ") + zipFaultText(plan.error());
    if (plan->files.size() > 100) return QStringLiteral("ok, %1 files").arg(plan->files.size());
    QStringList files;
    for (const ZipFile& file : plan->files) files << file.path;
    return QStringLiteral("ok files [%1] folders [%2]").arg(files.join(u','), plan->folders.join(u','));
}
QStringList writtenFiles(const QString& folder)
{
    QStringList files;
    QDirIterator it(folder, QDir::Files | QDir::Hidden, QDirIterator::Subdirectories);
    while (it.hasNext()) files << QDir(folder).relativeFilePath(it.next());
    files.sort();
    return files;
}
QByteArray eocd(const QByteArray& comment)
{
    QByteArray record("PK\x05\x06");
    record += QByteArray(16, '\0');
    record += static_cast<char>(comment.size() & 0xff);
    record += static_cast<char>(comment.size() >> 8);
    return record + comment;
}
void putLe(QByteArray& out, quint64 value, int bytes)
{
    for (int i = 0; i < bytes; ++i) out += static_cast<char>((value >> (8 * i)) & 0xff);
}
// 손으로 짜는 zip 항목이에요. zip64가 참이면 크기 칸을 0xFFFFFFFF로 두고 크기는 zip64 덧붙임에 적어요.
struct RawFile { QByteArray name; quint16 method = 0; QByteArray data; quint64 declared = 0; bool zip64 = false; };
QByteArray zip64Extra(const RawFile& file)
{
    if (!file.zip64) return {};
    QByteArray extra;
    putLe(extra, 0x0001, 2);
    putLe(extra, 16, 2);
    putLe(extra, file.declared, 8);
    putLe(extra, static_cast<quint64>(file.data.size()), 8);
    return extra;
}
// 머리(지역 또는 중앙)의 크기·이름 부분이에요. CRC는 0이에요: 크기를 먼저 보므로 이 시험에는 상관없어요.
QByteArray headerTail(const RawFile& file)
{
    QByteArray out;
    putLe(out, file.method, 2);
    putLe(out, 0, 8);
    putLe(out, file.zip64 ? 0xFFFFFFFFu : static_cast<quint64>(file.data.size()), 4);
    putLe(out, file.zip64 ? 0xFFFFFFFFu : file.declared, 4);
    putLe(out, static_cast<quint64>(file.name.size()), 2);
    putLe(out, static_cast<quint64>(zip64Extra(file).size()), 2);
    return out;
}
QByteArray buildZip(const QList<RawFile>& files)
{
    QByteArray zip;
    QByteArray central;
    for (const RawFile& file : files) {
        const auto offset = static_cast<quint64>(zip.size());
        zip += "PK\x03\x04";
        putLe(zip, 45, 2);       // 풀 때 필요한 판 4.5(zip64)
        putLe(zip, 0, 2);        // 비트 깃발
        zip += headerTail(file) + file.name + zip64Extra(file) + file.data;
        central += "PK\x01\x02";
        putLe(central, 0x032d, 2);    // 만든 체계 Unix, 판 4.5
        putLe(central, 45, 2);
        putLe(central, 0, 2);
        central += headerTail(file);
        putLe(central, 0, 6);    // 주석 길이, 디스크, 내부 속성
        putLe(central, 0, 4);    // 외부 속성
        putLe(central, offset, 4);
        central += file.name + zip64Extra(file);
    }
    QByteArray end("PK\x05\x06");
    putLe(end, 0, 4);
    putLe(end, static_cast<quint64>(files.size()), 2);
    putLe(end, static_cast<quint64>(files.size()), 2);
    putLe(end, static_cast<quint64>(central.size()), 4);
    putLe(end, static_cast<quint64>(zip.size()), 4);
    putLe(end, 0, 2);
    return zip + central + end;
}
}
class ZipRulesTest : public QObject {
    Q_OBJECT
private slots:
    void test_T12_fixture_zips_data();
    void test_T12_fixture_zips();
    void test_T12_plan_zip_data();
    void test_T12_plan_zip();
    void test_T12_zip_comment();
    void test_T12_short_entry_data();
    void test_T12_short_entry();
};
void ZipRulesTest::test_T12_fixture_zips_data()
{
    QTest::addColumn<QString>("zip");
    QTest::addColumn<QString>("rule");
    QTest::addColumn<QString>("detail");
    QTest::addColumn<QString>("commit");
    QTest::addColumn<QString>("files");
    const QString sha = QStringLiteral("3f2a9c1d5e7b8a90c1d2e3f4a5b6c7d8e9f0a1b2");
    const QString flat = QStringLiteral("plugin.json, Panel.qml, icon.svg");
    QTest::newRow("J1") << "abs-path" << "BadName" << "name not allowed: /tmp/evil_abs.txt" << "" << "";
    QTest::newRow("J2") << "backslash" << "BadName" << "name not allowed: demo-main\\..\\..\\evil.txt" << "" << "";
    QTest::newRow("J3") << "bad-crc" << "Crc" << "damaged: Panel.qml" << "" << "";
    QTest::newRow("J4") << "big-declared" << "TooLarge" << "file larger than 16 MiB: demo-main/big.bin" << "" << "";
    QTest::newRow("J5") << "case-dup" << "Duplicate" << "same name twice: Main.qml" << "" << "";
    QTest::newRow("J6") << "device-name" << "BadName" << "name not allowed: demo-main/CON.qml" << "" << "";
    QTest::newRow("J7") << "drive-letter" << "BadName" << "name not allowed: C:/evil.txt" << "" << "";
    QTest::newRow("J8") << "encrypted" << "Encrypted" << "encrypted: demo-main/plugin.json" << "" << "";
    QTest::newRow("J9") << "good-flat" << "NoCommit" << "no commit in the zip comment" << "" << flat;
    QTest::newRow("J10") << "good-top" << "ok" << "–" << sha << flat + ", 자료/설명.txt";
    QTest::newRow("J11") << "long-segment" << "LongName" << "name too long: " + QString(101, u'a') + ".qml" << "" << "";
    QTest::newRow("J12") << "lying-size" << "SizeMismatch" << "size differs from the zip: zeros.bin" << "" << "";
    QTest::newRow("J13") << "method-bzip2" << "Method" << "compression not supported: demo-main/plugin.json" << "" << "";
    QTest::newRow("J14") << "native-so" << "Native" << "native code: lib/libgimbal.so" << "" << "";
    QTest::newRow("J15") << "nested-manifest" << "NoManifest" << "no plugin.json" << "" << "";
    QTest::newRow("J16") << "no-comment" << "NoCommit" << "no commit in the zip comment" << "" << flat + ", 자료/설명.txt";
    QTest::newRow("J17") << "no-manifest" << "NoManifest" << "no plugin.json" << "" << "";
    QTest::newRow("J18") << "not-utf8" << "NotUtf8" << "name is not UTF-8: entry 1" << "" << "";
    QTest::newRow("J19") << "qmldir-plugin" << "Native" << "native code: lib/qmldir" << "" << "";
    QTest::newRow("J20") << "same-name" << "Duplicate" << "same name twice: main.qml" << "" << "";
    QTest::newRow("J21") << "slip-dotdot" << "BadName" << "name not allowed: demo-main/../../evil.txt" << "" << "";
    QTest::newRow("J22") << "symlink" << "Special" << "link or special file: demo-main/link.qml" << "" << "";
    QTest::newRow("J23") << "total-declared" << "TotalTooLarge" << "files larger than 64 MiB in total" << "" << "";
    QTest::newRow("J24") << "trailing-dot" << "BadName" << "name not allowed: demo-main/notes." << "" << "";
    QTest::newRow("J25") << "two-top" << "Layout" << "more than one top folder" << "" << "";
}
/** T12 (가): 고정 zip 25개를 일꾼이 부르는 extractZip으로 풀어요. 규칙·풀기·NoCommit의 차례와 글, 커밋, 쓴 파일이 벡터와 같아요. */
void ZipRulesTest::test_T12_fixture_zips()
{
    QFETCH(QString, zip);
    QFETCH(QString, rule);
    QFETCH(QString, detail);
    QFETCH(QString, commit);
    QFETCH(QString, files);
    QFile file(QStringLiteral(KGC_TEST_DATA "/%1.zip").arg(zip));
    QVERIFY(file.open(QIODevice::ReadOnly));
    QTemporaryDir staging;
    QVERIFY(staging.isValid());
    const std::atomic<bool> cancel{false};
    const ZipOutcome outcome = extractZip(file.readAll(), staging.path(), cancel);
    QVERIFY(outcome.writeFailed.isEmpty());
    QVERIFY(!outcome.cancelled);
    QCOMPARE(outcome.fault ? ruleName(outcome.fault->rule) : QStringLiteral("ok"), rule);
    QCOMPARE(outcome.fault ? zipFaultText(*outcome.fault) : QStringLiteral("–"), detail);
    QCOMPARE(QString::fromLatin1(outcome.commit), commit);
    if (!files.isEmpty()) {
        QStringList expected = files.split(QStringLiteral(", "));
        expected.sort();
        QCOMPARE(writtenFiles(staging.path()), expected);
    }
}
void ZipRulesTest::test_T12_plan_zip_data()
{
    QTest::addColumn<int>("row");
    const QList<PlanRow> rows = planRows();
    for (int i = 0; i < rows.size(); ++i) QTest::newRow(rows.at(i).name) << i;
}
/** T12 (나): 항목 목록의 규칙(개수·크기·이름·장치 이름·링크·모양·대소문자·길이·네이티브 코드)을 planZip에 바로 넣어 봐요. */
void ZipRulesTest::test_T12_plan_zip()
{
    QFETCH(int, row);
    const PlanRow plan = planRows().at(row);
    QCOMPARE(planText(planZip(plan.entries)), plan.result);
}
/** T12: EOCD 주석은 길이 칸이 파일 끝에 닿는 기록의 것이에요(주석 안의 "PK\5\6"에 속지 않음). 없거나 짧으면 빈 값이에요. */
void ZipRulesTest::test_T12_zip_comment()
{
    const QByteArray sha("3f2a9c1d5e7b8a90c1d2e3f4a5b6c7d8e9f0a1b2");
    QCOMPARE(zipComment("PK\x03\x04 local data " + eocd(sha)), sha);
    QCOMPARE(zipComment("PK\x03\x04 local data " + eocd({})), QByteArray());
    const QByteArray tricky("xxPK\x05\x06");
    QCOMPARE(zipComment("PK\x03\x04 local data " + eocd(tricky)), tricky);
    QCOMPARE(zipComment(QByteArray::fromHex("8f3a01c47d22e95b6610")), QByteArray());
    // 주석 안의 서명이 끝에서 4바이트보다 멀리 있어 실제로 먼저 만나는 줄이에요(PM 메모 16).
    const QByteArray reached = QByteArray("xxPK\x05\x06") + QByteArray(20, 'z');
    QCOMPARE(zipComment("PK\x03\x04 local data " + eocd(reached)), reached);
}
void ZipRulesTest::test_T12_short_entry_data()
{
    QTest::addColumn<int>("method");
    QTest::addColumn<QByteArray>("data");
    QTest::addColumn<bool>("zip64");
    const QByteArray ten(10, 'a');
    // 저장 항목은 압축·원래 크기가 같아야 miniz가 열어 줘서, 두 크기를 zip64 덧붙임에 따로 적어요.
    QTest::newRow("N15-stored") << 0 << ten << true;
    // deflate의 저장 블록 하나(끝 블록, 길이 10)예요.
    QTest::newRow("N15-deflate") << 8 << QByteArray("\x01\x0a\x00\xf5\xff", 5) + ten << false;
}
/** T12: 선언(20)보다 짧게(10) 끝난 항목은 Crc가 아니라 SizeMismatch예요(§7.6 풀기 3, PM 메모 15). 저장·deflate 둘 다요. */
void ZipRulesTest::test_T12_short_entry()
{
    QFETCH(int, method);
    QFETCH(QByteArray, data);
    QFETCH(bool, zip64);
    const QByteArray zip = buildZip({RawFile{"plugin.json", 0, {}, 0, false},
                                     RawFile{"a.bin", static_cast<quint16>(method), data, 20, zip64}});
    QTemporaryDir staging;
    QVERIFY(staging.isValid());
    const std::atomic<bool> cancel{false};
    const ZipOutcome outcome = extractZip(zip, staging.path(), cancel);
    QVERIFY(outcome.writeFailed.isEmpty());
    QVERIFY(outcome.fault.has_value());
    QCOMPARE(ruleName(outcome.fault->rule) + QStringLiteral(" — ") + zipFaultText(*outcome.fault),
             QStringLiteral("SizeMismatch — size differs from the zip: a.bin"));
}
QTEST_APPLESS_MAIN(ZipRulesTest)
#include "test_T12_zip_rules.moc"
