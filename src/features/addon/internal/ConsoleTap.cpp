// [0.8.0 4.15] specs/features/0.8.0-addon-code.md
#include "ConsoleTap.h"
#include "Events.h"
#include "UrlPolicy.h"
#include "Watchdog.h"
#include <kgc/addon/ModuleId.h>
#include <kgc/app/log/Log.h>
#include <QMutexLocker>
#include <QRegularExpression>
#include <QUrl>
#include <utility>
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

// 플러그인 문제의 자리는 그 플러그인 폴더 기준 상대 경로예요(폴더가 겹치면 더 깊은 폴더 기준).
QString consoleRelativePath(const QString& contextFile, const QHash<QString, QString>& folderToId, const QString& id)
{
    const QString path = consolePath(contextFile);
    QString relative;
    qsizetype longest = -1;
    for (auto it = folderToId.cbegin(); it != folderToId.cend(); ++it) {
        const QString prefix = it.key() + QLatin1Char('/');
        if (it.value() != id || !path.startsWith(prefix, consoleFolderCase(it.key())) || it.key().size() <= longest) continue;
        longest = it.key().size();
        relative = path.mid(prefix.size());
    }
    return relative;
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

ConsoleTap::ConsoleTap(Console console)
    : console_(std::move(console))
{
}

void ConsoleTap::setPluginFolders(const QHash<QString, QString>& folderToId)
{
    QMutexLocker lock(&mutex_);
    folders_ = folderToId;
}

bool ConsoleTap::take(QtMsgType type, const QMessageLogContext& context, const QString& text)
{
    // 이 안에서는 Qt 메시지 함수를 부르지 않아요(처리기로 되돌아와요). KGC_LOG는 LogSink::write를 곧바로 불러 괜찮아요.
    if (type == QtFatalMsg) return false;
    const QString file = QString::fromUtf8(context.file);
    const qint64 now = Watchdog::nowMs();
    QMutexLocker lock(&mutex_);
    const QString id = pluginOfFile(file, folders_);
    if (id.isEmpty()) {
        // 앱의 메시지와 앱 파일 이름을 흉내 낸 플러그인 메시지예요: 10초에 50줄까지만 kgc.qt로 써요.
        const LineLimiter::Take taken = qt_.take(now);
        if (taken.summary > 0)
            KGC_LOG_WARN(kCategory, AddonEvent::QtMessagesSuppressed, "Qt messages suppressed: %1 in 10 s", taken.summary);
        return !taken.write;
    }
    if (type == QtWarningMsg || type == QtCriticalMsg) {
        // console.warn·console.error는 그 플러그인의 문제예요(AddonHost가 큐로 GUI 스레드에 넘겨요).
        console_(id, consoleRelativePath(file, folders_, id), context.line, text);
        return true;
    }
    // console.log·info·debug는 문제가 아니에요. 플러그인마다 10초에 20줄까지 DEBUG로 남기고 나머지는 요약 없이 버려요.
    if (perPlugin_[id].take(now).write) KGC_LOG_DEBUG(kCategory, AddonEvent::PluginConsole, "Plugin console: %1, %2", id, text);
    return true;
}

void ConsoleTap::expire()
{
    // 버린 창이 끝나면 다음 메시지를 기다리지 않고 맥박 때 요약 한 줄을 남겨요.
    QMutexLocker lock(&mutex_);
    const int dropped = qt_.expire(Watchdog::nowMs());
    if (dropped > 0) KGC_LOG_WARN(kCategory, AddonEvent::QtMessagesSuppressed, "Qt messages suppressed: %1 in 10 s", dropped);
}

void ConsoleTap::flush()
{
    QMutexLocker lock(&mutex_);
    const int dropped = qt_.flush();
    if (dropped > 0) KGC_LOG_WARN(kCategory, AddonEvent::QtMessagesSuppressed, "Qt messages suppressed: %1 in 10 s", dropped);
}
}
