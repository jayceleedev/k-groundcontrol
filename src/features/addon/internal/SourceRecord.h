// [0.8.0 7.7] specs/features/0.8.0-addon-code.md
#pragma once
#include "Manifest.h"
#include <QByteArray>
#include <QDateTime>
#include <QString>
#include <optional>
namespace kgc::addon {
struct InstallFacts;           // PluginCatalog.h(§6.8); PluginCatalog.h가 이 헤더를 include해요
// GitHub에서 설치한 출처예요(source.json, previous.json은 keptAt까지).
struct SourceRecord {
    QString url;               // "https://github.com/<owner>/<repo>"
    QString owner; QString repo;
    QString kind;              // "release" | "branch"
    QString ref;               // 태그 또는 가지 이름
    QString commit;            // 40자리 16진수
    QDateTime installedAt;
    QString pluginVersion;
    QDateTime keptAt;          // previous.json에만
};
std::optional<SourceRecord> parseSource(const QByteArray& json);
QByteArray writeSource(const SourceRecord& record);
bool sourceApplies(const SourceRecord& source, const Manifest& manifest);   // source.pluginVersion == manifest.version
InstallFacts readInstallFacts(const QString& recordsDir, const QString& name, const std::optional<Manifest>& manifest);   // §6.8
}
