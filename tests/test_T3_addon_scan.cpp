// [0.8.3 12.3] specs/features/0.8.3-addon-code.md
// [0.8.0 10.3.1 9.13] specs/features/0.8.0-addon-code.md
// [0.8.0 10.3.1] specs/features/0.8.0-addon-code.md
// [0.8.0 T3] specs/features/0.8.0-addon-code.md
#include "FolderScan.h"
#include "Manifest.h"
#include "PluginOrder.h"
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QTemporaryDir>
#include <QtTest>
#include <filesystem>
#include <system_error>
using namespace kgc::addon;
namespace {
const QByteArray kPanel = "import QtQuick\nItem {}\n";

// 파일을 만들고 필요한 폴더도 함께 만들어요.
void writeFile(const QString& path, const QByteArray& bytes)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly));
    QCOMPARE(file.write(bytes), bytes.size());
}
QByteArray manifestFor(const QString& id, const QByteArray& extra = {}, const QByteArray& api = "1.0")
{
    return R"({"id":")" + id.toUtf8() + R"(","name":"N","version":"1.0.0","apiVersion":")" + api
           + R"(","author":"A","panel":"Panel.qml")" + extra + "}";
}
// 플러그인 하나: plugin.json과 Panel.qml이에요.
void writePlugin(const QString& folder, const QString& id, const QByteArray& extra = {}, const QByteArray& api = "1.0")
{
    writeFile(folder + "/plugin.json", manifestFor(id, extra, api));
    writeFile(folder + "/Panel.qml", kPanel);
}
// Windows의 QFile::link는 .lnk 바로 가기를 만들어서 이름이 달라져요.
QString linkName(const QString& name)
{
#ifdef Q_OS_WIN
    return name + ".lnk";
#else
    return name;
#endif
}
// 저장소 고정물을 숨은 폴더까지 그대로 복사해요.
void copyTree(const QString& from, const QString& to)
{
    QDirIterator it(from, QDir::AllEntries | QDir::Hidden | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        const QString target = to + "/" + QDir(from).relativeFilePath(it.filePath());
        if (it.fileInfo().isDir()) QDir().mkpath(target);
        else {
            QDir().mkpath(QFileInfo(target).absolutePath());
            QVERIFY(QFile::copy(it.filePath(), target));
        }
    }
}
// 부분이 panel 없이 cell 하나뿐인 plugin.json이에요(C20·C21).
QByteArray cellOnlyManifest(const QString& id)
{
    return R"({"id":")" + id.toUtf8() + R"(","name":"N","version":"1.0.0","apiVersion":"1.2","author":"A","cell":"Cell.qml"})";
}
// window·cell·mapLayer 파일 차례를 보는 폴더들이에요(C18~C21, 빠진 mapLayer 파일).
void writePartPlugins(const QString& parts)
{
    const QByteArray windowCell = R"(,"window":"Window.qml","cell":"Cell.qml")";
    writePlugin(parts + "/missing-window", "missing-window", windowCell);
    writePlugin(parts + "/missing-cell", "missing-cell", windowCell);
    writeFile(parts + "/missing-cell/Window.qml", kPanel);
    writeFile(parts + "/cell-dir/plugin.json", cellOnlyManifest("cell-dir"));
    QVERIFY(QDir().mkpath(parts + "/cell-dir/Cell.qml"));
    writeFile(parts + "/cell-only/plugin.json", cellOnlyManifest("cell-only"));
    writeFile(parts + "/cell-only/Cell.qml", kPanel);
    writePlugin(parts + "/missing-layer", "missing-layer", R"(,"mapLayer":"Layer.qml")", "1.1");
}
QList<Found> g_scanned;
QList<Found> g_parts12;
QList<Found> g_fixtures10;
QList<Found> g_fixtures11;
QList<Found> g_examples10;
QList<Found> g_examples11;
bool g_linkMade = false;
QTemporaryDir* g_dir = nullptr;

