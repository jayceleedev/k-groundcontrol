// [0.7.0 6.5] specs/features/0.7.0-mission-code.md
#include "MissionMarkModel.h"
#include <kgc/app/units/Units.h>
#include <cmath>
namespace kgc::mission {
namespace {
// NaN 고도끼리는 같게 견줘요(글이 없는 표식이 늘 바뀐 것으로 보이지 않게).
bool sameMark(const OverlayMark& a, const OverlayMark& b)
{
    const bool sameAltitude = (std::isnan(a.altitudeM) && std::isnan(b.altitudeM)) || a.altitudeM == b.altitudeM;
    return a.id == b.id && a.number == b.number && a.kind == b.kind && a.state == b.state && a.at.x() == b.at.x() && a.at.y() == b.at.y()
        && a.ground.x() == b.ground.x() && a.ground.y() == b.ground.y() && a.lifted == b.lifted && a.shown == b.shown && a.atHome == b.atHome
        && sameAltitude;
}
}
void MissionMarkModel::set(QList<OverlayMark> marks)
{
    bool sameIds = marks.size() == marks_.size();
    for (qsizetype i = 0; sameIds && i < marks.size(); ++i) sameIds = marks.at(i).id == marks_.at(i).id;
    if (!sameIds) {
        beginResetModel();
        marks_ = std::move(marks);
        endResetModel();
        return;
    }
    qsizetype first = -1;
    qsizetype last = -1;
    for (qsizetype i = 0; i < marks.size(); ++i) {
        if (sameMark(marks.at(i), marks_.at(i))) continue;
        if (first < 0) first = i;
        last = i;
    }
    marks_ = std::move(marks);
    if (first >= 0) emit dataChanged(index(int(first)), index(int(last)));
}
int MissionMarkModel::rowCount(const QModelIndex& parent) const { return parent.isValid() ? 0 : int(marks_.size()); }
QVariant MissionMarkModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= marks_.size()) return {};
    const OverlayMark& mark = marks_.at(index.row());
    switch (role) {
    case MarkIdRole: return mark.id;
    case NumberRole: return mark.number;
    case XRole: return mark.at.x();
    case YRole: return mark.at.y();
    case GroundXRole: return mark.ground.x();
    case GroundYRole: return mark.ground.y();
    case LiftedRole: return mark.lifted;
    case ShownRole: return mark.shown;
    case StateRole: return int(mark.state);
    case AtHomeRole: return mark.atHome;
    case LabelRole: return std::isnan(mark.altitudeM) ? QString() : kgc::app::units::lengthNumber(mark.altitudeM) + QStringLiteral(" m");
    case KindRole: return int(mark.kind);
    default: return {};
    }
}
QHash<int, QByteArray> MissionMarkModel::roleNames() const
{
    return {{MarkIdRole, "markId"}, {NumberRole, "number"}, {XRole, "atX"}, {YRole, "atY"}, {GroundXRole, "groundX"},
            {GroundYRole, "groundY"}, {LiftedRole, "lifted"}, {ShownRole, "shown"}, {StateRole, "markState"}, {AtHomeRole, "atHome"},
            {LabelRole, "label"}, {KindRole, "kind"}};
}
}
