// [0.8.0 6.2] specs/features/0.8.0-addon-code.md
#include "Versions.h"
#include <QRegularExpression>
namespace kgc::addon {
std::optional<ApiVersion> parseApiVersion(const QString& text)
{
    // anchoredPattern은 \A…\z라 끝의 줄바꿈도 받지 않아요($는 마지막 \n 앞에서도 맞아요).
    static const QRegularExpression pattern(
        QRegularExpression::anchoredPattern(QStringLiteral(R"((0|[1-9]\d{0,3})\.(0|[1-9]\d{0,3}))")));
    const auto match = pattern.match(text);
    if (!match.hasMatch()) return std::nullopt;
    return ApiVersion{match.captured(1).toInt(), match.captured(2).toInt()};
}
bool apiCompatible(ApiVersion plugin, ApiVersion app)
{
    return plugin.major == app.major && plugin.minor <= app.minor;
}
std::optional<QVersionNumber> parseVersion(const QString& text)
{
    static const QRegularExpression pattern(QRegularExpression::anchoredPattern(
        QStringLiteral(R"((0|[1-9]\d{0,4})\.(0|[1-9]\d{0,4})\.(0|[1-9]\d{0,4}))")));
    const auto match = pattern.match(text);
    if (!match.hasMatch()) return std::nullopt;
    return QVersionNumber(match.captured(1).toInt(), match.captured(2).toInt(), match.captured(3).toInt());
}
bool newerVersion(const QString& candidate, const QString& installed)
{
    const auto a = parseVersion(candidate);
    const auto b = parseVersion(installed);
    return a && b && QVersionNumber::compare(*a, *b) > 0;
}
}
