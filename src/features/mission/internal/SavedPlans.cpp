// [0.7.0 4.9 T7] specs/features/0.7.0-mission-code.md
#include "SavedPlans.h"
#include <QDir>
#include <QFileInfo>
namespace kgc::mission {
QList<SavedPlan> savedPlans(const QString& folder, int limit)
{
    QList<SavedPlan> plans;
    const QDir dir(folder);
    if (!dir.exists()) return plans;
    // QDir::Time은 새것부터이고, 고친 때가 같으면 Qt가 이름순으로 이어 정렬해요.
    const QFileInfoList files = dir.entryInfoList({QStringLiteral("*.plan")}, QDir::Files | QDir::Readable, QDir::Time);
    for (const QFileInfo& file : files) {
        if (plans.size() >= limit) break;
        plans << SavedPlan{file.absoluteFilePath(), file.completeBaseName()};
    }
    return plans;
}
}