const Found* foundNamed(const QList<Found>& list, const QString& name)
{
    for (const Found& found : list)
        if (found.folderName == name) return &found;
    return nullptr;
}
// 예시의 plugin.json을 읽은 값이 §9.12(예시 1)·§9.13(예시 2)의 파일과 같은지 봐요(규칙에서 벗어나면 CI에서 잡혀요).
void compareExampleManifest(const QString& folder)
{
    QFile file(QStringLiteral(KGC_EXAMPLES) + "/" + folder + "/plugin.json");
    QVERIFY(file.open(QIODevice::ReadOnly));
    const auto manifest = parseManifest(file.readAll());
    QVERIFY(manifest.has_value());
    QCOMPARE(manifest->id, folder);
    QCOMPARE(manifest->version, QStringLiteral("1.0.0"));
    QCOMPARE(manifest->author, QStringLiteral("K-GroundControl"));
    QCOMPARE(manifest->panel, QStringLiteral("Panel.qml"));
    if (folder == QStringLiteral("vehicle-glance")) {
        QCOMPARE(textIn(manifest->name, "ko"), QStringLiteral("기체 한눈에"));
        QCOMPARE(textIn(manifest->name, "en"), QStringLiteral("Vehicle glance"));
        QCOMPARE(manifest->apiVersion, QStringLiteral("1.0"));
        QCOMPARE(textIn(manifest->description, "en"), QStringLiteral("Mode, altitude, battery and VFR_HUD of the active vehicle"));
        QCOMPARE(manifest->icon, QStringLiteral("icon.svg"));
        QCOMPARE(manifest->background, QStringLiteral("Background.qml"));
        QCOMPARE(manifest->mapLayer, QString());
        return;
    }
    // 예시 2는 이름이 글 하나라 어느 언어로 골라도 같고, 아이콘이 없어 앱의 퍼즐 아이콘을 써요.
    QCOMPARE(textIn(manifest->name, "ko"), QStringLiteral("SITL tools"));
    QCOMPARE(textIn(manifest->name, "en"), QStringLiteral("SITL tools"));
    QCOMPARE(manifest->apiVersion, QStringLiteral("1.1"));
    QCOMPARE(textIn(manifest->description, "en"),
             QStringLiteral("Mode, command, parameter and raw message buttons and a circle around home, for ArduCopter SITL"));
    QCOMPARE(manifest->icon, QString());
    QCOMPARE(manifest->background, QString());
    QCOMPARE(manifest->mapLayer, QStringLiteral("Layer.qml"));
}
}
class AddonScanTest : public QObject {
    Q_OBJECT
private slots:
    void initTestCase();
    void cleanupTestCase() { delete g_dir; }
    void test_T3_scan_data();
    void test_T3_scan();
    void test_T3_scan_lists_only_folders();
    void test_T3_window_cell_data();
    void test_T3_window_cell();
    void test_T3_order_data();
    void test_T3_order();
    void test_T3_fixtures_data();
    void test_T3_fixtures();
};

