// [0.8.0 2.4] specs/features/0.8.0-addon-code.md
// [0.0.3 T7 T8] specs/features/0.0.3-windows.md
// [0.0.1 T1] specs/features/0.0.1-shell.md
#include <kgc/app/log/LogSink.h>
#include <kgc/app/log/LogFeed.h>
#include <QDir>
#include <QFile>
#include <QMutex>
#include <QMutexLocker>
#include <algorithm>
#include <utility>
namespace kgc::app::log {
namespace {
struct Sink {
    QFile file;
    LogFeed* feed = nullptr;
    QStringList guardFilePrefixes;
    QtMessageTap tap;
    QMutex mutex;
    QString directory;
    LogLevel threshold = LogLevel::Info;
    qint64 maxBytes = 0;
    int maxFiles = 0;
    QtMessageHandler previous = nullptr;
    bool installed = false;
    ~Sink() { if (installed) qInstallMessageHandler(previous); }
};
Sink& sink() { static Sink value; return value; }
bool rotate(Sink& state)
{
    state.file.close();
    QDir dir(state.directory);
    QFile::remove(dir.filePath(QString("kgc.%1.log").arg(state.maxFiles)));
    for (int index = state.maxFiles - 1; index > 0; --index)
        QFile::rename(dir.filePath(QString("kgc.%1.log").arg(index)),
                      dir.filePath(QString("kgc.%1.log").arg(index + 1)));
    QFile::rename(state.file.fileName(), dir.filePath("kgc.1.log"));
    return state.file.open(QIODevice::WriteOnly | QIODevice::Append);
}
}
bool LogSink::install(const QString& dir, LogLevel level, int maxFileMB, int maxFiles)
{
    auto& state = sink();
    QMutexLocker lock(&state.mutex);
    if (!QDir().mkpath(dir)) return false;
    state.file.close();
    state.directory = dir;
    state.file.setFileName(QDir(dir).filePath("kgc.log"));
    state.maxBytes = qint64(maxFileMB) * (1 << 20);
    state.maxFiles = maxFiles;
    state.threshold = level;
    if (!state.file.open(QIODevice::WriteOnly | QIODevice::Append)) return false;
    if (!state.installed) {
        state.previous = qInstallMessageHandler([](QtMsgType type, const QMessageLogContext& context, const QString& text) {
            QtMessageTap tap;
            {
                auto& current = sink();
                QMutexLocker tapLock(&current.mutex);
                tap = current.tap;
            }
            // 복사본을 잠금 밖에서 불러, 고리가 로그를 남기거나 고리를 바꿔도 같은 잠금을 기다리지 않아요.
            if (tap && tap(type, context, text)) return;
            LogSink::write(fromQtLevel(type), "kgc.qt", "qt.Message", text, context);
        });
        state.installed = true;
    }
    return true;
}
void LogSink::attachFeed(LogFeed* feed, QStringList guardFilePrefixes)
{
    auto& state = sink();
    QMutexLocker lock(&state.mutex);
    state.feed = feed;
    state.guardFilePrefixes = std::move(guardFilePrefixes);
}
void LogSink::setQtMessageTap(QtMessageTap tap)
{
    auto& state = sink();
    // 앞 고리는 잠금 밖에서 놓아요. 그것이 쥔 값을 지우다 Qt 메시지가 나도 같은 잠금을 기다리지 않아요.
    QtMessageTap previous;
    {
        QMutexLocker lock(&state.mutex);
        previous = std::exchange(state.tap, std::move(tap));
    }
}
void LogSink::write(LogLevel level, const QString& category, const QString& event,
                    const QString& message, const QMessageLogContext& context)
{
    auto& state = sink();
    LogFeed* feed = nullptr;
    LogRecord record;
    {
        QMutexLocker lock(&state.mutex);
        if (level < state.threshold || !state.file.isOpen()) return;
        if (state.file.size() > state.maxBytes && !rotate(state)) return;
        const auto text = format(level, category, event, message);
        state.file.write(text.toUtf8());
        state.file.flush();
        const auto file = QString::fromUtf8(context.file ? context.file : "");
        const bool fromView = std::ranges::any_of(state.guardFilePrefixes,
            [&file](const auto& prefix) { return file.startsWith(prefix); });
        if (category != "kgc.qt" || (!LogFeed::delivering_ && !fromView)) {
            feed = state.feed;
            record = {0, level, category, event, message, text.chopped(1)};
        }
    }
    // 파일 잠금과 화면 통로 잠금을 겹치지 않아 경고 처리도 기다림 없이 끝나요.
    if (feed) feed->publish(std::move(record));
}
}
