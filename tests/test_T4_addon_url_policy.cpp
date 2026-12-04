// [0.8.0 T35d] specs/features/0.8.0-addon.md
// [0.8.0 T4] specs/features/0.8.0-addon-code.md
#include "UrlPolicy.h"
#include <kgc/app/net/QmlNetwork.h>
#include <QtTest>
using namespace kgc::addon;
using V = UrlVerdict;
namespace {
const QString kLinuxPlugin = QStringLiteral("/home/u/.local/share/K-GroundControl/plugins/glance");
const QString kLinuxQml = QStringLiteral("/opt/kgc/usr/qml");
const QString kWindowsPlugin = QStringLiteral("C:/Users/u/AppData/Local/K-GroundControl/plugins/glance");
const QString kWindowsQml = QStringLiteral("C:/Program Files/K-GroundControl/qml");
const QString kUncPlugin = QStringLiteral("//server/share/plugins/glance");

// 표의 "폴더" 칸(L·L, W·W, U·W)을 두 폴더로 바꿔요.
std::pair<QString, QString> foldersOf(const QString& folders)
{
    if (folders == "WW") return {kWindowsPlugin, kWindowsQml};
    if (folders == "UW") return {kUncPlugin, kWindowsQml};
    return {kLinuxPlugin, kLinuxQml};
}
// 한 줄을 더해요. 형은 code·qmldir 두 칸으로만 판정에 들어가요.
void addRow(const char* id, const char* type, const QByteArray& url, const QByteArray& path, const char* folders, bool plugin,
            bool reserved, UrlVerdict verdict)
{
    const QString kind = QString::fromLatin1(type);
    QTest::newRow(id) << QString::fromUtf8(url) << QString::fromUtf8(path) << (kind != "UrlString") << (kind == "QmldirFile")
                      << QString::fromLatin1(folders) << plugin << reserved << verdict;
}
// qrc:·원격·data: 줄이에요(u1~u33).
void addQrcRows()
{
    const char* fly = "/qt/qml/Kgc/Fly/FlyPanel.qml";
    addRow("u1", "QmlFile", "", "", "LL", false, false, V::Allow);
    addRow("u2", "UrlString", "", "", "LL", false, false, V::Allow);
    addRow("u3", "QmlFile", "https://example.com/a.qml", "", "LL", false, false, V::BlockRemote);
    addRow("u4", "UrlString", "https://example.com/pic.png", "", "LL", false, false, V::Allow);
    addRow("u5", "JavaScriptFile", "http://example.com/a.js", "", "LL", false, false, V::BlockRemote);
    addRow("u6", "UrlString", "http://example.com/a.png", "", "LL", false, false, V::Allow);
    addRow("u7", "UrlString", "data:image/png;base64,iVBORw0KGgo=", "", "LL", false, false, V::BlockScheme);
    addRow("u8", "QmlFile", "data:text/plain,import QtQuick; Item {}", "", "LL", false, false, V::BlockScheme);
    addRow("u9", "QmldirFile", "qrc:/qt/qml/Kgc/Ui/qmldir", "/qt/qml/Kgc/Ui/qmldir", "LL", false, false, V::Allow);
    addRow("u10", "QmlFile", "qrc:/qt/qml/Kgc/Ui/components/ActionButton.qml", "/qt/qml/Kgc/Ui/components/ActionButton.qml", "LL", false, false, V::Allow);
    addRow("u11", "QmlFile", "qrc:/qt/qml/Kgc/Ui/themes/Light.qml", "/qt/qml/Kgc/Ui/themes/Light.qml", "LL", false, false, V::Allow);
    addRow("u12", "QmldirFile", "qrc:/qt/qml/Kgc/Addon/qmldir", "/qt/qml/Kgc/Addon/qmldir", "LL", false, false, V::Allow);
    addRow("u13", "QmlFile", "qrc:/qt/qml/Kgc/Addon/kgc_addon.qmltypes", "/qt/qml/Kgc/Addon/kgc_addon.qmltypes", "LL", false, false, V::Allow);
    addRow("u14", "QmlFile", "qrc:/qt/qml/Kgc/Addon/ui/AddonSettingsSection.qml", "/qt/qml/Kgc/Addon/ui/AddonSettingsSection.qml", "LL", false, false, V::BlockAddonUi);
    addRow("u15", "UrlString", "qrc:/qt/qml/Kgc/Addon/ui/AddonRow.qml", "/qt/qml/Kgc/Addon/ui/AddonRow.qml", "LL", false, false, V::BlockAddonUi);
    addRow("u16", "QmlFile", "qrc:/qt/qml/Kgc/Addon/Other.qml", "/qt/qml/Kgc/Addon/Other.qml", "LL", false, false, V::BlockAppModule);
    addRow("u17", "QmldirFile", "qrc:/qt/qml/Kgc/Fly/qmldir", "/qt/qml/Kgc/Fly/qmldir", "LL", false, false, V::BlockAppModule);
    addRow("u18", "UrlString", "qrc:/qt/qml/Kgc/Fly/FlyPanel.qml", fly, "LL", false, false, V::BlockAppModule);
    addRow("u19", "UrlString", "qrc:/qt/qml/Kgc/Ui/../Fly/FlyPanel.qml", fly, "LL", false, false, V::BlockAppModule);
    addRow("u20", "UrlString", "qrc:/qt/qml/Kgc/Ui/%2e%2e/Fly/FlyPanel.qml", fly, "LL", false, false, V::BlockAppModule);
    addRow("u21", "UrlString", "qrc:/kgc/../qt/qml/Kgc/Fly/FlyPanel.qml", fly, "LL", false, false, V::BlockAppModule);
    addRow("u22", "UrlString", "qrc:/qt//qml/Kgc/Fly/FlyPanel.qml", fly, "LL", false, false, V::BlockAppModule);
    addRow("u23", "UrlString", "qrc:/qt/qml/./Kgc/Fly/FlyPanel.qml", fly, "LL", false, false, V::BlockAppModule);
    addRow("u24", "UrlString", "qrc:/qt/qml/Kgc/Ui/%2E%2E/Fly/FlyPanel.qml", fly, "LL", false, false, V::BlockAppModule);
    addRow("u25", "UrlString", "qrc:/qt/qml/Kgc%2FFly/FlyPanel.qml", fly, "LL", false, false, V::BlockAppModule);
    addRow("u26", "UrlString", "qrc:/qt/qml/Kgc/Ui/%252e%252e/Fly/FlyPanel.qml", "/qt/qml/Kgc/Ui/%2e%2e/Fly/FlyPanel.qml", "LL", false, false, V::Allow);
    addRow("u27", "UrlString", R"(qrc:/qt/qml/Kgc/Ui\..\Fly/FlyPanel.qml)", fly, "LL", false, false, V::BlockAppModule);
    addRow("u28", "UrlString", "qrc:/qt/qml/Kgc", "/qt/qml/Kgc", "LL", false, false, V::BlockAppModule);
    addRow("u29", "UrlString", "qrc:/qt/qml/KgcOther/x.qml", "/qt/qml/KgcOther/x.qml", "LL", false, false, V::Allow);
    addRow("u30", "UrlString", "qrc:/kgc/icons/puzzle.svg", "/kgc/icons/puzzle.svg", "LL", false, false, V::Allow);
    addRow("u31", "QmldirFile", "qrc:/qt-project.org/imports/QtQml/WorkerScript/qmldir", "/qt-project.org/imports/QtQml/WorkerScript/qmldir", "LL", false, false, V::BlockQtModule);
    addRow("u32", "QmldirFile", "qrc:/qt-project.org/imports/QtQuick/LocalStorage/qmldir", "/qt-project.org/imports/QtQuick/LocalStorage/qmldir", "LL", false, false, V::BlockQtModule);
    addRow("u33", "QmlFile", "qrc:/qt-project.org/imports/QtQuick/Controls/Basic/Button.qml", "/qt-project.org/imports/QtQuick/Controls/Basic/Button.qml", "LL", false, false, V::Allow);
}
// Linux 플러그인 폴더와 Qt QML 폴더의 file: 줄이에요(u34~u52).
void addLinuxRows()
{
    const char* lp = "/home/u/.local/share/K-GroundControl/plugins";
    const auto L = [lp](const char* rest) { return QByteArray(lp) + rest; };
    addRow("u34", "QmlFile", "file://" + L("/glance/Panel.qml"), L("/glance/Panel.qml"), "LL", false, false, V::Allow);
    addRow("u35", "QmldirFile", "file://" + L("/glance/qmldir"), L("/glance/qmldir"), "LL", false, false, V::Allow);
    addRow("u36", "QmldirFile", "file://" + L("/glance/lib/qmldir"), L("/glance/lib/qmldir"), "LL", true, false, V::BlockNativeQmldir);
    addRow("u37", "UrlString", "file://" + L("/glance"), L("/glance"), "LL", false, false, V::Allow);
    addRow("u38", "QmlFile", "file://" + L("/glance/../victim/main.qml"), L("/victim/main.qml"), "LL", false, false, V::BlockOutside);
    addRow("u39", "QmlFile", "file://" + L("/glance/%2e%2e/victim/main.qml"), L("/victim/main.qml"), "LL", false, false, V::BlockOutside);
    addRow("u40", "QmlFile", "file://" + L("/glance//sub/./A.qml"), L("/glance/sub/A.qml"), "LL", false, false, V::Allow);
    addRow("u41", "QmlFile", "file://" + L("/glance-evil/Panel.qml"), L("/glance-evil/Panel.qml"), "LL", false, false, V::BlockOutside);
    addRow("u42", "UrlString", "file://" + L(R"(/glance/sub/..\..\victim.png)"), L("/victim.png"), "LL", false, false, V::BlockOutside);
    addRow("u43", "UrlString", "file:///etc/passwd", "/etc/passwd", "LL", false, false, V::BlockOutside);
    addRow("u44", "UrlString", "file://" + L("/Glance/icon.svg"), L("/Glance/icon.svg"), "LL", false, false, V::BlockOutside);
    addRow("u45", "QmldirFile", "file:///opt/kgc/usr/qml/QtQuick/Controls/qmldir", "/opt/kgc/usr/qml/QtQuick/Controls/qmldir", "LL", false, false, V::Allow);
    addRow("u46", "QmldirFile", "file:///opt/kgc/usr/qml/QtQuick/LocalStorage/qmldir", "/opt/kgc/usr/qml/QtQuick/LocalStorage/qmldir", "LL", false, false, V::BlockQtModule);
    addRow("u47", "QmldirFile", "file:///opt/kgc/usr/qml/Qt/labs/folderlistmodel/qmldir", "/opt/kgc/usr/qml/Qt/labs/folderlistmodel/qmldir", "LL", false, false, V::BlockQtModule);
    addRow("u48", "QmldirFile", "file:///opt/kgc/usr/qml/Qt/labs/settings/qmldir", "/opt/kgc/usr/qml/Qt/labs/settings/qmldir", "LL", false, false, V::BlockQtModule);
    addRow("u49", "QmldirFile", "file:///opt/kgc/usr/qml/QtCore/qmldir", "/opt/kgc/usr/qml/QtCore/qmldir", "LL", false, false, V::BlockQtModule);
    addRow("u50", "QmldirFile", "file:///opt/kgc/usr/qml/QtQml/WorkerScript/qmldir", "/opt/kgc/usr/qml/QtQml/WorkerScript/qmldir", "LL", false, false, V::BlockQtModule);
    addRow("u51", "QmldirFile", "file:///opt/kgc/usr/qml/QtCoreX/qmldir", "/opt/kgc/usr/qml/QtCoreX/qmldir", "LL", false, false, V::BlockQtModule);
    addRow("u52", "QmlFile", "file:///opt/kgc/usr/qml/QtQuick/Controls/../../QtCore/qmldir", "/opt/kgc/usr/qml/QtCore/qmldir", "LL", false, false, V::BlockQtModule);
}
// 윈도 꼴(드라이브·대소문자·\·%5C·UNC) 줄이에요(u53~u62).
void addWindowsRows()
{
    const char* wp = "C:/Users/u/AppData/Local/K-GroundControl";
    const auto W = [wp](const char* rest) { return QByteArray(wp) + rest; };
    addRow("u53", "QmlFile", "file:///" + W("/plugins/glance/Panel.qml"), W("/plugins/glance/Panel.qml"), "WW", false, false, V::Allow);
    addRow("u54", "QmlFile", "file:///c:/users/U/appdata/local/k-groundcontrol/PLUGINS/glance/Panel.qml", "c:/users/U/appdata/local/k-groundcontrol/PLUGINS/glance/Panel.qml", "WW", false, false, V::Allow);
    addRow("u55", "QmlFile", "file:///" + W(R"(/plugins/glance/..\..\victim/main.qml)"), W("/victim/main.qml"), "WW", false, false, V::BlockOutside);
    addRow("u56", "QmlFile", "file:///" + W("/plugins/glance%5C..%5C..%5Cvictim/main.qml"), W("/victim/main.qml"), "WW", false, false, V::BlockOutside);
    addRow("u57", "QmldirFile", "file:///C:/Program%20Files/K-GroundControl/qml/qtcore/qmldir", "C:/Program Files/K-GroundControl/qml/qtcore/qmldir", "WW", false, false, V::BlockQtModule);
    addRow("u58", "QmldirFile", "file:///C:/Program%20Files/K-GroundControl/qml/QtQuick/Layouts/qmldir", "C:/Program Files/K-GroundControl/qml/QtQuick/Layouts/qmldir", "WW", false, false, V::Allow);
    addRow("u59", "QmlFile", "file:///D:/plugins/glance/Panel.qml", "D:/plugins/glance/Panel.qml", "WW", false, false, V::BlockOutside);
    addRow("u60", "QmlFile", "file://server/share/glance/Panel.qml", "//server/share/glance/Panel.qml", "WW", false, false, V::BlockOutside);
    addRow("u61", "QmlFile", "file://server/share/plugins/glance/Panel.qml", "//server/share/plugins/glance/Panel.qml", "UW", false, false, V::Allow);
    addRow("u62", "QmlFile", "file://server/share/plugins/glance/../../x.qml", "//server/share/x.qml", "UW", false, false, V::BlockOutside);
}
// 다른 scheme·판 꼬리·모듈 폴더·예약 이름 줄이에요(u63~u98).
void addOtherRows()
{
    const char* fly = "/qt/qml/Kgc/Fly/FlyPanel.qml";
    const char* lp = "/home/u/.local/share/K-GroundControl/plugins";
    const auto L = [lp](const char* rest) { return QByteArray(lp) + rest; };
    const char* wp = "C:/Users/u/AppData/Local/K-GroundControl";
    const auto W = [wp](const char* rest) { return QByteArray(wp) + rest; };
    addRow("u63", "UrlString", "steam://run/1", "", "LL", false, false, V::BlockScheme);
    addRow("u64", "UrlString", "mailto:a@b.c", "", "LL", false, false, V::BlockScheme);
    addRow("u65", "UrlString", "ftp://example.com/a", "", "LL", false, false, V::BlockScheme);
    addRow("u66", "UrlString", "image://provider/x", "", "LL", false, false, V::BlockScheme);
    addRow("u67", "UrlString", "ms-settings:privacy", "", "LL", false, false, V::BlockScheme);
    addRow("u68", "UrlString", "javascript:alert(1)", "", "LL", false, false, V::BlockScheme);
    addRow("u69", "UrlString", "HTTPS://Example.COM/x.png", "", "LL", false, false, V::Allow);
    addRow("u70", "QmlFile", "QRC:/qt/qml/Kgc/Fly/FlyPanel.qml", fly, "LL", false, false, V::BlockAppModule);
    addRow("u71", "QmlFile", "qrc://host/qt/qml/Kgc/Fly/FlyPanel.qml", fly, "LL", false, false, V::BlockAppModule);
    addRow("u72", "QmlFile", "file://" + L("/glance/sub/../Panel.qml"), L("/glance/Panel.qml"), "LL", false, false, V::Allow);
    addRow("u73", "QmldirFile", "file:///opt/kgc/usr/qml/QtCore.6.12/qmldir", "/opt/kgc/usr/qml/QtCore.6.12/qmldir", "LL", false, false, V::BlockQtModule);
    addRow("u74", "QmldirFile", "qrc:/qt-project.org/imports/QtQml.6/WorkerScript/qmldir", "/qt-project.org/imports/QtQml.6/WorkerScript/qmldir", "LL", false, false, V::BlockQtModule);
    addRow("u75", "QmldirFile", "file:///opt/kgc/usr/qml/QtQuick/LocalStorage.6/qmldir", "/opt/kgc/usr/qml/QtQuick/LocalStorage.6/qmldir", "LL", false, false, V::BlockQtModule);
    addRow("u76", "QmldirFile", "file:///opt/kgc/usr/qml/QtQml.6.12/qmldir", "/opt/kgc/usr/qml/QtQml.6.12/qmldir", "LL", false, false, V::Allow);
    addRow("u77", "QmldirFile", "file:///opt/kgc/usr/qml/QtPositioning/qmldir", "/opt/kgc/usr/qml/QtPositioning/qmldir", "LL", false, false, V::BlockQtModule);
    addRow("u78", "QmldirFile", "file:///opt/kgc/usr/qml/QtLocation/qmldir", "/opt/kgc/usr/qml/QtLocation/qmldir", "LL", false, false, V::BlockQtModule);
    addRow("u79", "QmldirFile", "qrc:/qt/qml/QtLocation/qmldir", "/qt/qml/QtLocation/qmldir", "LL", false, false, V::BlockQtModule);
    addRow("u80", "QmldirFile", "qrc:/qt/qml/QtQuick/qmldir", "/qt/qml/QtQuick/qmldir", "LL", false, false, V::Allow);
    addRow("u81", "QmldirFile", "file:///opt/kgc/usr/qml/QtQuick/Controls/Material/qmldir", "/opt/kgc/usr/qml/QtQuick/Controls/Material/qmldir", "LL", false, false, V::BlockQtModule);
    addRow("u82", "QmldirFile", "file:///opt/kgc/usr/qml/QtQuick/Controls/Basic/qmldir", "/opt/kgc/usr/qml/QtQuick/Controls/Basic/qmldir", "LL", false, false, V::Allow);
    addRow("u83", "QmldirFile", "file:///opt/kgc/usr/qml/QtGraphs/qmldir", "/opt/kgc/usr/qml/QtGraphs/qmldir", "LL", false, false, V::BlockQtModule);
    addRow("u84", "QmldirFile", "file:///opt/kgc/usr/qml/QtQuick3D/qmldir", "/opt/kgc/usr/qml/QtQuick3D/qmldir", "LL", false, false, V::BlockQtModule);
    addRow("u85", "UrlString", "qrc:/qt-project.org/imports/QtQuick/Controls/Basic/images/check.png", "/qt-project.org/imports/QtQuick/Controls/Basic/images/check.png", "LL", false, false, V::Allow);
    addRow("u86", "QmlFile", "file:///opt/kgc/usr/qml/QtQuick/Dialogs/quickimpl/qml/FileDialog.qml", "/opt/kgc/usr/qml/QtQuick/Dialogs/quickimpl/qml/FileDialog.qml", "LL", false, false, V::Allow);
    addRow("u87", "QmlFile", "file:///opt/kgc/usr/qml/QtLocation/MapView.qml", "/opt/kgc/usr/qml/QtLocation/MapView.qml", "LL", false, false, V::BlockQtModule);
    addRow("u88", "QmldirFile", "file:///opt/kgc/usr/qml/Kgc/Ui/qmldir", "/opt/kgc/usr/qml/Kgc/Ui/qmldir", "LL", false, false, V::BlockQtModule);
    addRow("u89", "QmldirFile", "file:///opt/kgc/usr/qml/QtQuick.6.12/Controls/qmldir", "/opt/kgc/usr/qml/QtQuick.6.12/Controls/qmldir", "LL", false, false, V::Allow);
    addRow("u90", "QmldirFile", "qrc:/qt-project.org/imports/QtGraphs2D/impl/qmldir", "/qt-project.org/imports/QtGraphs2D/impl/qmldir", "LL", false, false, V::BlockQtModule);
    addRow("u91", "QmldirFile", "qrc:/qt/qml/QtQml/WorkerScript/qmldir", "/qt/qml/QtQml/WorkerScript/qmldir", "LL", false, false, V::BlockQtModule);
    addRow("u92", "UrlString", "file:///opt/kgc/usr/qml/builtins.qmltypes", "/opt/kgc/usr/qml/builtins.qmltypes", "LL", false, false, V::BlockQtModule);
    addRow("u93", "QmldirFile", "file://" + L("/glance/pos/qmldir"), L("/glance/pos/qmldir"), "LL", false, true, V::BlockQtModule);
    addRow("u94", "QmldirFile", "file://" + L("/glance/qmldir"), L("/glance/qmldir"), "LL", false, true, V::BlockQtModule);
    addRow("u95", "QmldirFile", "file://" + L("/glance/lib/qmldir"), L("/glance/lib/qmldir"), "LL", true, true, V::BlockNativeQmldir);
    addRow("u96", "QmlFile", "file://" + L("/glance/pos/Panel.qml"), L("/glance/pos/Panel.qml"), "LL", false, true, V::Allow);
    addRow("u97", "QmldirFile", "file:///" + W("/plugins/glance/pos/qmldir"), W("/plugins/glance/pos/qmldir"), "WW", false, true, V::BlockQtModule);
    addRow("u98", "QmldirFile", "file://" + L("/glance/glance/qmldir"), L("/glance/glance/qmldir"), "LL", false, false, V::Allow);
}
}
class AddonUrlPolicyTest : public QObject {
    Q_OBJECT
private slots:
    void test_T4_url_verdict_data();
    void test_T4_url_verdict();
    void test_T4_modules_data();
    void test_T4_modules();
    void test_T4_request_allowed_data();
    void test_T4_request_allowed();
    void test_T4_qmldir_names_data();
    void test_T4_qmldir_names();
    void test_T35d_blocked_redirect_data();
    void test_T35d_blocked_redirect();
};

