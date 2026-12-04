// [0.8.0 6.6] specs/features/0.8.0-addon-code.md
#include "SettingsStore.h"
#include "Constants.h"
#include "Events.h"
#include "RecordFile.h"
#include <kgc/addon/ModuleId.h>
#include <kgc/app/log/Log.h>
#include <kgc/app/scheduler/Timeout.h>
#include <QDir>
#include <QFile>
#include <QHash>
#include <QJsonArray>
#include <QJsonDocument>
#include <QRegularExpression>
#include <QSet>
#include <QVariantList>
#include <QVariantMap>
#include <cmath>
namespace kgc::addon {
namespace {
std::optional<QJsonValue> settingJsonAt(const QVariant& value, int depth);

// 배열·객체는 32단까지만 받아요: 더 깊으면 다음 시작에 Qt가 파일 전체를 읽지 못할 수 있어요.
std::optional<QJsonValue> settingJsonList(const QVariantList& items, int depth)
{
    if (depth >= kSettingsMaxDepth) return std::nullopt;
    QJsonArray array;
    for (const QVariant& item : items) {
        const auto json = settingJsonAt(item, depth + 1);
        if (!json) return std::nullopt;
        array.append(*json);
    }
    return QJsonValue(array);
}

std::optional<QJsonValue> settingJsonMap(const QVariantMap& items, int depth)
{
    if (depth >= kSettingsMaxDepth) return std::nullopt;
    QJsonObject object;
    for (auto it = items.cbegin(); it != items.cend(); ++it) {
        const auto json = settingJsonAt(it.value(), depth + 1);
        if (!json) return std::nullopt;
        object.insert(it.key(), *json);
    }
    return QJsonValue(object);
}

// QJsonValue::fromVariant는 undefined·Date·함수를 null로 바꿔 버리므로 형마다 직접 바꿔요.
std::optional<QJsonValue> settingJsonAt(const QVariant& value, int depth)
{
    switch (value.typeId()) {
    case QMetaType::Nullptr: return QJsonValue(QJsonValue::Null);
    case QMetaType::Bool: return QJsonValue(value.toBool());
    case QMetaType::Int:
    case QMetaType::LongLong: return QJsonValue(value.toLongLong());
    case QMetaType::UInt:
    case QMetaType::ULongLong:
    case QMetaType::Double:
    case QMetaType::Float: {
        const double number = value.toDouble();
        if (!std::isfinite(number)) return std::nullopt;
        return QJsonValue(number);
    }
    case QMetaType::QString: return QJsonValue(value.toString());
    case QMetaType::QVariantList: return settingJsonList(value.toList(), depth);
    case QMetaType::QVariantMap: return settingJsonMap(value.toMap(), depth);
    default: return std::nullopt;
    }
}

struct PluginSettings {
    QJsonObject values;
    RecordVersion found = RecordVersion::Readable;
    bool dirty = false;
    bool saveRunning = false;
};
}

bool settingKeyAllowed(const QString& key)
{
    static const QRegularExpression pattern(QRegularExpression::anchoredPattern(QStringLiteral("[A-Za-z0-9._-]{1,64}")));
    return pattern.match(key).hasMatch();
}

std::optional<QJsonValue> jsonValueOf(const QVariant& value)
{
    return settingJsonAt(value, 0);
}

SettingWrite checkSetting(const QJsonObject& values, const QString& key, const QVariant& value, QJsonObject* updated)
{
    if (!settingKeyAllowed(key)) return SettingWrite::BadKey;
    const auto json = jsonValueOf(value);
    if (!json) return SettingWrite::NotJson;
    // 있는 키를 바꾸는 것은 256개여도 돼요.
    if (!values.contains(key) && values.size() >= kSettingsMaxKeys) return SettingWrite::TooMany;
    QJsonObject next = values;
    next.insert(key, *json);
    // 크기는 실제로 쓰는 바이트(Compact)로 재요.
    if (writeSettings(next).size() > kSettingsMaxBytes) return SettingWrite::TooLarge;
    if (updated) *updated = next;
    return SettingWrite::Written;
}

QJsonObject parseSettings(const QByteArray& json)
{
    const auto root = QJsonDocument::fromJson(json).object();
    const auto version = root.value(QStringLiteral("version"));
    if (!version.isDouble() || version.toDouble() != 1) return {};
    const auto stored = root.value(QStringLiteral("values")).toObject();
    QJsonObject values;
    for (auto it = stored.constBegin(); it != stored.constEnd() && values.size() < kSettingsMaxKeys; ++it) {
        if (settingKeyAllowed(it.key())) values.insert(it.key(), it.value());
    }
    return values;
}

QByteArray writeSettings(const QJsonObject& values)
{
    QJsonObject root;
    root.insert(QStringLiteral("version"), 1);
    root.insert(QStringLiteral("values"), values);
    return QJsonDocument(root).toJson(QJsonDocument::Compact);
}

struct SettingsStore::Private {
    SettingsStore* owner = nullptr;
    QString recordsDir;
    QHash<QString, PluginSettings> plugins;
    QHash<QString, kgc::app::scheduler::Timeout*> saves;
    QSet<QString> read;

