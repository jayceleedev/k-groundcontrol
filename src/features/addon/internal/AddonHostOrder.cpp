// [0.8.0 6.1 6.4 7.9] specs/features/0.8.0-addon-code.md
#include "AddonHostPrivate.h"
#include "Events.h"
#include "PluginCatalog.h"
#include <kgc/addon/ModuleId.h>
#include <kgc/app/log/Log.h>
#include <QFile>
#include <algorithm>
namespace kgc::addon {
namespace {
// 목록 기록을 ▲▼의 새 차례(shown)로 다시 놓아요. reset은 시작·다시 읽기 몫이라(wasReset이면 등록부 항목을 모두 빼고 다시 넣어요)
// 지금 자리마다 find로 얻은 기록에 새 차례의 기록을 옮겨 써요. shown에 없는 이름은 지금 차례대로 끝에 남아요.
void sortCatalog(PluginCatalog& catalog, const QStringList& shown)
{
    QList<PluginRecord> sorted = catalog.records();
    std::ranges::stable_sort(sorted, {}, [&shown](const PluginRecord& record) {
        const qsizetype at = shown.indexOf(record.found.folderName);
        return at < 0 ? shown.size() : at;
    });
    QStringList names;
    for (const PluginRecord& record : catalog.records()) names.append(record.found.folderName);
    QList<PluginRecord*> places;
    for (const QString& name : names) places.append(catalog.find(name));
    for (qsizetype at = 0; at < places.size(); ++at) *places[at] = sorted[at];
}
}

void AddonHost::Private::readOrder()
{
    order = {};
    orderFound = RecordVersion::Readable;
    if (recordsDir.isEmpty()) return;
    QFile file(recordsDir + QStringLiteral("/order.json"));
    if (!file.exists()) return;
    if (!file.open(QIODevice::ReadOnly)) {
        orderFound = RecordVersion::Unreadable;
    } else {
        const QByteArray bytes = file.readAll();
        orderFound = recordVersion(bytes);
        if (orderFound == RecordVersion::Readable) order = parseOrder(bytes);
    }
    if (orderFound == RecordVersion::Readable || orderWarned) return;
    orderWarned = true;
    const QString why = orderFound == RecordVersion::Newer ? QStringLiteral("newer") : QStringLiteral("unreadable");
    KGC_LOG_WARN(kCategory, AddonEvent::RecordFailed, "Plugin record failed: %1, %2", QStringLiteral("order.json"), why);
}

bool AddonHost::Private::writeOrderFile()
{
    // 기록이 메모리에만 있는 실행(기록 폴더 없음)과 더 새 앱의 기록이라 쓰지 않은 것은 실패가 아니에요(토스트 없음).
    if (recordsDir.isEmpty()) return true;
    if (writeRecord(recordsDir + QStringLiteral("/order.json"), writeOrder(order), orderFound)) {
        orderFound = RecordVersion::Readable;
        return true;
    }
    if (orderFound == RecordVersion::Newer) return true;
    KGC_LOG_WARN(kCategory, AddonEvent::RecordFailed, "Plugin record failed: %1, %2", QStringLiteral("order.json"), QStringLiteral("write"));
    return false;
}

bool AddonHost::move(const QString& name, int delta)
{
    const QStringList names = d_->present();
    const QStringList moved = moveBy(d_->order.order, names, name, delta);
    if (moved == d_->order.order) return true;
    d_->order.order = moved;
    const bool written = d_->writeOrderFile();
    const QStringList shown = listed(moved, names);
    KGC_LOG_DEBUG(kCategory, AddonEvent::OrderChanged, "Plugin order: %1", shown.join(QLatin1Char(',')));
    // 열린 패널·엔진은 그대로 두고 차례만 바꿔요. catalogChanged를 받은 AddonUiLink가 등록부를 setOrder해요.
    sortCatalog(*d_->catalog, shown);
    emit catalogChanged(name);
    return written;
}

bool AddonHost::setOff(const QString& name, bool off)
{
    d_->order.off = kgc::addon::setOff(d_->order.off, name, off);
    const bool written = d_->writeOrderFile();
    if (!off) {
        reloadOne(name);
    } else if (d_->engines.contains(name)) {
        stop(name, StopReason::Off);
    } else {
        d_->refreshState(name);
    }
    return written;
}

void AddonHost::forgetOrder(const QString& name)
{
    // 설치 앞 준비(손으로 뺀 같은 이름의 자리·끄기 표시)와 지우기 성공 뒤예요. 없는 이름이면 아무것도 쓰지 않아요.
    const OrderRecord kept = d_->order;
    d_->order.order = forget(d_->order.order, name);
    d_->order.off = forget(d_->order.off, name);
    if (d_->order.order != kept.order || d_->order.off != kept.off) d_->writeOrderFile();
}
}
