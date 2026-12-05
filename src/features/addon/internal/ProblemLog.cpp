// [0.8.0 6.1 8.4] specs/features/0.8.0-addon-code.md
// [0.8.0 6.5] specs/features/0.8.0-addon-code.md
#include "ProblemLog.h"
#include "Constants.h"
#include "Events.h"
#include "RecordFile.h"
#include <kgc/addon/ModuleId.h>
#include <kgc/app/log/Log.h>
#include <kgc/app/scheduler/Timeout.h>
#include <QDir>
#include <QFile>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <algorithm>
#include <optional>
namespace kgc::addon {
namespace {
const QString kEllipsis = QStringLiteral(u"…");

// 코드 포인트로 잘라 대리 쌍을 가르지 않아요.
QString clipCodePoints(const QString& text, int limit)
{
    if (text.toUcs4().size() <= limit) return text;
    // 앞 limit − 1개 코드 포인트가 끝나는 UTF-16 자리까지 남기고 …를 붙여요.
    qsizetype end = 0;
    for (int kept = 0; kept < limit - 1 && end < text.size(); ++kept) {
        const bool pair = text.at(end).isHighSurrogate() && end + 1 < text.size() && text.at(end + 1).isLowSurrogate();
        end += pair ? 2 : 1;
    }
    return text.left(end) + kEllipsis;
}

// 지역 시각 그대로의 ISODate는 오프셋을 붙이지 않으므로 오프셋 시각으로 바꿔 써요.
QString isoWithOffset(const QDateTime& time)
{
    return time.toOffsetFromUtc(time.offsetFromUtc()).toString(Qt::ISODate);
}

std::optional<Problem> problemFromJson(const QJsonObject& item)
{
    Problem problem;
    problem.time = QDateTime::fromString(item.value(QStringLiteral("time")).toString(), Qt::ISODate);
    problem.lastTime = QDateTime::fromString(item.value(QStringLiteral("lastTime")).toString(), Qt::ISODate);
    problem.count = item.value(QStringLiteral("count")).toInt(0);
    problem.version = item.value(QStringLiteral("version")).toString();
    problem.app = item.value(QStringLiteral("app")).toString();
    problem.file = item.value(QStringLiteral("file")).toString();
    problem.line = item.value(QStringLiteral("line")).toInt(0);
    problem.kind = item.value(QStringLiteral("kind")).toString();
    problem.text = item.value(QStringLiteral("text")).toString();
    if (!problem.time.isValid() || !problem.lastTime.isValid() || problem.count < 1) return std::nullopt;
    if (problem.kind.isEmpty() || problem.text.isEmpty()) return std::nullopt;
    return clipProblem(problem);
}

ProblemKey keyOf(const Problem& problem)
{
    return {problem.kind, problem.file, problem.line, problem.text};
}

struct PluginProblems {
    QList<Problem> list;
    ProblemLimiter limiter;
    int pinned = -1;                 // 이번 불러오기의 첫 load 문제(버리지 않음)
    bool loadPinned = false;
    RecordVersion found = RecordVersion::Readable;
    bool dirty = false;
    QString version;                 // 요약 줄에 쓸 마지막 문제의 판
    QString app;
};

// 200개를 넘으면 고정하지 않은 가장 오래된 줄을 버려요.
void trimProblems(PluginProblems& plugin)
{
    while (plugin.list.size() > kProblemMax) {
        const int drop = plugin.pinned == 0 ? 1 : 0;
        plugin.list.removeAt(drop);
        if (plugin.pinned > drop) --plugin.pinned;
    }
}
}

QList<Problem> parseProblems(const QByteArray& json)
{
    const auto root = QJsonDocument::fromJson(json).object();
    const auto version = root.value(QStringLiteral("version"));
    if (!version.isDouble() || version.toDouble() != 1) return {};
    QList<Problem> problems;
    const auto items = root.value(QStringLiteral("problems")).toArray();
    for (const auto& item : items) {
        if (const auto problem = problemFromJson(item.toObject())) problems.append(*problem);
    }
    if (problems.size() > kProblemMax) problems = problems.mid(problems.size() - kProblemMax);
    return problems;
}

QByteArray writeProblems(const QList<Problem>& problems)
{
    QJsonArray items;
    for (const Problem& problem : problems) {
        QJsonObject item;
        item.insert(QStringLiteral("time"), isoWithOffset(problem.time));
        item.insert(QStringLiteral("lastTime"), isoWithOffset(problem.lastTime));
        item.insert(QStringLiteral("count"), problem.count);
        item.insert(QStringLiteral("version"), problem.version);
        item.insert(QStringLiteral("app"), problem.app);
        item.insert(QStringLiteral("file"), problem.file);
        item.insert(QStringLiteral("line"), problem.line);
        item.insert(QStringLiteral("kind"), problem.kind);
        item.insert(QStringLiteral("text"), problem.text);
        items.append(item);
    }
    QJsonObject root;
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("problems"), items);
    return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

QString problemPlace(const QString& file, int line)
{
    if (file.isEmpty()) return {};
    // 한 번에 넣어야 파일 이름 안의 %1·%2가 뒤 값으로 바뀌지 않고 쓴 그대로 남아요.
    return line > 0 ? QStringLiteral("%1:%2").arg(file, QString::number(line)) : file;
}

Problem clipProblem(Problem problem)
{
    problem.text = clipCodePoints(problem.text, kProblemTextMax);
    problem.file = clipCodePoints(problem.file, kProblemFileMax);
    return problem;
}

QString problemsText(const QString& id, const QList<Problem>& problems, const AppInfo& app)
{
    QString text = QStringLiteral("Plugin: %1 %2 (API %3)\n").arg(id, app.pluginVersion, app.pluginApi);
    text += QStringLiteral("App: K-GroundControl %1 (plugin API %2)\n").arg(app.appVersion, app.appApi);
    text += QStringLiteral("Source: %1\nProblems:\n").arg(app.source);
    for (const Problem& problem : problems) {
        const QString place = problemPlace(problem.file, problem.line);
        text += problem.time.toLocalTime().toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
        text += QStringLiteral("  v") + problem.version + QStringLiteral("  ") + (place.isEmpty() ? QStringLiteral("-") : place);
        text += QStringLiteral("  ") + problem.text;
        if (problem.count > 1) text += QStringLiteral("  (×%1)").arg(problem.count);
        text += QLatin1Char('\n');
    }
    return text;
}

struct ProblemLog::Private {
    ProblemLog* owner = nullptr;
    QString recordsDir;
    QHash<QString, PluginProblems> plugins;
    QHash<QString, kgc::app::scheduler::Timeout*> windows;
    QSet<QString> read;
    QSet<QString> forgotten;
    kgc::app::scheduler::Timeout* save = nullptr;
    bool saveRunning = false;

