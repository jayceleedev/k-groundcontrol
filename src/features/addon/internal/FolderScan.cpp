// [0.8.0 6.3] specs/features/0.8.0-addon-code.md
#include "FolderScan.h"
#include "Constants.h"
#include "UrlPolicy.h"
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QStringList>
#include <algorithm>
namespace kgc::addon {
namespace {
constexpr auto kEntryFilter = QDir::AllEntries | QDir::System | QDir::Hidden | QDir::NoDotAndDotDot;

QByteArray readFileHead(const QString& path, qint64 bytes)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return {};
    return file.read(bytes);
}

struct TreeFindings { QStringList links; QStringList native; };

// 안을 링크를 따라가지 않고 돌며 링크·특수 파일과 네이티브 코드를 모아요(상대 경로).
TreeFindings scanTree(const QString& folder)
{
    TreeFindings findings;
    const QDir root(folder);
    QDirIterator it(folder, kEntryFilter, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        const QFileInfo info = it.fileInfo();
        const QString relative = root.relativeFilePath(info.filePath());
        if (info.isSymLink() || info.isJunction() || (!info.isDir() && !info.isFile())) {
            findings.links.append(relative);
            continue;
        }
        if (info.isDir()) continue;
        const bool qmldir = info.fileName().compare(QStringLiteral("qmldir"), Qt::CaseInsensitive) == 0;
        if (isNativeLibrary(info.fileName())
            || (qmldir && qmldirHasPlugin(readFileHead(info.filePath(), kQmldirMaxBytes + 1)))) {
            findings.native.append(relative);
        }
    }
    std::ranges::sort(findings.links);
    std::ranges::sort(findings.native);
    return findings;
}

Found unusableFound(Found found, Unusable reason, const QString& detail)
{
    found.reason = reason;
    found.detail = detail;
    return found;
}
}

QList<Found> scanFolder(const QString& pluginsDir, ApiVersion app)
{
    // 빈 경로는 QDir에서 작업 폴더가 되므로 플러그인이 없는 것으로 봐요.
    if (pluginsDir.isEmpty()) return {};
    QList<Found> result;
    const auto entries = QDir(pluginsDir).entryInfoList(kEntryFilter, QDir::Name);
    for (const QFileInfo& entry : entries) {
        if (entry.fileName().startsWith(QLatin1Char('.'))) continue;
        if (!entry.isSymLink() && !entry.isJunction() && !entry.isDir()) continue;
        result.append(scanOne(pluginsDir, entry.fileName(), app));
    }
    return result;
}

Found scanOne(const QString& pluginsDir, const QString& folderName, ApiVersion app)
{
    Found found{folderName, QDir(pluginsDir).absoluteFilePath(folderName), std::nullopt, Unusable::None, {}};
    const QFileInfo entry(found.folder);
    if (entry.isSymLink() || entry.isJunction() || !entry.isDir()) return unusableFound(found, Unusable::Link, folderName);
    const auto tree = scanTree(found.folder);
    if (!tree.links.isEmpty()) return unusableFound(found, Unusable::Link, tree.links.first());
    if (!tree.native.isEmpty()) return unusableFound(found, Unusable::NativeCode, tree.native.first());
    const QString manifestPath = found.folder + QStringLiteral("/plugin.json");
    QFile file(manifestPath);
    if (!QFileInfo(manifestPath).isFile() || !file.open(QIODevice::ReadOnly)) {
        return unusableFound(found, Unusable::BadManifest, QStringLiteral("plugin.json missing"));
    }
    const auto manifest = parseManifest(file.read(kManifestMaxBytes + 1));
    if (!manifest) return unusableFound(found, Unusable::BadManifest, manifestDetail(manifest.error()));
    found.manifest = *manifest;
    if (manifest->id != folderName) return unusableFound(found, Unusable::FolderMismatch, QStringLiteral("id is ") + manifest->id);
    if (const auto missing = missingFile(*manifest, found.folder)) return unusableFound(found, Unusable::MissingFile, *missing);
    const auto api = parseApiVersion(manifest->apiVersion);
    if (!api || !apiCompatible(*api, app)) return unusableFound(found, Unusable::Incompatible, {});
    return found;
}

bool hasNativeCode(const QString& folder)
{
    return !scanTree(folder).native.isEmpty();
}

bool isNativeLibrary(const QString& fileName)
{
    static const QStringList suffixes{QStringLiteral(".so"), QStringLiteral(".dll"), QStringLiteral(".dylib"),
        QStringLiteral(".qmlc"), QStringLiteral(".jsc"), QStringLiteral(".mjsc")};
    return std::ranges::any_of(suffixes, [&fileName](const QString& suffix) {
        return fileName.endsWith(suffix, Qt::CaseInsensitive);
    });
}

bool qmldirHasPlugin(const QByteArray& qmldir)
{
    // Qt는 qmldir을 끝까지 읽는데 우리는 앞만 읽으므로, 그보다 긴 것은 숨은 줄이 있다고 봐요.
    if (qmldir.size() > kQmldirMaxBytes) return true;
    const auto lines = qmldirWordLines(qmldir);
    return std::ranges::any_of(lines, [](const QStringList& words) {
        if (words.isEmpty()) return false;
        if (words.first() == QLatin1StringView("plugin")) return true;
        return words.size() > 1 && words.at(0) == QLatin1StringView("optional") && words.at(1) == QLatin1StringView("plugin");
    });
}
}