void AddonUrlPolicyTest::test_T4_url_verdict_data()
{
    QTest::addColumn<QString>("url");
    QTest::addColumn<QString>("path");
    QTest::addColumn<bool>("code");
    QTest::addColumn<bool>("qmldir");
    QTest::addColumn<QString>("folders");
    QTest::addColumn<bool>("plugin");
    QTest::addColumn<bool>("reserved");
    QTest::addColumn<UrlVerdict>("verdict");
    addQrcRows();
    addLinuxRows();
    addWindowsRows();
    addOtherRows();
}

/** T4: 플러그인 엔진이 부른 주소를 normalisedPath로 정리한 경로와 urlVerdict의 판정이 u1~u98과 같아요
 *  (퍼센트 한 번 풀기·\ 바꾸기·정리, 앱 모듈·Qt 허용 목록·플러그인 폴더 밖·원격 코드·다른 scheme·네이티브 qmldir). */
void AddonUrlPolicyTest::test_T4_url_verdict()
{
    QFETCH(QString, url);
    QFETCH(QString, path);
    QFETCH(bool, code);
    QFETCH(bool, qmldir);
    QFETCH(QString, folders);
    QFETCH(bool, plugin);
    QFETCH(bool, reserved);
    QFETCH(UrlVerdict, verdict);
    const auto [pluginFolder, qtQmlDir] = foldersOf(folders);
    const QUrl parsed = url.isEmpty() ? QUrl() : QUrl(url);
    QCOMPARE(normalisedPath(parsed), path);
    QCOMPARE(urlVerdict({parsed, code, qmldir, pluginFolder, qtQmlDir, plugin, reserved}), verdict);
}

