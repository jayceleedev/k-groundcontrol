// [0.8.0 8.4 4.1] specs/features/0.8.0-addon-code.md
// [0.8.0 8.4] specs/features/0.8.0-addon-code.md
#include "AddonListModel.h"
#include "AddonHost.h"
#include "AddonLook.h"
#include "IconRaster.h"
#include "Manifest.h"
#include "PluginCatalog.h"
#include "ProblemLog.h"
#include <kgc/app/i18n/Translator.h>
namespace kgc::addon {
namespace {
// 줄 하나의 글과 단추를 정하는 사실이에요. GitHub·보관 칸은 기록 폴더의 출처·보관 판(PluginRecord::install)과 업데이트 확인에서 와요.
PluginFacts addonRowFacts(AddonHost& host, const PluginRecord& record)
{
    const QString name = record.found.folderName;
    PluginFacts facts;
    facts.state = record.state;
    facts.reason = record.found.reason;
    facts.needApi = record.found.manifest ? record.found.manifest->apiVersion : QString();
    facts.problemsSinceLoad = host.problems().sinceLoad(name);
    facts.problemsKept = int(host.problems().list(name).size());
    facts.hasPanel = record.found.manifest && !record.found.manifest->panel.isEmpty();
    facts.fromGithub = record.install.source.has_value();
    facts.check = record.check;
    facts.availableVersion = record.availableVersion;
    facts.previousKept = record.install.previous.has_value();
    return facts;
}

// 역할 하나의 값이에요. 글은 부를 때마다 지금 언어로 만들어요(저장하지 않아요).
QVariant addonRowValue(AddonListModel::Role role, const PluginRecord& record, const PluginFacts& facts, const RowButtons& buttons,
                       AddonHost& host)
{
    using R = AddonListModel::Role;
    const auto& manifest = record.found.manifest;
    switch (role) {
    case R::Id: return record.found.folderName;
    case R::Name: {
        const QString name = manifest ? textIn(manifest->name, host.translator().language()) : QString();
        return name.isEmpty() ? record.found.folderName : name;
    }
    case R::Version: return manifest ? manifest->version : QString();
    case R::Author: return manifest ? manifest->author : QString();
    case R::Icon: return host.icons().iconUrl(record.found.folderName);
    case R::Dim: return rowLook(facts).dim;
    case R::SourceText: {
        if (!record.install.source) return sourceText(std::nullopt);
        const SourceRecord& source = *record.install.source;
        return sourceText(SourceView{source.url, source.owner, source.repo, source.kind == u"release", source.ref, source.commit,
                                     source.installedAt});
    }
    case R::ChipText: return rowLook(facts).chipText;
    case R::ChipLevel: return rowLook(facts).chipLevel;
    case R::UpdateText: return rowLook(facts).updateText;
    case R::ProblemCount: return facts.problemsKept;
    // 상태가 아니라 끈 목록을 봐요. 업데이트·되돌리기·지우기 중인 상태는 Off보다 앞서도 스위치가 보이기 때문이에요.
    case R::On: return !host.isOff(record.found.folderName);
    case R::CanMoveUp: return buttons.canMoveUp;
    case R::CanMoveDown: return buttons.canMoveDown;
    case R::ShowSwitch: return buttons.showSwitch;
    case R::CanSwitch: return buttons.canSwitch;
    case R::ShowCheckUpdate: return buttons.showCheckUpdate;
    case R::CanCheckUpdate: return buttons.canCheckUpdate;
    case R::ShowUpdate: return buttons.showUpdate;
    case R::CanUpdate: return buttons.canUpdate;
    case R::CanRemove: return buttons.canRemove;
    case R::ShowRollback: return buttons.showRollback;
    case R::CanRollback: return buttons.canRollback;
    case R::CanCopyProblems: return buttons.canCopyProblems;
    case R::BlockedHint: return buttons.blockedHint;
    case R::HasPanel: return facts.hasPanel;
    case R::State: return int(record.state);
    }
    return {};
}
}

AddonListModel::AddonListModel(AddonHost& host, QObject* parent) : QAbstractListModel(parent), host_(host) {}

int AddonListModel::rowCount(const QModelIndex& parent) const { return parent.isValid() ? 0 : int(order_.size()); }

QVariant AddonListModel::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= order_.size()) return {};
    const PluginRecord* record = host_.catalog().find(order_.at(index.row()));
    if (!record || role < int(Role::Id) || role > int(Role::State)) return {};
    const PluginFacts facts = addonRowFacts(host_, *record);
    const RowContext context{index.row(), int(order_.size()), host_.pluginsEnabled(), host_.recordsLocked(), armed_, jobRunning_};
    return addonRowValue(static_cast<Role>(role), *record, facts, rowButtons(facts, context), host_);
}

