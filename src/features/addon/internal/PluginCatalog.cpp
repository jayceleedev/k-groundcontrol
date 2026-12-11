// [0.8.0 6.8 7.7] specs/features/0.8.0-addon-code.md
// [0.8.0 8.4] specs/features/0.8.0-addon-code.md
// [0.8.0 6.8] specs/features/0.8.0-addon-code.md
#include "PluginCatalog.h"
#include <algorithm>
#include <utility>
namespace kgc::addon {
PluginCatalog::PluginCatalog(QObject* parent) : QObject(parent) {}

QList<PluginRecord> PluginCatalog::records() const { return records_; }

PluginRecord* PluginCatalog::find(const QString& name)
{
    const auto it = std::find_if(records_.begin(), records_.end(),
                                 [&name](const PluginRecord& record) { return record.found.folderName == name; });
    return it == records_.end() ? nullptr : &*it;
}

void PluginCatalog::reset(QList<PluginRecord> records)
{
    records_ = std::move(records);
    emit wasReset();
}

void PluginCatalog::rescan(const QString& name, Found found, InstallFacts install)
{
    // 기록에 출처 칸(PluginRecord::install)이 아직 없어 받기만 해요. 그 칸이 생기면 여기서 채워요.
    static_cast<void>(install);
    PluginRecord* record = find(name);
    if (!record) {
        // 목록에 없던 폴더는 끝에 붙여요. 차례는 다음 reset이 order.json대로 다시 맞춰요.
        PluginRecord added;
        added.found = std::move(found);
        records_.append(std::move(added));
    } else {
        record->found = std::move(found);
    }
    emit changed(name);
}

void PluginCatalog::setState(const QString& name, PluginState state)
{
    PluginRecord* record = find(name);
    if (!record || record->state == state) return;
    record->state = state;
    emit changed(name);
}

void PluginCatalog::remove(const QString& name)
{
    const auto removed = records_.removeIf([&name](const PluginRecord& record) { return record.found.folderName == name; });
    if (removed == 0) return;
    // 줄이 빠진 것도 changed 하나로 알려요: 목록 모델은 그 이름이 목록에 없으면 통째로 다시 읽어요.
    emit changed(name);
}
}