void AddonUrlPolicyTest::test_T4_modules_data()
{
    QTest::addColumn<QUrl>("url");
    QTest::addColumn<UrlVerdict>("verdict");
    const auto add = [](const QString& module, UrlVerdict verdict) {
        const QString path = QString(module).replace('.', '/');
        QTest::newRow(qPrintable(module)) << QUrl::fromLocalFile(kLinuxQml + "/" + path + "/qmldir") << verdict;
    };
    const QStringList allowed{"QtQml", "QtQml.Models", "QtQuick", "QtQuick.Controls", "QtQuick.Controls.Basic",
        "QtQuick.Controls.Basic.impl", "QtQuick.Controls.impl", "QtQuick.Effects", "QtQuick.Layouts", "QtQuick.Shapes",
        "QtQuick.Templates"};
    // 배포된 AppImage의 나머지 41개와 전체 Qt 6.12에만 있는 17개예요.
    const QStringList blocked{"QML", "Qt.labs.animation", "Qt.labs.folderlistmodel", "QtGraphs", "QtGraphs2D.impl",
        "QtLocation", "QtPositioning", "QtQml.DesignSupport", "QtQml.WorkerScript", "QtQml.XmlListModel",
        "QtQuick.Controls.FluentWinUI3", "QtQuick.Controls.FluentWinUI3.impl", "QtQuick.Controls.Fusion",
        "QtQuick.Controls.Fusion.impl", "QtQuick.Controls.Imagine", "QtQuick.Controls.Imagine.impl",
        "QtQuick.Controls.Material", "QtQuick.Controls.Material.impl", "QtQuick.Controls.Native",
        "QtQuick.Controls.Universal", "QtQuick.Controls.Universal.impl", "QtQuick.Dialogs", "QtQuick.Dialogs.quickimpl",
        "QtQuick.LocalStorage", "QtQuick.Particles", "QtQuick.Shapes.DesignHelpers", "QtQuick.VectorImage",
        "QtQuick.VectorImage.Helpers", "QtQuick.Window", "QtQuick.tooling", "QtQuick3D", "QtQuick3D.AssetUtils",
        "QtQuick3D.Effects", "QtQuick3D.Helpers", "QtQuick3D.Helpers.impl", "QtQuick3D.MaterialEditor",
        "QtQuick3D.ParticleEffects", "QtQuick3D.Particles3D", "QtQuick3D.SpatialAudio", "QtQuick3D.Xr",
        "QtQuick3D.lightmapviewer", "QmlTime", "QtCore", "Qt.labs.StyleKit", "Qt.labs.StyleKit.impl",
        "Qt.labs.assetdownloader", "Qt.labs.platform", "Qt.labs.qmlmodels", "Qt.labs.settings", "Qt.labs.sharedimage",
        "Qt.labs.synchronizer", "Qt.labs.wavefrontmesh", "Qt.test.controls", "QtMultimedia", "QtNetwork", "QtTest",
        "QtTextToSpeech", "QtWayland.Client.TextureSharing"};
    QCOMPARE(allowed.size(), 11);
    QCOMPARE(blocked.size(), 58);
    for (const QString& module : allowed) add(module, V::Allow);
    for (const QString& module : blocked) add(module, V::BlockQtModule);
    const auto addKgc = [](const QString& id, UrlVerdict verdict) {
        QTest::newRow(qPrintable("Kgc." + id)) << QUrl("qrc:/qt/qml/Kgc/" + id + "/qmldir") << verdict;
    };
    addKgc("Ui", V::Allow);
    addKgc("Addon", V::Allow);
    for (const char* id : {"Analyze", "AppSettings", "FcFlash", "Fly", "Link", "Logs", "Map", "Mission", "Params", "Preflight",
             "Reference", "SecondPanel", "Shell", "Sitl", "UiGallery", "VehicleInfo"})
        addKgc(QString::fromLatin1(id), V::BlockAppModule);
}

