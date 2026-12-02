// [0.7.0 6.6 6.14] specs/features/0.7.0-mission-code.md
// [0.7.0 6.1 6.4 6.5] specs/features/0.7.0-mission.md
#include "MissionEditController.h"
#include "Constants.h"
#include "MissionEdits.h"
#include "MissionRowModel.h"
#include "MissionRows.h"
#include "MissionText.h"
#include <kgc/app/paths/Paths.h>
#include <kgc/app/units/Units.h>
#include <kgc/safety/Settings.h>
#include <kgc/vehicle/firmware/FirmwarePluginFactory.h>
#include <kgc/vehicle/firmware/MissionRules.h>
#include <kgc/vehicle/safety/GuidedLimits.h>
#include <QCoreApplication>
#include <QDir>
#include <QVariantMap>
#include <cmath>
#include <iterator>
#include <limits>
namespace kgc::mission {
namespace {
using kgc::vehicle::firmware::FirmwarePluginFactory;
using kgc::vehicle::firmware::VehicleClass;
// classNames의 차례예요(k2~k5).
constexpr VehicleClass kClasses[] = {VehicleClass::Multicopter, VehicleClass::FixedWing, VehicleClass::Vtol, VehicleClass::Other};
QString missionText(const char* key) { return QCoreApplication::translate("Mission", key); }
}
MissionEditController::MissionEditController(MissionEditor& editor, kgc::ui::Navigator& navigator)
    : QObject(&editor), editor_(editor), navigator_(navigator), rows_(new MissionRowModel(editor, this))
{
    Q_ASSERT(!instance_);
    instance_ = this;
    // 줄 모델이 먼저 이어져 있어서, 아래 신호를 받은 QML은 늘 새 줄 목록을 읽어요.
    connect(&editor_, &MissionEditor::editingChanged, this, &MissionEditController::editingChanged);
    connect(&editor_, &MissionEditor::historyChanged, this, &MissionEditController::historyChanged);
    connect(&editor_, &MissionEditor::warningChanged, this, &MissionEditController::warningChanged);
    connect(&editor_, &MissionEditor::dragChanged, this, &MissionEditController::dragChanged);
    connect(&editor_, &MissionEditor::selectedChanged, this, [this] {
        emit selectedChanged();
        emit fieldsChanged();
    });
    connect(&editor_, &MissionEditor::draftChanged, this, [this] {
        refreshStats();
        emit draftChanged();
        emit fieldsChanged();
        refreshEnd();
    });
    connect(&editor_, &MissionEditor::placesChanged, this, [this] {
        if (refreshStats()) emit draftChanged();
    });
    connect(&editor_, &MissionEditor::relationChanged, this, &MissionEditController::draftChanged);
    for (auto signal : {&MissionEditor::kindChanged, &MissionEditor::serviceChanged}) {
        connect(&editor_, signal, this, [this] {
            refreshStats();
            emit kindChanged();
            emit draftChanged();
            emit fieldsChanged();
            emit warningChanged();
            refreshEnd();
        });
    }
    namespace settings = kgc::safety::settings;
    settings::onGuidedMinAltitudeMChanged(this, [this](double) { emit fieldsChanged(); });
    settings::onGuidedMaxAltitudeMChanged(this, [this](double) { emit fieldsChanged(); });
    statsSeen_ = statsText();
    endSeen_ = endCommandsNow();
    endIndexSeen_ = endIndex();
    endNoneSeen_ = editor_.rules().endWithoutItem(editor_.kind().vehicleClass);
}
MissionEditController* MissionEditController::create(QQmlEngine* engine, QJSEngine*)
{
    Q_ASSERT(instance_ && instance_->thread() == engine->thread());
    QQmlEngine::setObjectOwnership(instance_, QQmlEngine::CppOwnership);
    return instance_;
}
MissionEditController* MissionEditController::instance() { return instance_; }
MissionEditor& MissionEditController::editor() const { return editor_; }
std::uint16_t MissionEditController::endCommandNow() const
{
    const auto& kinds = editor_.rows().kinds;
    return !kinds.isEmpty() && kinds.last() == RowKind::End ? editor_.draft().entries.last().item.command : 0;
}
QList<std::uint16_t> MissionEditController::endCommandsNow() const
{
    QList<std::uint16_t> commands = editor_.rules().endCommands(editor_.kind().vehicleClass);
    const std::uint16_t current = endCommandNow();
    // 그 종류가 내지 않는 끝(예: VTOL의 21)도 지금 끝이면 이름이 보이게 맨 앞에 둬요.
    if (current != 0 && !commands.contains(current)) commands.prepend(current);
    commands.append(0);
    return commands;
}
void MissionEditController::refreshEnd()
{
    // 끄는 동안 draftChanged가 움직임마다 나도 내림 목록의 모델은 바뀔 때만 알려요(고른 자리를 다시 묶지 않게).
    // 이름은 명령과 "끝 항목이 없을 때 기체가 하는 일"로 정해지므로 그 셋을 견줘요.
    const auto commands = endCommandsNow();
    const int index = endIndex();
    const auto none = editor_.rules().endWithoutItem(editor_.kind().vehicleClass);
    if (commands == endSeen_ && index == endIndexSeen_ && none == endNoneSeen_) return;
    endSeen_ = commands;
    endIndexSeen_ = index;
    endNoneSeen_ = none;
    emit endChanged();
}
bool MissionEditController::refreshStats()
{
    const QString now = statsText();
    if (now == statsSeen_) return false;
    statsSeen_ = now;
    return true;
}
int MissionEditController::selectedRow() const { return indexOfId(editor_.draft().entries, editor_.selectedId()); }
bool MissionEditController::editing() const { return editor_.editing(); }
QAbstractItemModel* MissionEditController::rows() const { return rows_; }
QStringList MissionEditController::firmwareNames() const
{
    QStringList names;
    for (const auto& choice : FirmwarePluginFactory::choices()) names << choice.name;
    return names;
}
double MissionEditController::altitudeFrom() const { return kAltitudeMinM; }
double MissionEditController::altitudeTo() const { return kAltitudeMaxM; }
int MissionEditController::holdTo() const { return kHoldMaxS; }
QUrl MissionEditController::plansFolder() const { return QUrl::fromLocalFile(kgc::app::paths::Paths::missions()); }
double MissionEditController::doubleTapPx() const { return kDoubleTapPx; }
int MissionEditController::selectedId() const { return editor_.selectedId(); }
bool MissionEditController::canUndo() const { return editor_.canUndo(); }
bool MissionEditController::canRedo() const { return editor_.canRedo(); }
QString MissionEditController::title() const { return missionText(QT_TRANSLATE_NOOP("Mission", "미션: %1")).arg(editor_.title()); }
bool MissionEditController::starred() const { return editor_.starred(); }
bool MissionEditController::empty() const { return editor_.draft().entries.isEmpty(); }
bool MissionEditController::hasWaypoint() const { return editor_.rows().kinds.contains(RowKind::Waypoint); }
QString MissionEditController::statsText() const { return kgc::mission::statsText(editor_.stats()); }
QUrl MissionEditController::saveUrl() const
{
    const QString& file = editor_.draft().document.filePath;
    if (!file.isEmpty()) return QUrl::fromLocalFile(file);
    return QUrl::fromLocalFile(QDir(kgc::app::paths::Paths::missions()).filePath(editor_.title() + QStringLiteral(".plan")));
}
bool MissionEditController::hasFile() const { return !editor_.draft().document.filePath.isEmpty(); }
QVariantList MissionEditController::endChoices() const
{
    const auto none = editor_.rules().endWithoutItem(editor_.kind().vehicleClass);
    QVariantList choices;
    for (const std::uint16_t command : endCommandsNow())
        choices << QVariantMap{{QStringLiteral("command"), int(command)}, {QStringLiteral("title"), endTitle(command, none)}};
    return choices;
}
int MissionEditController::endIndex() const { return int(endCommandsNow().indexOf(endCommandNow())); }
QString MissionEditController::warningText() const
{
    return kgc::mission::warningText(editor_.warning(), editor_.rules().landingParam());
}
bool MissionEditController::kindChoosable() const { return !editor_.kindFromVehicle(); }
int MissionEditController::firmwareIndex() const
{
    const auto choices = FirmwarePluginFactory::choices();
    for (qsizetype i = 0; i < choices.size(); ++i)
        if (choices.at(i).autopilot == editor_.kind().autopilot) return int(i);
    return -1;
}
QStringList MissionEditController::classNames() const
{
    return {missionText(QT_TRANSLATE_NOOP("Mission", "멀티콥터")), missionText(QT_TRANSLATE_NOOP("Mission", "비행기")),
            missionText(QT_TRANSLATE_NOOP("Mission", "VTOL")), missionText(QT_TRANSLATE_NOOP("Mission", "기타"))};
}
int MissionEditController::classIndex() const
{
    for (int i = 0; i < int(std::size(kClasses)); ++i)
        if (kClasses[i] == editor_.kind().vehicleClass) return i;
    return -1;
}
int MissionEditController::selectedIndex() const
{
    const auto& rows = editor_.rows();
    const int top = rows.virtualTop ? 1 : 0;
    const int id = editor_.selectedId();
    if (id == kTopRow) return rows.virtualTop ? 0 : -1;
    if (id == kBottomRow) return rows.virtualBottom ? top + int(editor_.draft().entries.size()) : -1;
    const int index = selectedRow();
    return index >= 0 ? top + index : -1;
}
int MissionEditController::fieldKind() const
{
    const int id = editor_.selectedId();
    if (id == kTopRow) return -2;
    if (id == kBottomRow) return -3;
    const int index = selectedRow();
    return index >= 0 ? int(editor_.rows().kinds.value(index, RowKind::Other)) : -1;
}
QString MissionEditController::fieldTitle() const
{
    const int id = editor_.selectedId();
    if (id == kTopRow) return missionText(QT_TRANSLATE_NOOP("Mission", "이륙 없음"));
    if (id == kBottomRow) return missionText(QT_TRANSLATE_NOOP("Mission", "끝나면"));
    const int index = selectedRow();
    if (index < 0) return {};
    const RowKind kind = editor_.rows().kinds.value(index, RowKind::Other);
    return QString::number(index + 1) + QStringLiteral(" ") + rowTitle(editor_.draft().entries.at(index), kind);
}
bool MissionEditController::altitudeShown() const
{
    const int index = selectedRow();
    return index >= 0 && altitudeEditable(editor_.draft().entries.at(index), editor_.rows().kinds.value(index, RowKind::Other));
}
double MissionEditController::altitude() const
{
    return altitudeShown() ? editor_.draft().entries.at(selectedRow()).item.param7 : std::numeric_limits<double>::quiet_NaN();
}
QString MissionEditController::altitudeWarning() const
{
    // 줄 목록 경고(§6.5 warning)의 고도 부분과 같은 조건이에요. 쿼드플레인의 이륙 줄도 고도로 봐요.
    const int index = selectedRow();
    if (index < 0) return {};
    const MissionEntry& entry = editor_.draft().entries.at(index);
    const RowKind kind = editor_.rows().kinds.value(index, RowKind::Other);
    const bool relative = relativeTakeoff(editor_.rules(), editor_.kind().vehicleClass);
    if (!altitudeEditable(entry, kind) && !(kind == RowKind::Takeoff && relative)) return {};
    const auto limits = kgc::vehicle::safety::guidedLimits();
    const double meters = entry.item.param7;
    if (!(meters < limits.minAltitudeM || meters > limits.maxAltitudeM || meters < kAltitudeMinM || meters > kAltitudeMaxM)) return {};
    return missionText(QT_TRANSLATE_NOOP("Mission", "유도 비행 한계 %1~%2 m 밖"))
        .arg(kgc::app::units::lengthNumber(limits.minAltitudeM), kgc::app::units::lengthNumber(limits.maxAltitudeM));
}
bool MissionEditController::holdShown() const
{
    const int index = selectedRow();
    return index >= 0 && editor_.rows().kinds.value(index, RowKind::Other) == RowKind::Waypoint
        && editor_.rules().keepsHold(editor_.kind().vehicleClass);
}
int MissionEditController::hold() const
{
    if (!holdShown()) return 0;
    // 웨이포인트는 param1을 보지 않고 나뉘어서 파일·기체의 NaN이나 아주 큰 수가 올 수 있어요.
    // qRound는 그런 수를 int로 바꾸지 못하므로(디버그 빌드는 멈추고, 릴리스는 값이 정해지지 않아요) 칸이 없을 때처럼 0이에요.
    const double seconds = editor_.draft().entries.at(selectedRow()).item.param1;
    const bool fits = std::isfinite(seconds) && seconds > std::numeric_limits<int>::min() && seconds < std::numeric_limits<int>::max();
    return fits ? qRound(seconds) : 0;
}
bool MissionEditController::canApplyAltitude() const
{
    if (!altitudeShown()) return false;
    const double meters = altitude();
    const auto& kinds = editor_.rows().kinds;
    const auto& entries = editor_.draft().entries;
    for (qsizetype i = 0; i < entries.size(); ++i)
        if (kinds.value(i, RowKind::Other) == RowKind::Waypoint && entries.at(i).item.param7 != meters) return true;
    return false;
}
QString MissionEditController::detailText() const
{
    const int index = selectedRow();
    if (index < 0) return {};
    const RowKind kind = editor_.rows().kinds.value(index, RowKind::Other);
    if (kind == RowKind::Locked) return missionText(QT_TRANSLATE_NOOP("Mission", "패턴 항목 보내기 불가"));
    if (kind != RowKind::Other) return {};
    return rowValue(editor_.draft().entries, index, kind, relativeTakeoff(editor_.rules(), editor_.kind().vehicleClass));
}
QVariantList MissionEditController::savedPlans() const
{
    QVariantList plans;
    for (const SavedPlan& plan : saved_)
        plans << QVariantMap{{QStringLiteral("name"), plan.name}, {QStringLiteral("url"), QUrl::fromLocalFile(plan.path)}};
    return plans;
}
void MissionEditController::newMission()
{
    editor_.newMission();
    enter();
}
void MissionEditController::enter()
{
    editor_.setEditing(true);
    navigator_.open(QString());
    navigator_.openTab(QStringLiteral("mission"));
    takeKeys();
}
void MissionEditController::leave() { editor_.setEditing(false); }
bool MissionEditController::openPlan(const QUrl& url)
{
    const auto opened = editor_.openFile(url.toLocalFile());
    if (!opened) {
        emit toast(missionText(QT_TRANSLATE_NOOP("Mission", "미션 파일 열기 실패")) + QStringLiteral(". ")
                   + failureText(opened.error(), editor_.failedItem()));
        return false;
    }
    enter();
    emit viewWanted();
    return true;
}
bool MissionEditController::saveTo(const QString& path)
{
    const auto saved = editor_.saveFile(path);
    if (!saved) {
        emit toast(missionText(QT_TRANSLATE_NOOP("Mission", "미션 파일 저장 실패")) + QStringLiteral(". ")
                   + failureText(saved.error(), editor_.failedItem()));
        return false;
    }
    emit toast(missionText(QT_TRANSLATE_NOOP("Mission", "파일 저장 완료")));
    return true;
}
bool MissionEditController::save()
{
    const QString file = editor_.draft().document.filePath;
    return !file.isEmpty() && saveTo(file);
}
bool MissionEditController::saveAs(const QUrl& url)
{
    QString path = url.toLocalFile();
    if (!path.endsWith(QStringLiteral(".plan"), Qt::CaseInsensitive)) path += QStringLiteral(".plan");
    return saveTo(path);
}
void MissionEditController::refreshSaved()
{
    const auto now = kgc::mission::savedPlans(kgc::app::paths::Paths::missions(), kSavedPlanLimit);
    bool same = now.size() == saved_.size();
    for (qsizetype i = 0; same && i < now.size(); ++i) same = now.at(i).path == saved_.at(i).path && now.at(i).name == saved_.at(i).name;
    if (same) return;
    saved_ = now;
    emit savedPlansChanged();
}
void MissionEditController::chooseFirmware(int index)
{
    const auto choices = FirmwarePluginFactory::choices();
    if (index < 0 || index >= choices.size()) return;
    MissionKind next = editor_.kind();
    next.autopilot = choices.at(index).autopilot;
    editor_.chooseKind(next);
}
void MissionEditController::chooseClass(int index)
{
    if (index < 0 || index >= int(std::size(kClasses))) return;
    MissionKind next = editor_.kind();
    next.vehicleClass = kClasses[index];
    editor_.chooseKind(next);
}
void MissionEditController::select(int id) { editor_.select(id); }
bool MissionEditController::addAt(const QGeoCoordinate& coordinate)
{
    return editor_.insertWaypoint(coordinate.latitude(), coordinate.longitude()) != 0;
}
bool MissionEditController::insertBefore(int id, const QGeoCoordinate& coordinate)
{
    return editor_.insertBefore(id, coordinate.latitude(), coordinate.longitude()) != 0;
}
void MissionEditController::remove(int id) { editor_.remove(id); }
void MissionEditController::move(int id, int by) { editor_.move(id, by); }
void MissionEditController::addTakeoff() { editor_.addTakeoff(); }
void MissionEditController::chooseEnd(int index)
{
    const auto commands = endCommandsNow();
    if (index < 0 || index >= commands.size()) return;
    editor_.setEnd(commands.at(index));
}
void MissionEditController::setAltitude(int id, double meters) { editor_.setAltitude(id, meters); }
void MissionEditController::setHold(int id, int seconds) { editor_.setHold(id, seconds); }
void MissionEditController::applyAltitude() { editor_.applyAltitude(editor_.selectedId()); }
void MissionEditController::undo() { editor_.undo(); }
void MissionEditController::redo() { editor_.redo(); }
bool MissionEditController::beginDrag(int id) { return editor_.beginDrag(id); }
int MissionEditController::beginInsertDrag(int beforeId, const QGeoCoordinate& coordinate)
{
    return editor_.beginInsertDrag(beforeId, coordinate.latitude(), coordinate.longitude());
}
bool MissionEditController::dragTo(int id, const QGeoCoordinate& coordinate)
{
    return editor_.dragTo(id, coordinate.latitude(), coordinate.longitude());
}
void MissionEditController::endDrag(bool keep) { editor_.endDrag(keep); }
int MissionEditController::dragId() const { return editor_.dragId(); }
void MissionEditController::takeKeys()
{
    if (editor_.editing()) emit keysWanted();
}
}
