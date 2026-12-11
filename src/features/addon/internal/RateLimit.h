// [0.8.0 7.5] specs/features/0.8.0-addon-code.md
#pragma once
#include <QByteArray>
#include <QDateTime>
#include <optional>
namespace kgc::addon {
// 403·429이고 x-ratelimit-remaining이 "0"이며 x-ratelimit-reset이 양의 정수(UTC epoch 초)일 때만 그 시각(UTC)이에요.
std::optional<QDateTime> rateLimitedUntil(int status, const QByteArray& remaining, const QByteArray& reset);
}
