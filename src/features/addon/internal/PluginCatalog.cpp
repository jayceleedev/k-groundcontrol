// [0.8.0 6.8 7.10] specs/features/0.8.0-addon-code.md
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
    PluginRecord* record = find(name);
    if (!record) {
        // 목록에 없던 폴더(새 설치, 손으로 넣고 켜기)는 끝에 붙여요. 차례는 다음 reset이 order.json대로 다시 맞춰요.
        records_.append(PluginRecord{});
        record = &records_.last();
    }
    record->found = std::move(found);
    record->install = std::move(install);
    // 업데이트·되돌리기·다시 읽기는 이번 실행의 확인 결과를 지워요(기능 스펙 6.6-10).
    record->check = UpdateState::None;
    record->availableVersion.clear();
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

void PluginCatalog::setCheck(const QString& name, UpdateState check, const QString& availableVersion)
{
    PluginRecord* record = find(name);
    if (!record) return;
    record->check = check;
    record->availableVersion = availableVersion;
    emit changed(name);
}
}
