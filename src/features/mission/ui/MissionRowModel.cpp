// [0.7.0 6.5] specs/features/0.7.0-mission-code.md
#include "MissionRowModel.h"
#include "Constants.h"
#include "MissionEdits.h"
#include "MissionRows.h"
#include "MissionText.h"
#include <kgc/app/units/Units.h>
#include <kgc/mission/MissionService.h>
#include <kgc/safety/Settings.h>
#include <kgc/vehicle/safety/GuidedLimits.h>
#include <kgc/vehicle/states/VehicleStates.h>
#include <QCoreApplication>
namespace kgc::mission {
namespace {
// 고도로 보이는 줄(고칠 수 있는 줄, 쿼드플레인의 이륙 줄)의 고도가 유도 한계나 입력 범위 밖이면 a2예요.
QString rowAltitudeWarning(const MissionEntry& entry, RowKind kind, bool relative, double minM, double maxM)
{
    if (!altitudeEditable(entry, kind) && !(kind == RowKind::Takeoff && relative)) return {};
    const double meters = entry.item.param7;
    if (!(meters < minM || meters > maxM || meters < kAltitudeMinM || meters > kAltitudeMaxM)) return {};
    return QCoreApplication::translate("Mission", QT_TRANSLATE_NOOP("Mission", "유도 비행 한계 %1~%2 m 밖"))
        .arg(kgc::app::units::lengthNumber(minM), kgc::app::units::lengthNumber(maxM));
}
}
MissionRowModel::MissionRowModel(MissionEditor& editor, QObject* parent) : QAbstractListModel(parent), editor_(editor)
{
    for (auto signal : {&MissionEditor::draftChanged, &MissionEditor::relationChanged, &MissionEditor::kindChanged})
        connect(&editor_, signal, this, &MissionRowModel::refresh);
    connect(&editor_, &MissionEditor::serviceChanged, this, &MissionRowModel::rebindService);
    namespace settings = kgc::safety::settings;
    settings::onGuidedMinAltitudeMChanged(this, [this](double) { refresh(); });
    settings::onGuidedMaxAltitudeMChanged(this, [this](double) { refresh(); });
    snapshot_ = snapshot();
    rebindService();
}
void MissionRowModel::rebindService()
{
    for (const auto& link : std::as_const(serviceLinks_)) disconnect(link);
    serviceLinks_.clear();
    if (auto* service = editor_.service()) {
        serviceLinks_.append(connect(service, &MissionService::syncChanged, this, &MissionRowModel::refresh));
        serviceLinks_.append(connect(service->vehicle().states(), &kgc::vehicle::states::VehicleStates::armingChanged, this,
                                     &MissionRowModel::refresh));
    }
    refresh();
}
MissionRowModel::Snapshot MissionRowModel::snapshot() const
{
    Snapshot now;
    now.entries = editor_.draft().entries;
    now.rows = editor_.rows();
    now.relative = relativeTakeoff(editor_.rules(), editor_.kind().vehicleClass);
    const auto limits = kgc::vehicle::safety::guidedLimits();
    now.minAltitudeM = limits.minAltitudeM;
    now.maxAltitudeM = limits.maxAltitudeM;
    // 지금 항목은 시동이 걸려 있고 기체 목록과 같고 기체가 보낸 전체 수가 줄 수와 같을 때만 보여요(6.1-58).
    const MissionService* service = editor_.service();
    if (service && service->vehicle().states()->arming().armed && editor_.relation() == DraftRelation::Same) {
        const auto sync = service->sync();
        if (sync.total == sync.count) now.currentRow = sync.currentRow;
    }
    if (now.rows.virtualTop) now.ids.append(kTopRow);
    for (const MissionEntry& entry : std::as_const(now.entries)) now.ids.append(entry.id);
    if (now.rows.virtualBottom) now.ids.append(kBottomRow);
    return now;
}
QVariant MissionRowModel::valueOf(const Snapshot& snapshot, int row, int role)
{
    if (row < 0 || row >= snapshot.ids.size()) return {};
    const int id = snapshot.ids.at(row);
    if (id == kTopRow || id == kBottomRow) {
        const bool top = id == kTopRow;
        switch (role) {
        case RowIdRole: return id;
        case NumberRole: return 0;
        case KindRole: return top ? -2 : -3;
        case TitleRole:
            return top ? QCoreApplication::translate("Mission", QT_TRANSLATE_NOOP("Mission", "이륙 없음"))
                       : QCoreApplication::translate("Mission", QT_TRANSLATE_NOOP("Mission", "끝나면"));
        case ValueRole:
        case WarningRole: return QString();
        case CurrentRole:
        case MovableUpRole:
        case MovableDownRole:
        case RemovableRole: return false;
        default: return {};
        }
    }
    const int index = row - (snapshot.rows.virtualTop ? 1 : 0);
    const MissionEntry& entry = snapshot.entries.at(index);
    const RowKind kind = snapshot.rows.kinds.value(index, RowKind::Other);
    const bool movable = kind != RowKind::Takeoff && kind != RowKind::End;
    const int lo = snapshot.rows.lo;
    const int hi = snapshot.rows.hi;
    switch (role) {
    case RowIdRole: return id;
    case NumberRole: return index + 1;
    case KindRole: return int(kind);
    case TitleRole: return rowTitle(entry, kind);
    case ValueRole: return rowValue(snapshot.entries, index, kind, snapshot.relative);
    case WarningRole: {
        const QString altitude = rowAltitudeWarning(entry, kind, snapshot.relative, snapshot.minAltitudeM, snapshot.maxAltitudeM);
        if (!altitude.isEmpty()) return altitude;
        if (jumpMissing(snapshot.entries, index))
            return QCoreApplication::translate("Mission", QT_TRANSLATE_NOOP("Mission", "%1번 항목: 점프 대상 없음")).arg(index + 1);
        return QString();
    }
    case CurrentRole: return snapshot.currentRow > 0 && index + 1 == snapshot.currentRow;
    case MovableUpRole: return movable && lo < index && index <= hi - 1;
    case MovableDownRole: return movable && lo <= index && index < hi - 1;
    case RemovableRole: return true;
    default: return {};
    }
}
void MissionRowModel::refresh()
{
    Snapshot now = snapshot();
    if (now.ids != snapshot_.ids) {
        beginResetModel();
        snapshot_ = std::move(now);
        endResetModel();
        return;
    }
    // 같은 줄 차례면 값이 바뀐 줄만 알려요(끄는 동안 대리자와 입력란이 다시 만들어지지 않게).
    QList<int> changed;
    for (int row = 0; row < now.ids.size(); ++row) {
        for (int role = RowIdRole; role <= RemovableRole; ++role) {
            if (valueOf(now, row, role) == valueOf(snapshot_, row, role)) continue;
            changed.append(row);
            break;
        }
    }
    snapshot_ = std::move(now);
    for (const int row : std::as_const(changed)) emit dataChanged(index(row), index(row));
}
int MissionRowModel::rowCount(const QModelIndex& parent) const { return parent.isValid() ? 0 : int(snapshot_.ids.size()); }
QVariant MissionRowModel::data(const QModelIndex& index, int role) const
{
    return index.isValid() ? valueOf(snapshot_, index.row(), role) : QVariant();
}
QHash<int, QByteArray> MissionRowModel::roleNames() const
{
    return {{RowIdRole, "rowId"}, {NumberRole, "number"}, {KindRole, "kind"}, {TitleRole, "title"}, {ValueRole, "value"},
            {WarningRole, "warning"}, {CurrentRole, "current"}, {MovableUpRole, "movableUp"}, {MovableDownRole, "movableDown"},
            {RemovableRole, "removable"}};
}
}