/** T4: import한 모듈의 qmldir 판정은 §10.4.2 표와 같아요: Qt 허용 목록 열하나만 Allow, 나머지 Qt 모듈 58개는
 *  BlockQtModule, Kgc.Ui·Kgc.Addon만 Allow이고 다른 앱 모듈 열여섯은 BlockAppModule이에요. */
void AddonUrlPolicyTest::test_T4_modules()
{
    QFETCH(QUrl, url);
    QFETCH(UrlVerdict, verdict);
    QCOMPARE(urlVerdict({url, true, true, kLinuxPlugin, kLinuxQml, false, false}), verdict);
}

void AddonUrlPolicyTest::test_T4_request_allowed_data()
{
    QTest::addColumn<QString>("url");
    QTest::addColumn<bool>("allowed");
    QTest::newRow("r1") << "https://example.com/a.png" << true;
    QTest::newRow("r2") << "https://192.168.1.20:8443/api" << true;
    QTest::newRow("r3") << "https://user:pw@example.com/x" << true;
    QTest::newRow("r4") << "HTTPS://Example.com/" << true;
    QTest::newRow("r5") << "https:///nohost" << false;
    QTest::newRow("r6") << "https:x.png" << false;
    QTest::newRow("r7") << "http://example.com/a.png" << false;
    QTest::newRow("r8") << "ftp://example.com/a" << false;
    QTest::newRow("r9") << "file:///etc/passwd" << false;
    QTest::newRow("r10") << "data:image/png;base64,AA==" << false;
    QTest::newRow("r11") << "qrc:/kgc/icons/puzzle.svg" << false;
    QTest::newRow("r12") << "x.png" << false;
    QTest::newRow("r13") << "" << false;
    QTest::newRow("r14") << "wss://example.com/s" << false;
    QTest::newRow("r15") << "denied://x" << false;
    QTest::newRow("r16") << "HTTPS://Example.COM:8443/x?y=1" << true;
    QTest::newRow("r17") << "https:" << false;
    QTest::newRow("r18") << "data:text/plain,abc" << false;
    QTest::newRow("r19") << "qrc:/qt/qml/Kgc/Ui/Theme.qml" << false;
    QTest::newRow("r20") << "relative/path.qml" << false;
    QTest::newRow("r21") << "//example.com/x" << false;
}

