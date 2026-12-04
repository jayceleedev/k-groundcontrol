// [0.8.0 4.15] specs/features/0.8.0-addon-code.md
#include "ConsoleTap.h"
#include "UrlPolicy.h"
#include <QRegularExpression>
#include <QUrl>
namespace kgc::addon {
namespace {
// UrlPolicy와 같은 규칙: 드라이브 글자나 UNC로 시작하는 폴더는 대소문자를 가리지 않아요.
Qt::CaseSensitivity consoleFolderCase(const QString& folder)
{
    const bool windows = folder.startsWith(QStringLiteral("//"))
        || (folder.size() >= 2 && folder.at(0).isLetter() && folder.at(1) == QLatin1Char(':'));
    return windows ? Qt::CaseInsensitive : Qt::CaseSensitive;
}

// Qt가 주는 context.file은 file: 주소나 절대 경로예요. 상대 이름은 앱의 것일 수도 있어 누구 것으로도 보지 않아요.
QString consolePath(const QString& contextFile)
{
    static const QRegularExpression absolute(QStringLiteral(R"(\A(/|[A-Za-z]:[\\/]|\\\\))"));
    if (contextFile.startsWith(QStringLiteral("file:"), Qt::CaseInsensitive)) return normalisedPath(QUrl(contextFile));
    if (absolute.match(contextFile).hasMatch()) return normalisedPath(QUrl::fromLocalFile(contextFile));
    return {};
}
}

QString pluginOfFile(const QString& contextFile, const QHash<QString, QString>& folderToId)
{
    const QString path = consolePath(contextFile);
    if (path.isEmpty()) return {};
    QString id;
    qsizetype longest = -1;
    for (auto it = folderToId.cbegin(); it != folderToId.cend(); ++it) {
        const QString& folder = it.key();
        const auto cs = consoleFolderCase(folder);
        const bool inside = path.compare(folder, cs) == 0 || path.startsWith(folder + QLatin1Char('/'), cs);
        // 폴더가 겹치면 더 깊은 폴더가 그 파일의 주인이에요.
        if (inside && folder.size() > longest) {
            longest = folder.size();
            id = it.value();
        }
    }
    return id;
}

LineLimiter::LineLimiter(int perWindow)
    : perWindow_(perWindow)
{
}

LineLimiter::Take LineLimiter::take(qint64 nowMs)
{
    Take result;
    // 고정 창이라 거꾸로 간 시각은 지금 창에 들어요.
    if (windowStart_ < 0 || nowMs - windowStart_ >= kProblemWindow.count()) {
        result.summary = dropped_;
        windowStart_ = nowMs;
        written_ = 0;
        dropped_ = 0;
    }
    if (written_ < perWindow_) {
        ++written_;
        result.write = true;
    } else {
        ++dropped_;
    }
    return result;
}

int LineLimiter::expire(qint64 nowMs)
{
    if (windowStart_ < 0 || nowMs - windowStart_ < kProblemWindow.count()) return 0;
    const int dropped = dropped_;
    windowStart_ = -1;
    written_ = 0;
    dropped_ = 0;
    return dropped;
}

int LineLimiter::flush()
{
    const int dropped = dropped_;
    dropped_ = 0;
    return dropped;
}
}
