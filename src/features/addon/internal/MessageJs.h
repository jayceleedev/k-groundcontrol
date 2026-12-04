// [0.8.0 5.3] specs/features/0.8.0-addon-code.md
#pragma once
#include <QJSEngine>
#include <QJSValue>
#include <QString>
#include <QVariantMap>
namespace kgc::addon {
// 풀린 메시지 하나를 그 플러그인 엔진의 JS 객체 {name, sysid, compid, time, fields}로 만들어요.
// QVariantList는 진짜 JS 배열로, 나머지는 toScriptValue 그대로
QJSValue messageValue(QJSEngine& engine, const QString& name, int sysid, int compid, qint64 timeMs, const QVariantMap& fields);
}