/** T4: 플러그인 엔진의 네트워크 공장은 호스트가 있는 https 요청만 보내요(r1~r21). */
void AddonUrlPolicyTest::test_T4_request_allowed()
{
    QFETCH(QString, url);
    QFETCH(bool, allowed);
    QCOMPARE(kgc::app::net::qmlRequestAllowed(url.isEmpty() ? QUrl() : QUrl(url)), allowed);
}

void AddonUrlPolicyTest::test_T4_qmldir_names_data()
{
    QTest::addColumn<QByteArray>("qmldir");
    QTest::addColumn<bool>("reserved");
    QTest::newRow("q1") << QByteArray("module QtPositioning\n") << true;
    QTest::newRow("q2") << QByteArray("module Kgc.Fly\n") << true;
    QTest::newRow("q3") << QByteArray("module Glance\nsingleton Shared 1.0 Shared.qml\n") << false;
    QTest::newRow("q4") << QByteArray("module \"QtPositioning\"\n") << true;
    QTest::newRow("q5") << QByteArray("# a comment line\n\t  module\tQtPositioning   # trailing comment\n") << true;
    QTest::newRow("q6") << QByteArray("module QtPositioning\r\n") << true;
    QTest::newRow("q7") << QByteArray("\xEF\xBB\xBFmodule QtPositioning\n") << true;
    QTest::newRow("q8") << QByteArray("module Glance\nmodule QtPositioning\n") << true;
    QTest::newRow("q9") << QByteArray("typeinfo x.qmltypes\nmodule QtPositioning\n") << true;
    QTest::newRow("q10") << QByteArray("module QtGlance\n") << true;
    QTest::newRow("q11") << QByteArray("module qtPositioning\n") << false;
    QTest::newRow("q12") << QByteArray("module KgcFly\n") << true;
    QTest::newRow("q13") << QByteArray("# module QtPositioning\n") << false;
    QTest::newRow("q14") << QByteArray("module\n") << false;
    QTest::newRow("q15") << QByteArray() << false;
    QTest::newRow("q16") << QByteArray("Glance 1.0 Glance.qml\n") << false;
    QTest::newRow("q17") << QByteArray("plugin foo\nmodule QtX\n") << true;
    QTest::newRow("q18") << QByteArray("  module   Kgc.Mission  \n") << true;
    QTest::newRow("q19") << QByteArray("module Qt\n") << true;
    QTest::newRow("q20") << QByteArray("module \"Glance\"\n") << false;
    QTest::newRow("q21") << QByteArray("module Q\n") << false;
    QTest::newRow("q22") << QByteArray("module#QtPositioning\n") << false;
}

