// [0.8.0 8.4] specs/features/0.8.0-addon-code.md
#include "ProblemModel.h"
#include "AddonHost.h"
#include "AddonLook.h"
#include "PluginCatalog.h"
#include <QDate>
namespace kgc::addon {
ProblemModel::ProblemModel(AddonHost& host, QObject* parent) : QAbstractListModel(parent), host_(host) {}

int ProblemModel::rowCount(const QModelIndex& parent) const { return parent.isValid() ? 0 : int(problems_.size()); }

QVariant ProblemModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= problems_.size()) return {};
    const Problem& problem = problems_.at(index.row());
    switch (static_cast<Role>(role)) {
    case Role::Line: {
        // 지금 버전과 다른 버전 때의 문제는 줄 끝에 그 버전이 붙어요.
        const PluginRecord* record = host_.catalog().find(plugin_);
        const QString current = record && record->found.manifest ? record->found.manifest->version : QString();
        return problemLine(problem.time, problemPlace(problem.file, problem.line), problem.text, problem.count, problem.version,
                           current, QDate::currentDate());
    }
    case Role::Time: return problem.time.toString(Qt::ISODate);
    case Role::Place: return problemPlace(problem.file, problem.line);
    case Role::Text: return problem.text;
    case Role::Kind: return problem.kind;
    case Role::Version: return problem.version;
    case Role::Count: return problem.count;
    case Role::SinceLoad: return problem.sinceLoad;
    }
    return {};
}

QHash<int, QByteArray> ProblemModel::roleNames() const
{
    return {{int(Role::Line), "line"}, {int(Role::Time), "time"}, {int(Role::Place), "place"}, {int(Role::Text), "text"},
            {int(Role::Kind), "kind"}, {int(Role::Version), "version"}, {int(Role::Count), "count"}, {int(Role::SinceLoad), "sinceLoad"}};
}

void ProblemModel::setPlugin(const QString& id)
{
    plugin_ = id;
    refresh();
}

void ProblemModel::refresh()
{
    beginResetModel();
    problems_ = plugin_.isEmpty() ? QList<Problem>() : host_.problems().list(plugin_);
    endResetModel();
}
}