void AddonScanTest::initTestCase()
{
    g_dir = new QTemporaryDir;
    QVERIFY(g_dir->isValid());
    const QString plugins = g_dir->filePath("plugins");
    writePlugin(plugins + "/Gimbal Pad", "gimbal-pad");
    writeFile(plugins + "/bad-json/plugin.json", "{\n\"id\": \"bad-json\",\n\"name\": x\n}");
    writeFile(plugins + "/folder-dir-panel/plugin.json", manifestFor("folder-dir-panel"));
    QVERIFY(QDir().mkpath(plugins + "/folder-dir-panel/Panel.qml"));
    writePlugin(plugins + "/vehicle-glance", "vehicle-glance");
    writeFile(plugins + "/vehicle-glance/qmldir", "module Glance\nsingleton Shared 1.0 Shared.qml\n");
    writePlugin(plugins + "/inner-link", "inner-link");
    QVERIFY(QFile::link(plugins + "/vehicle-glance/Panel.qml", plugins + "/inner-link/" + linkName("Shared.qml")));
    writePlugin(plugins + "/missing-file", "missing-file", R"(,"icon":"icon.svg")");
    writePlugin(plugins + "/native-qmldir", "native-qmldir");
    writeFile(plugins + "/native-qmldir/lib/qmldir", "module Lib\noptional plugin thing\n");
    writePlugin(plugins + "/native-so", "native-so");
    writeFile(plugins + "/native-so/lib/libthing.SO", "\x7f" "ELF");
    writePlugin(plugins + "/needs-api-2", "needs-api-2", {}, "2.0");
    writeFile(plugins + "/no-manifest/Panel.qml", kPanel);
    QVERIFY(QFile::link(plugins + "/vehicle-glance", plugins + "/" + linkName("top-link")));
    writePlugin(plugins + "/compiled-qmlc", "compiled-qmlc");
    writeFile(plugins + "/compiled-qmlc/Panel.qmlc", "qv4cdata");
    writePlugin(plugins + "/compiled-js", "compiled-js");
    writeFile(plugins + "/compiled-js/lib/util.mjs", "export const a = 1\n");
    writeFile(plugins + "/compiled-js/lib/util.mjsc", "qv4cdata");
    writePlugin(plugins + "/qmldir-quoted", "qmldir-quoted");
    writeFile(plugins + "/qmldir-quoted/lib/qmldir", "module Lib\n\"plugin\" thing\n");
    writePlugin(plugins + "/qmldir-bom", "qmldir-bom");
    writeFile(plugins + "/qmldir-bom/lib/qmldir", "\xEF\xBB\xBFplugin thing\n");
    const QByteArray big = "module Lib\n#" + QByteArray(65523, 'x') + "\n";
    QCOMPARE(big.size(), 65536);
    writePlugin(plugins + "/qmldir-64k", "qmldir-64k");
    writeFile(plugins + "/qmldir-64k/lib/qmldir", big);
    writePlugin(plugins + "/qmldir-long", "qmldir-long");
    writeFile(plugins + "/qmldir-long/lib/qmldir", big + "\n");
    writePlugin(plugins + "/.staging-like", "staging-like");
    writeFile(plugins + "/README.txt", "readme\n");
    g_scanned = scanFolder(plugins, {1, 1});
    writePartPlugins(g_dir->filePath("parts"));
    g_parts12 = scanFolder(g_dir->filePath("parts"), {1, 2});

    const QString fixtures = g_dir->filePath("fixtures");
    copyTree(QStringLiteral(KGC_FIXTURES), fixtures);
    std::error_code error;
    std::filesystem::create_symlink("../good-panel/Panel.qml", (fixtures + "/broken-link/Other.qml").toStdString(), error);
    g_linkMade = !error;
    g_fixtures10 = scanFolder(fixtures, {1, 0});
    g_fixtures11 = scanFolder(fixtures, {1, 1});
    g_examples10 = scanFolder(QStringLiteral(KGC_EXAMPLES), {1, 0});
    g_examples11 = scanFolder(QStringLiteral(KGC_EXAMPLES), {1, 1});
}

