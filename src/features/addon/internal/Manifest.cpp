// [0.8.3 8] specs/features/0.8.3-addon-search.md
// [0.8.3 5.1] specs/features/0.8.3-addon-code.md
// [0.8.0 6.2] specs/features/0.8.0-addon-code.md
#include "Manifest.h"
#include "Constants.h"
#include "Versions.h"
#include <QChar>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLatin1StringView>
#include <QRegularExpression>
#include <algorithm>
#include <array>
namespace kgc::addon {
namespace {
// 종류가 Lo·So라 범주로는 걸리지 않지만 그려지지 않는 다섯 글자예요(한글 채움 넷과 점자 빈칸).
const QString kUndrawnLetters = QStringLiteral(u"\u115F\u1160\u3164\uFFA0\u2800");

bool invisibleCodePoint(char32_t point)
{
    switch (QChar::category(point)) {
    case QChar::Other_Control:
    case QChar::Other_Format:
    case QChar::Separator_Line:
    case QChar::Separator_Paragraph:
        return true;
    default:
        break;
    }
    return QChar::requiresSurrogates(point) ? false : kUndrawnLetters.contains(QChar(static_cast<char16_t>(point)));
}

// 이름·만든 이·설명의 글 하나: 보이는 글자가 있고, 한도 안이고, 숨기거나 뒤집는 글자가 없어야 해요.
bool shownTextAllowed(const QString& text, int maxCodePoints)
{
    const auto points = text.toUcs4();
    if (points.size() > maxCodePoints || text.trimmed().isEmpty()) return false;
    return std::ranges::none_of(points, invisibleCodePoint);
}

// 글, 또는 언어 → 글의 비지 않은 객체예요.
bool localizedTextAllowed(const QJsonValue& value, int maxCodePoints)
{
    if (value.isString()) return shownTextAllowed(value.toString(), maxCodePoints);
    if (!value.isObject() || value.toObject().isEmpty()) return false;
    const auto object = value.toObject();
    return std::ranges::all_of(object, [maxCodePoints](const QJsonValue& item) {
        return item.isString() && shownTextAllowed(item.toString(), maxCodePoints);
    });
}

bool manifestIdValue(const QJsonValue& value) { return value.isString() && pluginIdAllowed(value.toString()); }

bool manifestVersionValue(const QJsonValue& value) { return value.isString() && parseVersion(value.toString()); }
// 숫자 1.0은 1과 같아져 판을 잃으므로 JSON 글만 받아요.
bool manifestApiValue(const QJsonValue& value) { return value.isString() && parseApiVersion(value.toString()); }

bool partPathValue(const QJsonValue& value, QLatin1StringView suffix)
{
    const QString path = value.toString();
    return value.isString() && relativePathAllowed(path) && path.endsWith(suffix, Qt::CaseSensitive);
}
bool manifestIconValue(const QJsonValue& value) { return partPathValue(value, QLatin1StringView(".svg")); }
bool manifestQmlValue(const QJsonValue& value) { return partPathValue(value, QLatin1StringView(".qml")); }

// 부분 다섯이에요. 하나라도 있어야 플러그인이에요(apiVersion과 상관없이 세요).
const std::array<QLatin1StringView, 5> kPartKeys{QLatin1StringView("panel"), QLatin1StringView("background"),
                                                 QLatin1StringView("mapLayer"), QLatin1StringView("window"),
                                                 QLatin1StringView("cell")};

struct FieldRule {
    QLatin1StringView name;
    bool required;
    ManifestFailure failure;
    bool (*valid)(const QJsonValue&);
};
// 필수 필드를 먼저, 그다음 선택 필드를 이 차례로 봐요(먼저 걸린 것 하나를 알려요).
const std::array<FieldRule, 12> kFieldRules{{
    {QLatin1StringView("id"), true, ManifestFailure::BadId, manifestIdValue},
    {QLatin1StringView("name"), true, ManifestFailure::BadName, pluginNameAllowed},
    {QLatin1StringView("version"), true, ManifestFailure::BadVersion, manifestVersionValue},
    {QLatin1StringView("apiVersion"), true, ManifestFailure::BadApiVersion, manifestApiValue},
    {QLatin1StringView("author"), true, ManifestFailure::BadAuthor, pluginAuthorAllowed},
    {QLatin1StringView("description"), false, ManifestFailure::BadName, pluginDescriptionAllowed},
    {QLatin1StringView("icon"), false, ManifestFailure::BadPath, manifestIconValue},
    {QLatin1StringView("panel"), false, ManifestFailure::BadPath, manifestQmlValue},
    {QLatin1StringView("background"), false, ManifestFailure::BadPath, manifestQmlValue},
    {QLatin1StringView("mapLayer"), false, ManifestFailure::BadPath, manifestQmlValue},
    {QLatin1StringView("window"), false, ManifestFailure::BadPath, manifestQmlValue},
    {QLatin1StringView("cell"), false, ManifestFailure::BadPath, manifestQmlValue},
}};

std::optional<ManifestProblem> manifestFieldProblem(const QJsonObject& root)
{
    for (const auto& rule : kFieldRules) {
        const QString field(rule.name);
        if (!root.contains(field)) {
            if (rule.required) return ManifestProblem{ManifestFailure::Missing, field};
            continue;
        }
        if (!rule.valid(root.value(field))) return ManifestProblem{rule.failure, field};
    }
    // window·cell은 0.8.3이 만들지만 지금도 부분으로 세요: 그것만 둔 플러그인이 "API 1.2 필요"로 보이게요.
    const bool hasPart = std::ranges::any_of(kPartKeys, [&root](QLatin1StringView key) { return root.contains(key); });
    if (!hasPart) return ManifestProblem{ManifestFailure::NoPart, {}};
    return std::nullopt;
}
}

std::expected<Manifest, ManifestProblem> parseManifest(const QByteArray& json)
{
    if (json.size() > kManifestMaxBytes) return std::unexpected(ManifestProblem{ManifestFailure::TooLarge, {}});
    QJsonParseError error{};
    const auto document = QJsonDocument::fromJson(json, &error);
    if (document.isNull()) {
        // 줄 번호는 사람이 plugin.json에서 찾도록 1부터 세요.
        const int line = 1 + static_cast<int>(json.left(error.offset).count('\n'));
        return std::unexpected(ManifestProblem{ManifestFailure::NotJson, {}, line});
    }
    if (!document.isObject()) return std::unexpected(ManifestProblem{ManifestFailure::NotObject, {}});
    const auto root = document.object();
    if (const auto problem = manifestFieldProblem(root)) return std::unexpected(*problem);
    Manifest manifest;
    manifest.id = root.value(QStringLiteral("id")).toString();
    manifest.name = root.value(QStringLiteral("name"));
    manifest.version = root.value(QStringLiteral("version")).toString();
    manifest.apiVersion = root.value(QStringLiteral("apiVersion")).toString();
    manifest.author = root.value(QStringLiteral("author")).toString();
    manifest.description = root.value(QStringLiteral("description"));
    manifest.icon = root.value(QStringLiteral("icon")).toString();
    manifest.panel = root.value(QStringLiteral("panel")).toString();
    manifest.background = root.value(QStringLiteral("background")).toString();
    manifest.mapLayer = root.value(QStringLiteral("mapLayer")).toString();
    manifest.window = root.value(QStringLiteral("window")).toString();
    manifest.cell = root.value(QStringLiteral("cell")).toString();
    return manifest;
}

bool relativePathAllowed(const QString& path)
{
    if (path.isEmpty() || path.size() > kManifestPathMax || path.startsWith(QLatin1Char('/'))) return false;
    // \와 :는 Windows에서 다른 폴더·드라이브를 가리킬 수 있어 받지 않아요.
    if (path.contains(QLatin1Char('\\')) || path.contains(QLatin1Char(':'))) return false;
    const auto parts = path.split(QLatin1Char('/'));
    return std::ranges::none_of(parts, [](const QString& part) {
        return part.isEmpty() || part == QLatin1StringView(".") || part == QLatin1StringView("..");
    });
}

bool pluginIdAllowed(const QString& id)
{
    static const QRegularExpression shape(QRegularExpression::anchoredPattern(QStringLiteral("[a-z0-9][a-z0-9-]{2,39}")));
    // Windows에서는 이 이름의 폴더를 만들 수도 옮겨 넣을 수도 없어요.
    static const QRegularExpression device(
        QRegularExpression::anchoredPattern(QStringLiteral("con|prn|aux|nul|com[0-9]|lpt[0-9]")));
    return shape.match(id).hasMatch() && !device.match(id).hasMatch();
}

bool pluginNameAllowed(const QJsonValue& value) { return localizedTextAllowed(value, kNameMax); }
bool pluginDescriptionAllowed(const QJsonValue& value) { return localizedTextAllowed(value, kDescriptionMax); }
bool pluginAuthorAllowed(const QJsonValue& value) { return value.isString() && shownTextAllowed(value.toString(), kAuthorMax); }

std::optional<QString> missingFile(const Manifest& manifest, const QString& folder)
{
    for (const QString* path : {&manifest.icon, &manifest.panel, &manifest.background, &manifest.mapLayer, &manifest.window,
                                &manifest.cell}) {
        // 같은 이름의 폴더도 파일이 빠진 것으로 봐요.
        if (!path->isEmpty() && !QFileInfo(folder + QLatin1Char('/') + *path).isFile()) return *path;
    }
    return std::nullopt;
}

QString textIn(const QJsonValue& text, const QString& language)
{
    if (text.isString()) return text.toString();
    if (!text.isObject()) return {};
    const auto object = text.toObject();
    if (object.contains(language)) return object.value(language).toString();
    if (object.contains(QStringLiteral("en"))) return object.value(QStringLiteral("en")).toString();
    // QJsonObject는 키를 이름순으로 두므로 첫 항목은 이름순의 첫 키예요.
    return object.isEmpty() ? QString() : object.constBegin().value().toString();
}

QString manifestDetail(const ManifestProblem& problem)
{
    switch (problem.failure) {
    case ManifestFailure::NotJson: return QStringLiteral("not JSON at line %1").arg(problem.line);
    case ManifestFailure::NotObject: return QStringLiteral("not a JSON object");
    case ManifestFailure::Missing: return problem.field + QStringLiteral(": missing");
    case ManifestFailure::BadId:
    case ManifestFailure::BadName:
    case ManifestFailure::BadVersion:
    case ManifestFailure::BadApiVersion:
    case ManifestFailure::BadAuthor: return problem.field + QStringLiteral(": bad value");
    case ManifestFailure::BadPath: return problem.field + QStringLiteral(": bad path");
    case ManifestFailure::NoPart: return QStringLiteral("no panel, background, mapLayer, window or cell");
    case ManifestFailure::TooLarge: return QStringLiteral("larger than 64 KiB");
    }
    return {};
}
}
