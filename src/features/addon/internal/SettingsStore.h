// [0.8.0 6.6] specs/features/0.8.0-addon-code.md
#pragma once
#include <QByteArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <memory>
#include <optional>
namespace kgc::addon {
// 자기 설정 쓰기의 결과예요(Written만 메모리를 바꿔요).
enum class SettingWrite { Written, BadKey, NotJson, TooMany, TooLarge };
bool settingKeyAllowed(const QString& key);                     // ^[A-Za-z0-9._-]{1,64}$
std::optional<QJsonValue> jsonValueOf(const QVariant& value);   // QJSValue::toVariant()의 값; nullopt = JSON으로 못 씀
SettingWrite checkSetting(const QJsonObject& values, const QString& key, const QVariant& value, QJsonObject* updated);
QJsonObject parseSettings(const QByteArray& json);
QByteArray writeSettings(const QJsonObject& values);
// 플러그인마다 키 → JSON 값 하나의 표와 settings.json을 맡아요(GUI 스레드).
class SettingsStore : public QObject {
    Q_OBJECT
public:
    SettingsStore(QString recordsDir, QObject* parent);
    ~SettingsStore() override;
    void load(const QStringList& names);             // 아직 읽지 않은 이름의 settings.json만 한 번 읽는다
    QVariant value(const QString& name, const QString& key, const QVariant& fallback) const;
    SettingWrite setValue(const QString& name, const QString& key, const QVariant& value);
    bool remove(const QString& name, const QString& key);
    QStringList keys(const QString& name) const;     // 이름순
    void flush();
    void forget(const QString& name);
signals:
    void changed(const QString& name, const QString& key);
private:
    struct Private;
    std::unique_ptr<Private> d_;
};
}