void AddonScanTest::test_T3_scan_data()
{
    QTest::addColumn<QString>("folder");
    QTest::addColumn<Unusable>("reason");
    QTest::addColumn<QString>("detail");
    QTest::newRow("C1") << "Gimbal Pad" << Unusable::FolderMismatch << "id is gimbal-pad";
    QTest::newRow("C2") << "bad-json" << Unusable::BadManifest << "not JSON at line 3";
    QTest::newRow("C3") << "folder-dir-panel" << Unusable::MissingFile << "Panel.qml";
    QTest::newRow("C4") << "inner-link" << Unusable::Link << linkName("Shared.qml");
    QTest::newRow("C5") << "missing-file" << Unusable::MissingFile << "icon.svg";
    QTest::newRow("C6") << "native-qmldir" << Unusable::NativeCode << "lib/qmldir";
    QTest::newRow("C7") << "native-so" << Unusable::NativeCode << "lib/libthing.SO";
    QTest::newRow("C8") << "needs-api-2" << Unusable::Incompatible << "";
    QTest::newRow("C9") << "no-manifest" << Unusable::BadManifest << "plugin.json missing";
    QTest::newRow("C10") << linkName("top-link") << Unusable::Link << linkName("top-link");
    QTest::newRow("C11") << "vehicle-glance" << Unusable::None << "";
    QTest::newRow("C12") << "compiled-qmlc" << Unusable::NativeCode << "Panel.qmlc";
    QTest::newRow("C13") << "compiled-js" << Unusable::NativeCode << "lib/util.mjsc";
    QTest::newRow("C14") << "qmldir-quoted" << Unusable::NativeCode << "lib/qmldir";
    QTest::newRow("C15") << "qmldir-bom" << Unusable::NativeCode << "lib/qmldir";
    QTest::newRow("C16") << "qmldir-64k" << Unusable::None << "";
    QTest::newRow("C17") << "qmldir-long" << Unusable::NativeCode << "lib/qmldir";
}

/** T3: scanFolder는 폴더마다 먼저 걸린 까닭 하나(링크 → 네이티브 → plugin.json → 폴더 이름 → 빠진 파일 → API)와
 *  그 세부 글을 줘요(C1~C17; 결과 차례는 보지 않고 이름으로 찾아요). */
void AddonScanTest::test_T3_scan()
{
    QFETCH(QString, folder);
    QFETCH(Unusable, reason);
    QFETCH(QString, detail);
    const Found* found = foundNamed(g_scanned, folder);
    QVERIFY2(found, qPrintable(folder));
    QCOMPARE(found->reason, reason);
    QCOMPARE(found->detail, detail);
}

/** T3: 이름이 .으로 시작하는 폴더(.staging-like)와 맨 위의 보통 파일(README.txt)은 목록에 나오지 않아 열일곱만 남아요. */
void AddonScanTest::test_T3_scan_lists_only_folders()
{
    QCOMPARE(g_scanned.size(), 17);
    QVERIFY(!foundNamed(g_scanned, ".staging-like"));
    QVERIFY(!foundNamed(g_scanned, "README.txt"));
}

void AddonScanTest::test_T3_window_cell_data()
{
    QTest::addColumn<QString>("folder");
    QTest::addColumn<Unusable>("reason");
    QTest::addColumn<QString>("detail");
    QTest::newRow("C18") << "missing-window" << Unusable::MissingFile << "Window.qml";
    QTest::newRow("C19") << "missing-cell" << Unusable::MissingFile << "Cell.qml";
    QTest::newRow("C20") << "cell-dir" << Unusable::MissingFile << "Cell.qml";
    QTest::newRow("C21") << "cell-only" << Unusable::None << "";
    QTest::newRow("N34-missing-layer") << "missing-layer" << Unusable::MissingFile << "Layer.qml";
}

/** T3: 앱 API 1.2로 읽으면 missingFile이 panel 다음에 mapLayer·window·cell 차례로 빠진 파일을 알리고(파일 대신 폴더도 빠짐),
 *  cell 하나만 둔 플러그인도 쓸 수 있어요(0.8.3 코드 스펙 §12.3 C18~C21; 빠진 mapLayer 파일 줄은 0.8.1 스펙 메모 34). */
void AddonScanTest::test_T3_window_cell()
{
    QFETCH(QString, folder);
    QFETCH(Unusable, reason);
    QFETCH(QString, detail);
    const Found* found = foundNamed(g_parts12, folder);
    QVERIFY2(found, qPrintable(folder));
    QCOMPARE(found->reason, reason);
    QCOMPARE(found->detail, detail);
}

