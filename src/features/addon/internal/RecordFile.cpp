// [0.8.0 6.1] specs/features/0.8.0-addon-code.md
#include "RecordFile.h"
#include <kgc/app/util/Files.h>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <cmath>
namespace kgc::addon {
namespace {
const QString kUnreadableSuffix = QStringLiteral(".unreadable");
}
RecordVersion recordVersion(const QByteArray& json)
{
    const auto document = QJsonDocument::fromJson(json);
    if (!document.isObject()) return RecordVersion::Unreadable;
    const auto version = document.object().value(QStringLiteral("version"));
    if (!version.isDouble()) return RecordVersion::Unreadable;
    const double number = version.toDouble();
    if (number == 1) return RecordVersion::Readable;
    // 정수인 더 큰 판만 "새 앱의 것"으로 봐요: 1.5나 0은 망가진 기록이에요.
    if (number > 1 && std::floor(number) == number) return RecordVersion::Newer;
    return RecordVersion::Unreadable;
}
bool writeRecord(const QString& path, const QByteArray& bytes, RecordVersion found)
{
    if (path.isEmpty() || found == RecordVersion::Newer) return false;
    if (found == RecordVersion::Unreadable && QFile::exists(path)) {
        const QString kept = path + kUnreadableSuffix;
        // 앞서 옮겨 둔 것이 있으면 그것이 처음 망가진 기록이라 그대로 둬요.
        if (!QFile::exists(kept) && !QFile::rename(path, kept)) return false;
    }
    return kgc::app::util::writeWhole(path, bytes);
}
}
