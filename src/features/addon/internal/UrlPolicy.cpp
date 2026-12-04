// [0.8.0 T35d] specs/features/0.8.0-addon.md
// [0.8.0 4.3] specs/features/0.8.0-addon-code.md
#include "UrlPolicy.h"
#include "Constants.h"
#include "FolderScan.h"
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <algorithm>
namespace kgc::addon {
// qmldir 낱말 규칙의 본체예요. 설명은 UrlPolicy.h에 있어요.
QList<QStringList> qmldirWordLines(const QByteArray& qmldir)
{
    QString text = QString::fromUtf8(qmldir);
    if (text.startsWith(QChar(QChar::ByteOrderMark))) text.remove(0, 1);
    QList<QStringList> lines;
    for (const QString& row : text.split(QLatin1Char('\n'))) {
        QStringList words;
        QString word;
        const auto flush = [&words, &word] {
            if (!word.isEmpty()) words.append(word);
            word.clear();
        };
        for (const QChar c : row) {
            if (c.isSpace()) flush();
            else word.append(c);
        }
        flush();
        QStringList kept;
        for (QString item : words) {
            // #는 낱말의 처음에서만 주석이에요(Qt와 같음).
            if (item.startsWith(QLatin1Char('#'))) break;
            if (item.startsWith(QLatin1Char('"'))) item.remove(0, 1);
            if (item.endsWith(QLatin1Char('"'))) item.chop(1);
            kept.append(item);
        }
        lines.append(kept);
    }
    return lines;
}

namespace {
const QString kQrcQml = QStringLiteral("/qt/qml");
const QString kQrcImports = QStringLiteral("/qt-project.org/imports");
const QString kQrcKgc = QStringLiteral("/qt/qml/Kgc");
const QString kQrcKgcUi = QStringLiteral("/qt/qml/Kgc/Ui");
const QString kQrcAddon = QStringLiteral("/qt/qml/Kgc/Addon");
const QString kQrcAddonUi = QStringLiteral("/qt/qml/Kgc/Addon/ui");
// 막은 주소를 돌려 보내는 자리예요. 가로채기와 blockedRedirect가 같은 머리를 써요.
const QString kBlockedPath = QStringLiteral("/kgc-blocked/");

// 드라이브 글자나 UNC로 시작하는 경로는 Windows 경로라 대소문자를 가리지 않고 견줘요.
bool windowsStylePath(const QString& path)
{
    if (path.startsWith(QStringLiteral("//"))) return true;
    return path.size() >= 2 && path.at(0).isLetter() && path.at(1) == QLatin1Char(':');
}

Qt::CaseSensitivity folderCase(const QString& folder)
{
    return windowsStylePath(folder) ? Qt::CaseInsensitive : Qt::CaseSensitive;
}

// glance-evil이 glance 안으로 보이지 않게 "폴더/"로 견줘요.
bool pathWithin(const QString& path, const QString& folder, Qt::CaseSensitivity cs)
{
    if (folder.isEmpty()) return false;
    return path.compare(folder, cs) == 0 || path.startsWith(folder + QLatin1Char('/'), cs);
}

// 뿌리 아래 폴더 부분을 모듈 이름으로 바꿔요: 마디마다 판 꼬리(.6, .6.12)를 떼고 /를 .으로.
QString qtModuleOf(const QString& path, const QString& root)
{
    static const QRegularExpression versionTail(QStringLiteral(R"(\.\d+(\.\d+)?\z)"));
    const QString relative = path.mid(root.size() + 1);
    const int slash = relative.lastIndexOf(QLatin1Char('/'));
    QStringList parts = slash < 0 ? QStringList() : relative.left(slash).split(QLatin1Char('/'), Qt::SkipEmptyParts);
    for (QString& part : parts) part.remove(versionTail);
    return parts.join(QLatin1Char('.'));
}

// 모듈을 쓰게 하는 것은 늘 그 qmldir이라 qmldir은 같아야 하고, 다른 파일은 그 모듈 아래면 돼요.
UrlVerdict qtModuleVerdict(const QString& path, const QString& root, bool qmldir, Qt::CaseSensitivity cs)
{
    const QString module = qtModuleOf(path, root);
    if (module.isEmpty()) return UrlVerdict::BlockQtModule;
    const bool allowed = std::ranges::any_of(kAllowedQtModules, [&](const QString& name) {
        return module.compare(name, cs) == 0 || (!qmldir && module.startsWith(name + QLatin1Char('.'), cs));
    });
    return allowed ? UrlVerdict::Allow : UrlVerdict::BlockQtModule;
}

UrlVerdict qrcVerdict(const QString& path, bool qmldir)
{
    if (pathWithin(path, kQrcKgcUi, Qt::CaseSensitive)) return UrlVerdict::Allow;
    // Kgc.Addon의 qmldir과 형 정보만 플러그인 엔진이 읽고, 앱 화면 파일은 막아요.
    const bool addonTypes = path.startsWith(kQrcAddon + QLatin1Char('/')) && path.endsWith(QStringLiteral(".qmltypes"))
        && !path.mid(kQrcAddon.size() + 1).contains(QLatin1Char('/'));
    if (path == kQrcAddon + QStringLiteral("/qmldir") || addonTypes) return UrlVerdict::Allow;
    if (pathWithin(path, kQrcAddonUi, Qt::CaseSensitive)) return UrlVerdict::BlockAddonUi;
    if (pathWithin(path, kQrcKgc, Qt::CaseSensitive)) return UrlVerdict::BlockAppModule;
    if (path.startsWith(kQrcImports + QLatin1Char('/'))) return qtModuleVerdict(path, kQrcImports, qmldir, Qt::CaseSensitive);
    if (qmldir && path.startsWith(kQrcQml + QLatin1Char('/'))) return qtModuleVerdict(path, kQrcQml, true, Qt::CaseSensitive);
    return UrlVerdict::Allow;
}

UrlVerdict fileVerdict(const UrlFacts& facts)
{
    const QString path = normalisedPath(facts.url);
    if (pathWithin(path, facts.pluginFolder, folderCase(facts.pluginFolder))) {
        if (facts.qmldir && facts.qmldirHasPlugin) return UrlVerdict::BlockNativeQmldir;
        if (facts.qmldir && facts.qmldirReserved) return UrlVerdict::BlockQtModule;
        return UrlVerdict::Allow;
    }
    const auto cs = folderCase(facts.qtQmlDir);
    if (pathWithin(path, facts.qtQmlDir, cs)) return qtModuleVerdict(path, facts.qtQmlDir, facts.qmldir, cs);
    return UrlVerdict::BlockOutside;
}

QByteArray qmldirHead(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return {};
    return file.read(kQmldirMaxBytes + 1);
}

// QtQml의 qmldir이 WorkerScript를 auto로 가져오므로 그것만은 조용히 돌려요(거절 자원이면 QtQml도 실패해요).
bool workerScriptQmldir(const QString& path)
{
    static const QRegularExpression versionTail(QStringLiteral(R"(\.\d+(\.\d+)?\z)"));
    QStringList parts = path.split(QLatin1Char('/'));
    if (parts.size() < 3 || parts.last() != QLatin1StringView("qmldir")) return false;
    QString module = parts.at(parts.size() - 3);
    QString sub = parts.at(parts.size() - 2);
    module.remove(versionTail);
    sub.remove(versionTail);
    return module == QLatin1StringView("QtQml") && sub == QLatin1StringView("WorkerScript");
}

// Qt는 판 붙은 후보까지 묻기 때문에, 없는 qmldir은 문제로 남기지 않아요.
bool blockedTargetExists(const QUrl& url, const QString& path)
{
    if (url.scheme() == QLatin1StringView("qrc")) return QFile::exists(QLatin1Char(':') + path);
    if (url.scheme() == QLatin1StringView("file")) return QFileInfo::exists(url.toLocalFile());
    return true;
}
}

QString normalisedPath(const QUrl& url)
{
    const QString scheme = url.scheme();
    if (scheme == QLatin1StringView("qrc")) {
        QString path = url.path(QUrl::FullyDecoded).replace(QLatin1Char('\\'), QLatin1Char('/'));
        if (!path.startsWith(QLatin1Char('/'))) path.prepend(QLatin1Char('/'));
        return QDir::cleanPath(path);
    }
    if (scheme == QLatin1StringView("file")) {
        static const QRegularExpression slashDrive(QStringLiteral(R"(\A/[A-Za-z]:)"));
        QString path = url.toLocalFile().replace(QLatin1Char('\\'), QLatin1Char('/'));
        // Linux의 toLocalFile은 file:///C:/a를 /C:/a로 주므로 앞 /를 떼요.
        if (slashDrive.match(path).hasMatch()) path.remove(0, 1);
        if (path.startsWith(QStringLiteral("//"))) return QStringLiteral("//") + QDir::cleanPath(path.mid(2));
        return QDir::cleanPath(path);
    }
    return {};
}

UrlVerdict urlVerdict(const UrlFacts& facts)
{
    if (facts.url.isEmpty()) return UrlVerdict::Allow;
    const QString scheme = facts.url.scheme();
    // 값으로 쓰는 원격 주소는 네트워크 공장이 https만 통과시켜요.
    if (scheme == QLatin1StringView("https") || scheme == QLatin1StringView("http")) {
        return facts.code ? UrlVerdict::BlockRemote : UrlVerdict::Allow;
    }
    if (scheme == QLatin1StringView("qrc")) return qrcVerdict(normalisedPath(facts.url), facts.qmldir);
    if (scheme == QLatin1StringView("file")) return fileVerdict(facts);
    return UrlVerdict::BlockScheme;
}

bool blockedRedirect(const QUrl& url)
{
    // 가로채기가 만든 모양(qrc: + /kgc-blocked/ + ASCII 숫자 하나 이상) 그대로일 때만 참이에요. 다른 scheme·앞에 덧붙인 경로·대소문자·
    // ../·숫자 뒤의 글이 있으면 다른 주소라 창 지킴이 앞처럼 플랫폼에 넘겨요.
    if (url.scheme() != QLatin1StringView("qrc")) return false;
    const QString path = url.path();
    if (!path.startsWith(kBlockedPath) || path.size() == kBlockedPath.size()) return false;
    return std::ranges::all_of(QStringView(path).sliced(kBlockedPath.size()),
                               [](QChar c) { return c >= QLatin1Char('0') && c <= QLatin1Char('9'); });
}

bool qmldirNamesReserved(const QByteArray& qmldir)
{
    // Qt는 둘째 module 줄이 있는 qmldir을 거절하므로 어느 줄이든 보아도 정직한 플러그인을 더 막지 않아요.
    const auto lines = qmldirWordLines(qmldir);
    return std::ranges::any_of(lines, [](const QStringList& words) {
        return words.size() > 1 && words.at(0) == QLatin1StringView("module")
            && (words.at(1).startsWith(QLatin1StringView("Qt")) || words.at(1).startsWith(QLatin1StringView("Kgc")));
    });
}

AddonUrlInterceptor::AddonUrlInterceptor(QString pluginFolder, QString qtQmlDir, Blocked blocked)
    : folder_(std::move(pluginFolder)), qtQmlDir_(std::move(qtQmlDir)), blocked_(std::move(blocked))
{
}

QUrl AddonUrlInterceptor::intercept(const QUrl& url, DataType type)
{
    UrlFacts facts{url, type != UrlString, type == QmldirFile, folder_, qtQmlDir_};
    if (url.scheme() == QLatin1StringView("file")) {
        // 링크를 따라간 실제 자리로 판정해요(플러그인 폴더 안의 링크가 밖을 가리킬 수 있어요).
        const QFileInfo info(url.toLocalFile());
        if (info.exists()) facts.url = QUrl::fromLocalFile(info.canonicalFilePath());
        if (facts.qmldir && pathWithin(normalisedPath(facts.url), folder_, folderCase(folder_))) {
            const QByteArray head = qmldirHead(facts.url.toLocalFile());
            facts.qmldirHasPlugin = qmldirHasPlugin(head);
            facts.qmldirReserved = qmldirNamesReserved(head);
        }
    }
    const UrlVerdict verdict = urlVerdict(facts);
    if (verdict == UrlVerdict::Allow) return url;
    const QString path = normalisedPath(facts.url);
    const bool workerScript = facts.qmldir && verdict == UrlVerdict::BlockQtModule && workerScriptQmldir(path)
        && !pathWithin(path, folder_, folderCase(folder_));
    const bool missing = facts.qmldir && !blockedTargetExists(facts.url, path);
    if (blocked_ && !workerScript && !missing) blocked_(url, verdict, facts.code);
    // 없는 자원으로 돌리면 Qt가 이미 등록된 C++ 형으로 import를 마치므로, 막은 모듈은 Qt가 거절하는 qmldir로 돌려요.
    const bool rejectModule = verdict == UrlVerdict::BlockAppModule || verdict == UrlVerdict::BlockQtModule;
    if (facts.qmldir && rejectModule && !workerScript) return QUrl(QStringLiteral("qrc:/kgc-addon/blocked/qmldir"));
    return QUrl(QStringLiteral("qrc:") + kBlockedPath + QString::number(++redirected_));
}
}
