// [0.8.0 6.2] specs/features/0.8.0-addon-code.md
#pragma once
#include <QString>
#include <QVersionNumber>
#include <optional>
namespace kgc::addon {
// 플러그인 API 판 "주.부"예요.
struct ApiVersion { int major; int minor; };
std::optional<ApiVersion> parseApiVersion(const QString& text);    // ^(0|[1-9]\d{0,3})\.(0|[1-9]\d{0,3})$
bool apiCompatible(ApiVersion plugin, ApiVersion app);              // 앞자리 같고 plugin.minor <= app.minor
std::optional<QVersionNumber> parseVersion(const QString& text);    // 정확히 세 부분, 앞 0 없음, 부분마다 0~99999
bool newerVersion(const QString& candidate, const QString& installed);
}