QHash<int, QByteArray> AddonListModel::roleNames() const
{
    return {{int(Role::Id), "id"}, {int(Role::Name), "name"}, {int(Role::Version), "version"}, {int(Role::Author), "author"},
            {int(Role::Icon), "icon"}, {int(Role::Dim), "dim"}, {int(Role::SourceText), "sourceText"}, {int(Role::ChipText), "chipText"},
            {int(Role::ChipLevel), "chipLevel"}, {int(Role::UpdateText), "updateText"}, {int(Role::ProblemCount), "problemCount"},
            {int(Role::On), "on"}, {int(Role::CanMoveUp), "canMoveUp"}, {int(Role::CanMoveDown), "canMoveDown"},
            {int(Role::ShowSwitch), "showSwitch"}, {int(Role::CanSwitch), "canSwitch"}, {int(Role::ShowCheckUpdate), "showCheckUpdate"},
            {int(Role::CanCheckUpdate), "canCheckUpdate"}, {int(Role::ShowUpdate), "showUpdate"}, {int(Role::CanUpdate), "canUpdate"},
            {int(Role::CanRemove), "canRemove"}, {int(Role::ShowRollback), "showRollback"}, {int(Role::CanRollback), "canRollback"},
            {int(Role::CanCopyProblems), "canCopyProblems"}, {int(Role::BlockedHint), "blockedHint"}, {int(Role::HasPanel), "hasPanel"},
            {int(Role::State), "state"}};
}

void AddonListModel::reset()
{
    beginResetModel();
    order_.clear();
    for (const PluginRecord& record : host_.catalog().records()) order_.append(record.found.folderName);
    endResetModel();
}

void AddonListModel::moved(const QString& id, int delta)
{
    QStringList now;
    for (const PluginRecord& record : host_.catalog().records()) now.append(record.found.folderName);
    if (now == order_) return;
    const qsizetype from = order_.indexOf(id);
    const qsizetype to = from + delta;
    QStringList expected = order_;
    if (from >= 0 && to >= 0 && to < order_.size()) expected.move(from, to);
    // 목록이 그 한 칸 옮김과 다르면(그사이 다른 바뀜이 있었음) 통째로 다시 읽어요.
    if (expected != now || from == to) {
        reset();
        return;
    }
    // beginMoveRows의 목적지는 옮기기 전 차례의 자리예요: 아래로 옮기면 to 다음 자리를 줘요.
    beginMoveRows({}, int(from), int(from), {}, int(delta > 0 ? to + 1 : to));
    order_ = now;
    endMoveRows();
    refreshAll();
}

void AddonListModel::changed(const QString& id)
{
    const bool listed = host_.catalog().find(id) != nullptr;
    const qsizetype row = order_.indexOf(id);
    if (listed != (row >= 0)) {
        reset();
        return;
    }
    if (row >= 0) emit dataChanged(index(int(row)), index(int(row)));
}

void AddonListModel::refreshAll()
{
    if (!order_.isEmpty()) emit dataChanged(index(0), index(int(order_.size()) - 1));
}

void AddonListModel::setContext(bool armed, bool jobRunning)
{
    if (armed == armed_ && jobRunning == jobRunning_) return;
    armed_ = armed;
    jobRunning_ = jobRunning;
    refreshAll();
}
}
