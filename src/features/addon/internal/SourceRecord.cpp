// [0.8.0 7.7] specs/features/0.8.0-addon-code.md
#include "SourceRecord.h"
#include "Constants.h"
#include "Events.h"
#include "GithubClient.h"
#include "GithubUrl.h"
#include "PluginCatalog.h"
#include "RecordFile.h"
#include "Versions.h"
#include <kgc/addon/ModuleId.h>
#include <kgc/app/log/Log.h>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
namespace kgc::addon {
namespace {
const QString kGithubSite = QStringLiteral("https://github.com/");

// 지역 시각 그대로의 ISODate는 오프셋을 붙이지 않으므로 오프셋 시각으로 바꿔 써요.
QString sourceTimeText(const QDateTime& time) { return time.toOffsetFromUtc(time.offsetFromUtc()).toString(Qt::ISODate); }

std::optional<QDateTime> sourceTime(const QJsonValue& value)
{
    if (!value.isString()) return std::nullopt;
    const QDateTime time = QDateTime::fromString(value.toString(), Qt::ISODate);
    return time.isValid() ? std::optional(time) : std::nullopt;
}

QString sourceField(const QJsonObject& object, const QString& key)
{
    const QJsonValue value = object.value(key);
    return value.isString() ? value.toString() : QString();
}

// 기록 폴더의 출처 파일 하나를 읽어요. 없으면 조용히 없음, 있는데 못 읽으면 WARN 한 줄과 없음이에요.
std::optional<SourceRecord> sourceFile(const QDir& records, const QString& relative)
{
    QFile file(records.filePath(relative));
    if (!file.exists()) return std::nullopt;
    const QByteArray bytes = file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
    const auto record = parseSource(bytes);
    if (!record) {
        const bool newer = recordVersion(bytes) == RecordVersion::Newer;
        KGC_LOG_WARN(kCategory, AddonEvent::RecordFailed, "Plugin record failed: %1, %2", relative,
                     newer ? QStringLiteral("newer") : QStringLiteral("unreadable"));
    }
    return record;
}
}

std::optional<SourceRecord> parseSource(const QByteArray& json)
{
    if (recordVersion(json) != RecordVersion::Readable) return std::nullopt;
    const QJsonObject object = QJsonDocument::fromJson(json).object();
    SourceRecord record;
    record.url = sourceField(object, QStringLiteral("url"));
    record.owner = sourceField(object, QStringLiteral("owner"));
    record.repo = sourceField(object, QStringLiteral("repo"));
    record.kind = sourceField(object, QStringLiteral("kind"));
    record.ref = sourceField(object, QStringLiteral("ref"));
    record.pluginVersion = sourceField(object, QStringLiteral("pluginVersion"));
    const auto commit = parseSha(sourceField(object, QStringLiteral("commit")).toUtf8());
    const auto installedAt = sourceTime(object.value(QStringLiteral("installedAt")));
    const bool kept = object.contains(QStringLiteral("keptAt"));
    const auto keptAt = sourceTime(object.value(QStringLiteral("keptAt")));
    if (!githubNamesAllowed(record.owner, record.repo) || (record.kind != u"release" && record.kind != u"branch")
        || record.ref.isEmpty() || !commit || !installedAt || (kept && !keptAt) || !parseVersion(record.pluginVersion)
        || record.url != kGithubSite + record.owner + u'/' + record.repo) {
        return std::nullopt;
    }
    record.commit = *commit;
    record.installedAt = *installedAt;
    if (keptAt) record.keptAt = *keptAt;
    return record;
}

QByteArray writeSource(const SourceRecord& record)
{
    QJsonObject object{{QStringLiteral("commit"), record.commit},
                       {QStringLiteral("installedAt"), sourceTimeText(record.installedAt)},
                       {QStringLiteral("kind"), record.kind},
                       {QStringLiteral("owner"), record.owner},
                       {QStringLiteral("pluginVersion"), record.pluginVersion},
                       {QStringLiteral("ref"), record.ref},
                       {QStringLiteral("repo"), record.repo},
                       {QStringLiteral("url"), record.url},
                       {QStringLiteral("version"), 1}};
    if (record.keptAt.isValid()) object.insert(QStringLiteral("keptAt"), sourceTimeText(record.keptAt));
    return QJsonDocument(object).toJson(QJsonDocument::Compact);
}

bool sourceApplies(const SourceRecord& source, const Manifest& manifest) { return source.pluginVersion == manifest.version; }

InstallFacts readInstallFacts(const QString& recordsDir, const QString& name, const std::optional<Manifest>& manifest)
{
    InstallFacts facts;
    // 빈 경로는 QDir에서 앱의 작업 폴더가 되므로 기록이 없는 것으로 봐요.
    if (recordsDir.isEmpty()) return facts;
    const QDir records(recordsDir);
    // 판이 다른 출처는 손으로 바꾼 폴더의 것이라 쓰지 않아요("폴더에 직접 넣음"; 파일은 그대로 둬요).
    const auto source = sourceFile(records, name + QStringLiteral("/source.json"));
    if (source && manifest && sourceApplies(*source, *manifest)) facts.source = source;
    const auto previous = sourceFile(records, name + QStringLiteral("/previous.json"));
    if (previous && QFileInfo(records.filePath(name + QStringLiteral("/previous"))).isDir()) facts.previous = previous;
    QFile kept(records.filePath(name + QStringLiteral("/previous/plugin.json")));
    if (kept.open(QIODevice::ReadOnly)) {
        const auto keptManifest = parseManifest(kept.read(kManifestMaxBytes + 1));
        if (keptManifest) facts.previousApi = keptManifest->apiVersion;
    }
    return facts;
}
}