    QString pathOf(const QString& name) const
    {
        return recordsDir + QLatin1Char('/') + name + QStringLiteral("/problems.json");
    }
    void readFile(const QString& name);
    bool writeFile(const QString& name);   // 거짓 = 쓰기 실패(WARN을 남김), 쓸 것 없음·메모리에만·더 새 기록은 참
    void markDirty(const QString& name);
    void append(const QString& name, Problem problem);
    Admit merge(const QString& name, const Problem& problem);
};

void ProblemLog::Private::readFile(const QString& name)
{
    read.insert(name);
    forgotten.remove(name);
    auto& plugin = plugins[name];
    if (recordsDir.isEmpty()) return;
    QFile file(pathOf(name));
    if (!file.exists()) return;
    const QString relative = name + QStringLiteral("/problems.json");
    if (!file.open(QIODevice::ReadOnly)) {
        plugin.found = RecordVersion::Unreadable;
    } else {
        const QByteArray bytes = file.readAll();
        plugin.found = recordVersion(bytes);
        if (plugin.found == RecordVersion::Readable) plugin.list = parseProblems(bytes) + plugin.list;
    }
    if (plugin.found == RecordVersion::Newer) {
        KGC_LOG_WARN(kCategory, AddonEvent::RecordFailed, "Plugin record failed: %1, %2", relative, QStringLiteral("newer"));
    } else if (plugin.found == RecordVersion::Unreadable) {
        KGC_LOG_WARN(kCategory, AddonEvent::RecordFailed, "Plugin record failed: %1, %2", relative, QStringLiteral("unreadable"));
    }
    trimProblems(plugin);
}

bool ProblemLog::Private::writeFile(const QString& name)
{
    auto it = plugins.find(name);
    if (it == plugins.end() || !it->dirty || recordsDir.isEmpty()) return true;
    QDir().mkpath(recordsDir + QLatin1Char('/') + name);
    if (writeRecord(pathOf(name), writeProblems(it->list), it->found)) {
        it->found = RecordVersion::Readable;
        it->dirty = false;
        return true;
    }
    if (it->found == RecordVersion::Newer) return true;
    KGC_LOG_WARN(kCategory, AddonEvent::RecordFailed, "Plugin record failed: %1, %2",
                 name + QStringLiteral("/problems.json"), QStringLiteral("write"));
    return false;
}

void ProblemLog::Private::markDirty(const QString& name)
{
    plugins[name].dirty = true;
    // 재는 중이면 다시 걸지 않아요: 계속 바뀌는 플러그인의 문제도 1초 안에 저장되게요.
    if (!saveRunning) {
        saveRunning = true;
        save->start(kProblemsSaveDelay);
    }
    emit owner->changed(name);
}

void ProblemLog::Private::append(const QString& name, Problem problem)
{
    auto& plugin = plugins[name];
    problem.lastTime = problem.time;
    problem.count = 1;
    problem.sinceLoad = true;
    plugin.list.append(problem);
    if (problem.kind == QLatin1StringView("load") && !plugin.loadPinned) {
        plugin.loadPinned = true;
        plugin.pinned = static_cast<int>(plugin.list.size() - 1);
    }
    trimProblems(plugin);
}

Admit ProblemLog::Private::merge(const QString& name, const Problem& problem)
{
    auto& list = plugins[name].list;
    const auto key = keyOf(problem);
    for (auto it = list.rbegin(); it != list.rend(); ++it) {
        if (it->sinceLoad && keyOf(*it) == key) {
            ++it->count;
            it->lastTime = problem.time;
            return Admit::Merged;
        }
    }
    // 합칠 줄이 200개 규칙으로 버려졌으면 새 줄로 남기되 로그는 쓰지 않아요.
    append(name, problem);
    return Admit::Merged;
}

ProblemLog::ProblemLog(QString recordsDir, QObject* parent)
    : QObject(parent), d_(std::make_unique<Private>())
{
    d_->owner = this;
    d_->recordsDir = std::move(recordsDir);
    d_->save = new kgc::app::scheduler::Timeout(QStringLiteral("addonProblemsSave"), this);
    connect(d_->save, &kgc::app::scheduler::Timeout::expired, this, [this] {
        d_->saveRunning = false;
        flush();
    });
}

ProblemLog::~ProblemLog() = default;

void ProblemLog::load(const QStringList& names)
{
    for (const QString& name : names) {
        if (!d_->read.contains(name)) d_->readFile(name);
    }
}

Admit ProblemLog::add(const QString& name, Problem problem)
{
    problem = clipProblem(problem);
    // 지운 플러그인의 늦은 문제가 기록 폴더를 다시 만들지 않게 버려요(돌려주는 값은 "더하지 않음").
    if (d_->forgotten.contains(name)) return Admit::Suppressed;
    if (!d_->read.contains(name)) d_->readFile(name);
    auto& plugin = d_->plugins[name];
    plugin.version = problem.version;
    plugin.app = problem.app;
    const Admit admit = plugin.limiter.admit(keyOf(problem), problem.time.toMSecsSinceEpoch());
    if (admit == Admit::Suppressed) {
        if (plugin.limiter.suppressed() == 1) {
            auto*& window = d_->windows[name];
            if (!window) {
                window = new kgc::app::scheduler::Timeout(QStringLiteral("addonProblemWindow"), this);
                connect(window, &kgc::app::scheduler::Timeout::expired, this,
                        [this, name] { endWindow(name, QDateTime::currentDateTime()); });
            }
            window->start(kProblemWindow);
        }
        return admit;
    }
    if (admit == Admit::Merged) {
        d_->merge(name, problem);
    } else {
        d_->append(name, problem);
        KGC_LOG_WARN(kCategory, AddonEvent::PluginProblem, "Plugin problem: %1, %2:%3, %4", name,
                     problem.file.isEmpty() ? QStringLiteral("-") : problem.file, problem.file.isEmpty() ? 0 : problem.line,
                     problem.text);
    }
    d_->markDirty(name);
    return admit;
}

void ProblemLog::endWindow(const QString& name, const QDateTime& at)
{
    if (d_->forgotten.contains(name) || !d_->plugins.contains(name)) return;
    if (auto* window = d_->windows.value(name)) window->stop();
    auto& plugin = d_->plugins[name];
    const int suppressed = plugin.limiter.suppressed();
    if (suppressed <= 0) return;
    Problem summary;
    summary.time = at;
    summary.version = plugin.version;
    summary.app = plugin.app;
    summary.kind = QStringLiteral("runtime");
    summary.text = QStringLiteral("Problems suppressed: %1 in 10 s").arg(suppressed);
    d_->append(name, summary);
    KGC_LOG_WARN(kCategory, AddonEvent::ProblemsSuppressed, "Plugin problems suppressed: %1, %2 in 10 s", name, suppressed);
    plugin.limiter.resetWindow(at.toMSecsSinceEpoch());
    d_->markDirty(name);
}

QList<Problem> ProblemLog::list(const QString& name) const
{
    return d_->plugins.value(name).list;
}

int ProblemLog::sinceLoad(const QString& name) const
{
    const auto list = d_->plugins.value(name).list;
    return static_cast<int>(std::ranges::count_if(list, [](const Problem& problem) { return problem.sinceLoad; }));
}

void ProblemLog::markLoaded(const QString& name)
{
    if (d_->forgotten.contains(name)) return;
    if (!d_->read.contains(name)) d_->readFile(name);
    auto& plugin = d_->plugins[name];
    for (Problem& problem : plugin.list) problem.sinceLoad = false;
    plugin.pinned = -1;
    plugin.loadPinned = false;
    plugin.limiter = ProblemLimiter();
    emit changed(name);
}

bool ProblemLog::clear(const QString& name)
{
    if (d_->forgotten.contains(name)) return true;
    if (!d_->read.contains(name)) d_->readFile(name);
    auto& plugin = d_->plugins[name];
    plugin.list.clear();
    plugin.pinned = -1;
    plugin.limiter = ProblemLimiter();
    plugin.dirty = true;
    const bool written = d_->writeFile(name);
    emit changed(name);
    return written;
}

QString ProblemLog::copyText(const QString& name, const AppInfo& app) const
{
    return problemsText(name, list(name), app);
}

void ProblemLog::forget(const QString& name)
{
    d_->plugins.remove(name);
    delete d_->windows.take(name);
    d_->read.remove(name);
    d_->forgotten.insert(name);
    emit changed(name);
}

void ProblemLog::flush()
{
    const auto names = d_->plugins.keys();
    for (const QString& name : names) d_->writeFile(name);
}
}
