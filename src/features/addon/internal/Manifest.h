// [0.8.0 6.2] specs/features/0.8.0-addon-code.md
#pragma once
#include <QByteArray>
#include <QJsonValue>
#include <QString>
#include <expected>
#include <optional>
namespace kgc::addon {
// plugin.json을 읽은 값이에요. 경로: 폴더 기준 상대, "/" 구분, 선언 없음 = ""
struct Manifest { QString id; QJsonValue name; QString version; QString apiVersion; QString author; QJsonValue description;
                  QString icon; QString panel; QString background; QString mapLayer; };
// 먼저 걸린 검사 하나를 알려 줘요(차례는 parseManifest의 차례).
enum class ManifestFailure { NotJson, NotObject, Missing, BadId, BadName, BadVersion, BadApiVersion, BadAuthor, BadPath, NoPart, TooLarge };
struct ManifestProblem { ManifestFailure failure; QString field; int line = 0; };    // line: NotJson일 때만, 1부터
std::expected<Manifest, ManifestProblem> parseManifest(const QByteArray& json);
bool relativePathAllowed(const QString& path);
std::optional<QString> missingFile(const Manifest& manifest, const QString& folder);   // icon, panel, background, mapLayer 차례로 처음 빠진 것
QString textIn(const QJsonValue& text, const QString& language);
QString manifestDetail(const ManifestProblem& problem);                             // Found.detail (영어)
}
