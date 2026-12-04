// [0.8.0 6.4] specs/features/0.8.0-addon-code.md
#pragma once
#include <QByteArray>
#include <QString>
#include <QStringList>
namespace kgc::addon {
struct OrderRecord { QStringList order; QStringList off; };   // order.json: 폴더 이름의 차례와 꺼 둔 것
OrderRecord parseOrder(const QByteArray& json);                // 읽을 수 없으면 빈 기록
QByteArray writeOrder(const OrderRecord& record);
QStringList mergeOrder(const QStringList& saved, const QStringList& present);
QStringList listed(const QStringList& order, const QStringList& present);
QStringList moveBy(const QStringList& order, const QStringList& present, const QString& name, int delta);
QStringList forget(const QStringList& order, const QString& name);
QStringList setOff(const QStringList& off, const QString& name, bool isOff);
}
