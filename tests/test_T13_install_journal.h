// [0.8.0 T13] specs/features/0.8.0-addon-code.md
#pragma once
#include "InstallJournal.h"
#include "PluginOrder.h"
#include "SourceRecord.h"
#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QJsonDocument>
#include <QTemporaryDir>
#include <QtTest>
// T13 두 시험 파일이 함께 쓰는 폴더 만들기·읽기예요. 판은 older 0.9.0, old 1.0.0, new 1.1.0이에요.
namespace t13 {
using namespace kgc::addon;
inline const QString kStaging = QStringLiteral(".staging/0123456789abcdef0123456789abcdef");
inline const QString kTrash = QStringLiteral(".trash/fedcba9876543210fedcba9876543210");
inline const QString kOlder = QStringLiteral("0.9.0");
inline const QString kOld = QStringLiteral("1.0.0");
inline const QString kNew = QStringLiteral("1.1.0");

inline void writeFile(const QString& path, const QByteArray& bytes)
{
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile file(path);
    QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
    file.write(bytes);
}

inline QByteArray readFile(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

// 시험 폴더 하나예요: L = plugins/xyz, S·P·R·T는 plugin-records 아래예요.
struct SwapRoom {
    QTemporaryDir dir;
    SwapRoom()
    {
        QDir().mkpath(plugins());
        QDir().mkpath(records());
    }
    QString plugins() const { return dir.filePath(QStringLiteral("plugins")); }
    QString records() const { return dir.filePath(QStringLiteral("plugin-records")); }
    QString live() const { return plugins() + QStringLiteral("/xyz"); }
    QString staging() const { return records() + u'/' + kStaging; }
    QString previous() const { return records() + QStringLiteral("/xyz/previous"); }
    QString recordsOf() const { return records() + QStringLiteral("/xyz"); }
    QString trash() const { return records() + u'/' + kTrash; }
    QString journal() const { return records() + QStringLiteral("/journal.json"); }
};

// plugin.json과 Panel.qml이 든 플러그인 폴더(판 version)를 만들어요.
inline void makePlugin(const QString& folder, const QString& version)
{
    writeFile(folder + QStringLiteral("/plugin.json"),
              QStringLiteral(R"({"id":"xyz","name":"X","version":"%1","apiVersion":"1.1","author":"A","panel":"Panel.qml"})")
                  .arg(version).toUtf8());
    writeFile(folder + QStringLiteral("/Panel.qml"), "import QtQuick\nItem {}\n");
}

// 폴더의 plugin.json 판이에요(없으면 "-").
inline QString pluginVersion(const QString& folder)
{
    const auto manifest = parseManifest(readFile(folder + QStringLiteral("/plugin.json")));
    return manifest ? manifest->version : QStringLiteral("-");
}

// 판 version의 출처예요. 커밋은 판마다 다르게(older 9…, old a…, new b…), 설치 시각도 판마다 달라요.
inline SourceRecord sourceFor(const QString& version)
{
    const QChar digit = version == kNew ? u'b' : version == kOld ? u'a' : u'9';
    SourceRecord record;
    record.owner = QStringLiteral("o");
    record.repo = QStringLiteral("r");
    record.url = QStringLiteral("https://github.com/o/r");
    record.kind = QStringLiteral("release");
    record.ref = u'v' + version;
    record.commit = QString(40, digit);
    record.installedAt = QDateTime(QDate(2026, 12, 1), QTime(9, 0)).addDays(version == kNew ? 2 : version == kOld ? 1 : 0);
    record.pluginVersion = version;
    return record;
}

inline QJsonObject sourceObject(const QString& version) { return QJsonDocument::fromJson(writeSource(sourceFor(version))).object(); }

inline void writeSourceFile(const QString& path, const QString& version, bool kept = false)
{
    SourceRecord record = sourceFor(version);
    if (kept) record.keptAt = QDateTime(QDate(2026, 12, 4), QTime(9, 30));
    writeFile(path, writeSource(record));
}

// source.json·previous.json이 가리키는 판의 이름이에요(new·old·older, 없으면 -).
inline QString recordName(const QString& path)
{
    const auto record = parseSource(readFile(path));
    if (!record) return QStringLiteral("-");
    return record->pluginVersion == kNew ? QStringLiteral("new") : record->pluginVersion == kOld ? QStringLiteral("old")
                                                                                                  : QStringLiteral("older");
}

// 그 op의 journal이에요(설치·업데이트는 S와 새 판의 출처를 가져요).
inline Journal journalFor(JournalOp op, const QString& id = QStringLiteral("xyz"))
{
    Journal journal;
    journal.op = op;
    journal.id = id;
    journal.trash = kTrash;
    if (op == JournalOp::Install || op == JournalOp::Update) {
        journal.staging = kStaging;
        journal.source = sourceObject(kNew);
    }
    return journal;
}

// 폴더 안을 이름순으로 적어요(폴더는 끝에 /).
inline QString listing(const QString& folder)
{
    QStringList names;
    QDirIterator it(folder, QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        const QFileInfo info(it.next());
        names << QDir(folder).relativeFilePath(info.filePath()) + (info.isDir() && !info.isSymLink() ? QStringLiteral("/") : QString());
    }
    names.sort();
    return names.join(u' ');
}

// 기록 폴더의 .staging·.download·.trash 안에 남은 것이에요(없으면 "nothing").
inline QString leftOver(const SwapRoom& room)
{
    QStringList left;
    for (const QString& name : {QStringLiteral(".staging"), QStringLiteral(".download"), QStringLiteral(".trash")}) {
        const QDir folder(room.records() + u'/' + name);
        for (const QString& entry : folder.entryList(QDir::AllEntries | QDir::Hidden | QDir::System | QDir::NoDotAndDotDot, QDir::Name)) {
            const QString inside = listing(folder.filePath(entry));
            left << name + u'/' + entry.left(4) + QStringLiteral("…: ") + (inside.isEmpty() ? QStringLiteral("(empty)") : inside);
        }
    }
    return left.isEmpty() ? QStringLiteral("nothing") : left.join(QStringLiteral("; "));
}

// 끝 상태예요: L 판, P 판, source.json·previous.json의 판 이름.
inline QString finalState(const SwapRoom& room)
{
    const auto version = [](const QString& folder) { return QFileInfo::exists(folder) ? pluginVersion(folder) : QStringLiteral("-"); };
    const auto source = [&room](const char* file) {
        const auto record = parseSource(readFile(room.recordsOf() + u'/' + QLatin1StringView(file)));
        return record ? record->pluginVersion : QStringLiteral("-");
    };
    return QStringLiteral("L %1, P %2, src %3, prev %4").arg(version(room.live()), version(room.previous()), source("source.json"),
                                                            source("previous.json"));
}

inline const QByteArray kOrderBefore(R"({"off":["xyz"],"order":["xyz","y"],"version":1})");

// "앞": install S R; update L S P R(src=old prev=older, 첫 업데이트는 P·prev 없음); rollback·remove L P R(src=new prev=old).
inline void makeBefore(const SwapRoom& room, JournalOp op, bool first)
{
    QDir().mkpath(room.recordsOf());
    if (op == JournalOp::Install) {
        makePlugin(room.staging(), kNew);
    } else if (op == JournalOp::Update) {
        makePlugin(room.live(), kOld);
        makePlugin(room.staging(), kNew);
        writeSourceFile(room.recordsOf() + "/source.json", kOld);
        if (!first) makePlugin(room.previous(), kOlder);
        if (!first) writeSourceFile(room.recordsOf() + "/previous.json", kOlder, true);
    } else {
        makePlugin(room.live(), kNew);
        makePlugin(room.previous(), kOld);
        writeSourceFile(room.recordsOf() + "/source.json", kNew);
        writeSourceFile(room.recordsOf() + "/previous.json", kOld, true);
        writeFile(room.records() + "/order.json", kOrderBefore);
    }
}

// 작업 끝의 치우기예요(Installer): journal.json이 없을 때만 그 작업의 S·T를 지워요.
inline void endJob(InstallJournal& journal, const SwapRoom& room)
{
    if (journal.pending()) return;
    removeTree(room.staging());
    removeTree(room.trash());
}
}
