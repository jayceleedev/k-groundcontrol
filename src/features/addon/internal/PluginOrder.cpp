// [0.8.0 6.4] specs/features/0.8.0-addon-code.md
#include "PluginOrder.h"
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <algorithm>
namespace kgc::addon {
namespace {
// 비지 않은 글만, 처음 나온 것만 받아요(손으로 고친 파일의 겹침을 버려요).
QStringList orderNames(const QJsonValue& value)
{
    QStringList names;
    if (!value.isArray()) return names;
    const auto items = value.toArray();
    for (const auto& item : items) {
        const QString name = item.toString();
        if (item.isString() && !name.isEmpty() && !names.contains(name)) names.append(name);
    }
    return names;
}
}

OrderRecord parseOrder(const QByteArray& json)
{
    const auto root = QJsonDocument::fromJson(json).object();
    const auto version = root.value(QStringLiteral("version"));
    if (!version.isDouble() || version.toDouble() != 1) return {};
    return {orderNames(root.value(QStringLiteral("order"))), orderNames(root.value(QStringLiteral("off")))};
}

QByteArray writeOrder(const OrderRecord& record)
{
    QJsonObject root;
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("order"), QJsonArray::fromStringList(record.order));
    root.insert(QStringLiteral("off"), QJsonArray::fromStringList(record.off));
    return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

QStringList mergeOrder(const QStringList& saved, const QStringList& present)
{
    QStringList added;
    for (const QString& name : present) {
        if (!saved.contains(name) && !added.contains(name)) added.append(name);
    }
    // QString 차례(UTF-16 코드 단위, 대소문자 구별)라 Zeta가 alpha보다 앞이에요.
    std::ranges::sort(added, [](const QString& a, const QString& b) { return QString::compare(a, b, Qt::CaseSensitive) < 0; });
    return saved + added;
}

QStringList listed(const QStringList& order, const QStringList& present)
{
    QStringList shown;
    for (const QString& name : order) {
        if (present.contains(name)) shown.append(name);
    }
    return shown;
}

QStringList moveBy(const QStringList& order, const QStringList& present, const QString& name, int delta)
{
    QStringList shown = listed(order, present);
    const auto from = shown.indexOf(name);
    if (from < 0) return order;
    const auto to = std::clamp<qsizetype>(from + delta, 0, shown.size() - 1);
    if (to == from) return order;
    shown.move(from, to);
    // 보이는 이름이 차지한 칸에만 새 차례를 돌려 넣어, 없는 폴더의 이름은 제 칸에 남겨요.
    QStringList result = order;
    qsizetype next = 0;
    for (QString& slot : result) {
        if (present.contains(slot)) slot = shown.at(next++);
    }
    return result;
}

QStringList forget(const QStringList& order, const QString& name)
{
    QStringList result = order;
    result.removeAll(name);
    return result;
}

QStringList setOff(const QStringList& off, const QString& name, bool isOff)
{
    QStringList result = forget(off, name);
    if (isOff) result.append(name);
    return result;
}
}