/** T4: qmldirNamesReserved는 Qt와 같은 qmldir 낱말(따옴표·BOM·탭·주석·\r\n)로 읽어 Qt… 또는 Kgc…를 이름으로 단
 *  module 줄이 하나라도 있으면 참이에요(q1~q22). */
void AddonUrlPolicyTest::test_T4_qmldir_names()
{
    QFETCH(QByteArray, qmldir);
    QFETCH(bool, reserved);
    QCOMPARE(qmldirNamesReserved(qmldir), reserved);
}

void AddonUrlPolicyTest::test_T35d_blocked_redirect_data()
{
    QTest::addColumn<QString>("url");
    QTest::addColumn<bool>("redirect");
    QTest::newRow("b1") << "qrc:/kgc-blocked/1" << true;
    QTest::newRow("b2") << "qrc:/kgc-blocked/15" << true;
    QTest::newRow("b3") << "qrc:/kgc/icons/folder.svg" << false;
    QTest::newRow("b4") << "qrc:/kgc-addon/blocked/qmldir" << false;
    QTest::newRow("b5") << "https://example.org/" << false;
    QTest::newRow("b6") << "file:///tmp/" << false;
    QTest::newRow("b7") << "file:///kgc-blocked/1" << false;
    QTest::newRow("b8") << "qrc:/x/kgc-blocked/1" << false;
    QTest::newRow("b9") << "qrc:/KGC-BLOCKED/1" << false;
    QTest::newRow("b10") << "qrc:/kgc-blocked/../kgc/icons/folder.svg" << false;
    QTest::newRow("b11") << "qrc:/kgc-blocked/1x" << false;
    QTest::newRow("b12") << "qrc:/kgc-blocked/" << false;
    QTest::newRow("b13") << "qrc:/kgc-blocked/9" << true;
    QTest::newRow("b14") << "qrc:/kgc-blocked/10" << true;
    QTest::newRow("b15") << "qrc:/kgc-blocked/0123456789" << true;
    QTest::newRow("b16") << "qrc:/kgc-blocked/1/" << false;
    QTest::newRow("b17") << "qrc:/kgc-blocked/1:" << false;
}

