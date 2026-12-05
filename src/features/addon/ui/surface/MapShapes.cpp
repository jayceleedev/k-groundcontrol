// [0.8.0 3.2 3.5 5.9] specs/features/0.8.0-addon-code.md
#include "MapShapes.h"
#include <QJSValue>
#include <QVariantMap>
namespace kgc::addon {
namespace {
// QML이 JS 객체·배열을 QJSValue째 넘기는 칸이 있어요. 앱이 읽는 값(parseShapes)은 맵·목록·수·글이라 끝까지 풀어 둬요.
QVariant plainShapeValue(const QVariant& value)
{
    if (value.metaType() == QMetaType::fromType<QJSValue>()) return value.value<QJSValue>().toVariant();
    if (value.typeId() == QMetaType::QVariantList) {
        QVariantList list;
        for (const QVariant& item : value.toList()) list.append(plainShapeValue(item));
        return list;
    }
    if (value.typeId() == QMetaType::QVariantMap) {
        QVariantMap map = value.toMap();
        for (auto it = map.begin(); it != map.end(); ++it) it.value() = plainShapeValue(it.value());
        return map;
    }
    return value;
}
}

MapShapes::MapShapes(QObject* parent) : QObject(parent) {}

QVariantList MapShapes::shapes() const { return shapes_; }

void MapShapes::setShapes(const QVariantList& shapes)
{
    const QVariantList plain = plainShapeValue(shapes).toList();
    if (plain == shapes_) return;
    shapes_ = plain;
    emit shapesChanged();
}
}