void AddonScanTest::test_T3_order_data()
{
    QTest::addColumn<QString>("call");
    QTest::addColumn<QStringList>("first");
    QTest::addColumn<QStringList>("second");
    QTest::addColumn<QString>("name");
    QTest::addColumn<int>("delta");
    QTest::addColumn<QStringList>("result");
    const QStringList four{"a", "gone", "b", "c"};
    const QStringList three{"a", "b", "c"};
    QTest::newRow("D1") << "merge" << QStringList{} << QStringList{"rtk", "gimbal-pad", "Zeta", "alpha"} << "" << 0
                        << QStringList{"Zeta", "alpha", "gimbal-pad", "rtk"};
    QTest::newRow("D2") << "merge" << QStringList{"rtk", "gone", "gimbal-pad"}
                        << QStringList{"gimbal-pad", "rtk", "new-b", "new-a"} << "" << 0
                        << QStringList{"rtk", "gone", "gimbal-pad", "new-a", "new-b"};
    QTest::newRow("D3") << "merge" << QStringList{"a", "b"} << QStringList{"a", "b"} << "" << 0 << QStringList{"a", "b"};
    QTest::newRow("D4") << "listed" << QStringList{"rtk", "gone", "gimbal-pad", "new-a"}
                        << QStringList{"gimbal-pad", "rtk", "new-a"} << "" << 0 << QStringList{"rtk", "gimbal-pad", "new-a"};
    QTest::newRow("D5") << "move" << four << three << "b" << -1 << QStringList{"b", "gone", "a", "c"};
    QTest::newRow("D6") << "move" << four << three << "a" << 1 << QStringList{"b", "gone", "a", "c"};
    QTest::newRow("D7") << "move" << four << three << "c" << 1 << four;
    QTest::newRow("D8") << "move" << four << three << "a" << -1 << four;
    QTest::newRow("D9") << "move" << four << three << "gone" << 1 << four;
    QTest::newRow("D10") << "move" << four << three << "c" << -2 << QStringList{"c", "gone", "a", "b"};
    QTest::newRow("D11") << "move" << four << three << "a" << 5 << QStringList{"b", "gone", "c", "a"};
    QTest::newRow("D12") << "move"
                         << QStringList{"bad-manifest", "broken-loop", "escape", "native-code", "vehicle-glance", "needs-api2"}
                         << QStringList{"bad-manifest", "broken-loop", "native-code", "vehicle-glance", "needs-api2"}
                         << "native-code" << -1
                         << QStringList{"bad-manifest", "native-code", "escape", "broken-loop", "vehicle-glance", "needs-api2"};
    QTest::newRow("D13") << "forget" << QStringList{"a", "gone", "b"} << QStringList{} << "gone" << 0 << QStringList{"a", "b"};
    QTest::newRow("D14") << "forget" << QStringList{"a", "b"} << QStringList{} << "x" << 0 << QStringList{"a", "b"};
    QTest::newRow("D15") << "off" << QStringList{} << QStringList{} << "b" << 1 << QStringList{"b"};
    QTest::newRow("D16") << "off" << QStringList{"b"} << QStringList{} << "b" << 1 << QStringList{"b"};
    QTest::newRow("D17") << "off" << QStringList{"a", "b"} << QStringList{} << "a" << 0 << QStringList{"b"};
}

/** T3: 순서 합치기(없는 이름은 남기고 새 이름은 UTF-16 차례로 끝에)·보이는 차례·한 칸 옮기기(없는 이름은 제 칸)·
 *  잊기·끄기 목록이 D1~D17과 같아요(off 줄의 delta 1은 끔, 0은 켬). */
void AddonScanTest::test_T3_order()
{
    QFETCH(QString, call);
    QFETCH(QStringList, first);
    QFETCH(QStringList, second);
    QFETCH(QString, name);
    QFETCH(int, delta);
    QFETCH(QStringList, result);
    QStringList actual;
    if (call == "merge") actual = mergeOrder(first, second);
    else if (call == "listed") actual = listed(first, second);
    else if (call == "move") actual = moveBy(first, second, name, delta);
    else if (call == "forget") actual = forget(first, name);
    else actual = setOff(first, name, delta != 0);
    QCOMPARE(actual, result);
}

