// [0.8.0 7.5] specs/features/0.8.0-addon-code.md
#include "RateLimit.h"
#include "Constants.h"
#include <QTimeZone>
#include <algorithm>
namespace kgc::addon {
std::optional<QDateTime> rateLimitedUntil(int status, const QByteArray& remaining, const QByteArray& reset)
{
    // retry-after만 있는 2차 한도와 남은 횟수가 있는 거절은 한도로 보지 않아요(풀리는 시각을 모름).
    if (status != kHttpForbidden && status != kHttpTooManyRequests) return std::nullopt;
    if (remaining != "0" || reset.isEmpty()) return std::nullopt;
    if (!std::ranges::all_of(reset, [](char c) { return c >= '0' && c <= '9'; })) return std::nullopt;
    bool ok = false;
    const qint64 seconds = reset.toLongLong(&ok);
    if (!ok || seconds <= 0) return std::nullopt;
    return QDateTime::fromSecsSinceEpoch(seconds, QTimeZone::UTC);
}
}
