// [0.8.0 5.3] specs/features/0.8.0-addon-code.md
#include "MessageJs.h"
#include <QVariantList>
namespace kgc::addon {
namespace {
// 필드 값 하나를 JS 값으로 바꿔요. 수 배열은 newArray로 만들어야 Array.isArray가 참이에요
// (toScriptValue는 QVariantList를 배열을 흉내 내는 목록 객체로 넘겨요).
QJSValue messageFieldValue(QJSEngine& engine, const QVariant& value)
{
    if (value.typeId() != QMetaType::QVariantList) return engine.toScriptValue(value);
    const QVariantList items = value.toList();
    QJSValue array = engine.newArray(static_cast<uint>(items.size()));
    for (qsizetype at = 0; at < items.size(); ++at) array.setProperty(static_cast<quint32>(at), engine.toScriptValue(items.at(at)));
    return array;
}
}

QJSValue messageValue(QJSEngine& engine, const QString& name, int sysid, int compid, qint64 timeMs, const QVariantMap& fields)
{
    QJSValue values = engine.newObject();
    for (auto it = fields.cbegin(); it != fields.cend(); ++it) values.setProperty(it.key(), messageFieldValue(engine, it.value()));
    QJSValue message = engine.newObject();
    message.setProperty(QStringLiteral("name"), name);
    message.setProperty(QStringLiteral("sysid"), sysid);
    message.setProperty(QStringLiteral("compid"), compid);
    // 받은 때(1970부터 ms)는 int에 들지 않아 double로 넘겨요.
    message.setProperty(QStringLiteral("time"), static_cast<double>(timeMs));
    message.setProperty(QStringLiteral("fields"), values);
    return message;
}
}