void AddonScanTest::test_T3_fixtures_data()
{
    QTest::addColumn<QString>("folder");
    QTest::addColumn<Unusable>("reason10");
    QTest::addColumn<Unusable>("reason11");
    QTest::addColumn<QString>("detail");
    QTest::addColumn<bool>("example");
    QTest::newRow("broken-json") << "broken-json" << Unusable::BadManifest << Unusable::BadManifest << "not JSON at line 4"
                                 << false;
    QTest::newRow("broken-folder") << "broken-folder" << Unusable::FolderMismatch << Unusable::FolderMismatch
                                   << "id is broken-folder-2" << false;
    QTest::newRow("broken-api") << "broken-api" << Unusable::Incompatible << Unusable::Incompatible << "" << false;
    QTest::newRow("broken-native") << "broken-native" << Unusable::NativeCode << Unusable::NativeCode << "lib/qmldir" << false;
    QTest::newRow("broken-native-so") << "broken-native-so" << Unusable::NativeCode << Unusable::NativeCode << "libnative.so"
                                      << false;
    QTest::newRow("broken-missing") << "broken-missing" << Unusable::MissingFile << Unusable::MissingFile << "Panel.qml" << false;
    QTest::newRow("broken-no-manifest") << "broken-no-manifest" << Unusable::BadManifest << Unusable::BadManifest
                                        << "plugin.json missing" << false;
    QTest::newRow("broken-link") << "broken-link" << Unusable::Link << Unusable::Link << "Other.qml" << false;
    QTest::newRow("good-panel") << "good-panel" << Unusable::None << Unusable::None << "" << false;
    QTest::newRow("good-layer") << "good-layer" << Unusable::Incompatible << Unusable::None << "" << false;
    QTest::newRow("vehicle-glance") << "vehicle-glance" << Unusable::None << Unusable::None << "" << true;
    QTest::newRow("sitl-tools") << "sitl-tools" << Unusable::Incompatible << Unusable::None << "" << true;
}

/** T3: 저장소 고정물 tests/fixtures/plugins/를 복사해 broken-link의 링크를 만든 뒤 API 1.0과 1.1로 읽으면
 *  §9.14.1 표와 같고(.hidden은 없고 열 개), 링크를 만들지 못한 곳에서는 broken-link 줄만 건너뛰어요.
 *  예시 줄(examples/plugins/): vehicle-glance는 API 1.0과 1.1 모두 쓸 수 있고, sitl-tools는 API 1.1이 필요해 1.0 앱에서는
 *  호환 안 됨이에요. 두 plugin.json이 §9.12·§9.13 파일 그대로 읽혀요(§10.3.1 2·3). */
void AddonScanTest::test_T3_fixtures()
{
    QFETCH(QString, folder);
    QFETCH(Unusable, reason10);
    QFETCH(Unusable, reason11);
    QFETCH(QString, detail);
    QFETCH(bool, example);
    QCOMPARE(g_fixtures10.size(), 10);
    QCOMPARE(g_fixtures11.size(), 10);
    QVERIFY(!foundNamed(g_fixtures10, ".hidden"));
    if (folder == "broken-link" && !g_linkMade) QSKIP("이 시스템에서는 심볼릭 링크를 만들 수 없어요");
    const Found* found10 = foundNamed(example ? g_examples10 : g_fixtures10, folder);
    const Found* found11 = foundNamed(example ? g_examples11 : g_fixtures11, folder);
    QVERIFY(found10 && found11);
    QCOMPARE(found10->reason, reason10);
    QCOMPARE(found11->reason, reason11);
    QCOMPARE(found10->detail, detail);
    QCOMPARE(found11->detail, detail);
    if (example) compareExampleManifest(folder);
}

QTEST_APPLESS_MAIN(AddonScanTest)
#include "test_T3_addon_scan.moc"