/** T35d ⑧: blockedRedirect는 가로채기가 막아 돌린 주소(qrc:/kgc-blocked/<n>)만 참이에요. 창 지킴의 qrc: 처리기는 그것만
 *  버리고, 다른 qrc:·https·file: 주소는 앞처럼 플랫폼에 가요(b1~b6). 모양이 정확해야 해요: scheme이 다르거나(b7), 앞에 경로가
 *  붙었거나(b8), 대소문자가 다르거나(b9), ../로 다른 자원을 가리키거나(b10), 숫자 뒤에 글이 있거나(b11), 숫자가 없으면(b12) 거짓이에요.
 *  숫자 범위는 양 끝까지 봐요: '9'·'0'이 든 번호(b13~b15, 가로채기는 엔진마다 1부터 세어 9번째·10번째가 그 끝이에요)는 참이고,
 *  '0' 바로 앞의 '/'(b16)와 '9' 바로 뒤의 ':'(b17)는 거짓이에요. */
void AddonUrlPolicyTest::test_T35d_blocked_redirect()
{
    QFETCH(QString, url);
    QFETCH(bool, redirect);
    QCOMPARE(blockedRedirect(QUrl(url)), redirect);
}

QTEST_APPLESS_MAIN(AddonUrlPolicyTest)
#include "test_T4_addon_url_policy.moc"