    QString relativeOf(const QString& name) const { return name + QStringLiteral("/settings.json"); }
    void readFile(const QString& name);
    void writeFile(const QString& name);
    void scheduleSave(const QString& name);
};

void SettingsStore::Private::readFile(const QString& name)
{
    read.insert(name);
    auto& plugin = plugins[name];
    if (recordsDir.isEmpty()) return;
    QFile file(recordsDir + QLatin1Char('/') + relativeOf(name));
    if (!file.exists()) return;
    if (!file.open(QIODevice::ReadOnly)) {
        plugin.found = RecordVersion::Unreadable;
    } else {
        const QByteArray bytes = file.readAll();
        plugin.found = recordVersion(bytes);
        if (plugin.found == RecordVersion::Readable) plugin.values = parseSettings(bytes);
    }
    if (plugin.found == RecordVersion::Newer) {
        KGC_LOG_WARN(kCategory, AddonEvent::RecordFailed, "Plugin record failed: %1, %2", relativeOf(name), QStringLiteral("newer"));
    } else if (plugin.found == RecordVersion::Unreadable) {
        KGC_LOG_WARN(kCategory, AddonEvent::RecordFailed, "Plugin record failed: %1, %2", relativeOf(name),
                     QStringLiteral("unreadable"));
    }
}

void SettingsStore::Private::writeFile(const QString& name)
{
    auto it = plugins.find(name);
    if (it == plugins.end() || !it->dirty || recordsDir.isEmpty()) return;
    QDir().mkpath(recordsDir + QLatin1Char('/') + name);
    if (writeRecord(recordsDir + QLatin1Char('/') + relativeOf(name), writeSettings(it->values), it->found)) {
        it->found = RecordVersion::Readable;
        it->dirty = false;
    } else if (it->found != RecordVersion::Newer) {
        KGC_LOG_WARN(kCategory, AddonEvent::RecordFailed, "Plugin record failed: %1, %2", relativeOf(name), QStringLiteral("write"));
    }
}

// 바뀐 값의 저장은 처음 바뀐 뒤 500 ms의 Timeout 하나로 모아요(쓰기·지우기 모두). 재는 중에 다시 걸면 처음부터 다시 재므로
// 한 번만 걸어요: 그래야 자주 바꾸는 플러그인의 값도 500 ms 안에 저장되고, 파일을 바뀔 때마다 쓰지 않아요.
void SettingsStore::Private::scheduleSave(const QString& name)
{
    auto& plugin = plugins[name];
    plugin.dirty = true;
    if (plugin.saveRunning) return;
    auto*& save = saves[name];
    if (!save) {
        save = new kgc::app::scheduler::Timeout(QStringLiteral("addonSettingsSave"), owner);
        QObject::connect(save, &kgc::app::scheduler::Timeout::expired, owner, [this, name] {
            plugins[name].saveRunning = false;
            writeFile(name);
        });
    }
    plugin.saveRunning = true;
    save->start(kSettingsSaveDelay);
}

SettingsStore::SettingsStore(QString recordsDir, QObject* parent)
    : QObject(parent), d_(std::make_unique<Private>())
{
    d_->owner = this;
    d_->recordsDir = std::move(recordsDir);
}

SettingsStore::~SettingsStore() = default;

void SettingsStore::load(const QStringList& names)
{
    for (const QString& name : names) {
        if (!d_->read.contains(name)) d_->readFile(name);
    }
}

QVariant SettingsStore::value(const QString& name, const QString& key, const QVariant& fallback) const
{
    const auto values = d_->plugins.value(name).values;
    return values.contains(key) ? values.value(key).toVariant() : fallback;
}

SettingWrite SettingsStore::setValue(const QString& name, const QString& key, const QVariant& value)
{
    if (!d_->read.contains(name)) d_->readFile(name);
    auto& plugin = d_->plugins[name];
    QJsonObject updated;
    const SettingWrite result = checkSetting(plugin.values, key, value, &updated);
    if (result != SettingWrite::Written) return result;
    plugin.values = updated;
    d_->scheduleSave(name);
    emit changed(name, key);
    return result;
}

bool SettingsStore::remove(const QString& name, const QString& key)
{
    if (!d_->read.contains(name)) d_->readFile(name);
    auto& plugin = d_->plugins[name];
    if (!plugin.values.contains(key)) return false;
    plugin.values.remove(key);
    d_->scheduleSave(name);
    emit changed(name, key);
    return true;
}

QStringList SettingsStore::keys(const QString& name) const
{
    return d_->plugins.value(name).values.keys();
}

void SettingsStore::flush()
{
    const auto names = d_->plugins.keys();
    for (const QString& name : names) d_->writeFile(name);
}

void SettingsStore::forget(const QString& name)
{
    d_->plugins.remove(name);
    delete d_->saves.take(name);
    d_->read.remove(name);
}
}
