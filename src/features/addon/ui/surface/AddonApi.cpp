// [0.8.0 5.2 5.12 6.6] specs/features/0.8.0-addon-code.md
// [0.8.0 3.2 3.3] specs/features/0.8.0-addon-code.md
#include "AddonApi.h"
#include "AddonHost.h"
#include "AddonLook.h"
#include "Constants.h"
#include "PluginCatalog.h"
#include "ProblemLog.h"
#include "SettingsStore.h"
#include "Watchdog.h"
#include <kgc/app/i18n/Translator.h>
#include <kgc/ui/EngineGuard.h>
#include <kgc/vehicle/registry/Vehicle.h>
#include <kgc/vehicle/registry/VehicleRegistry.h>
#include <QDateTime>
#include <QFileInfo>
#include <QJSValue>
namespace kgc::addon {
namespace {
// Addon 표면이 남기는 문제예요. 판은 그 플러그인의 plugin.json, 앱 판은 빌드의 것이에요.
void addApiProblem(AddonHost& host, const QString& name, const QString& version, const QString& kind, const QString& text)
{
    Problem problem;
    problem.time = QDateTime::currentDateTime();
    problem.lastTime = problem.time;
    problem.version = version;
    problem.app = QStringLiteral(KGC_VERSION);
    problem.kind = kind;
    problem.text = text;
    host.problems().add(name, problem);
}
}

AddonApi::AddonApi(AddonHost& host, const QString& pluginId, QQmlEngine* engine) : QObject(engine), host_(host), id_(pluginId)
{
    // 엔진이 사는 동안 그 플러그인의 plugin.json은 바뀌지 않아요(다시 읽기는 엔진을 먼저 지워요).
    if (const PluginRecord* record = host.catalog().find(pluginId); record && record->found.manifest) {
        id_ = record->found.manifest->id;
        version_ = record->found.manifest->version;
        apiVersion_ = record->found.manifest->apiVersion;
        // 엔진이 파일을 읽는 정규 경로와 같아야 Addon.folder + "icon.svg"가 폴더 안으로 판정돼요.
        folder_ = QUrl::fromLocalFile(QFileInfo(record->found.folder).canonicalFilePath() + QLatin1Char('/'));
    }
    // 기체는 플러그인마다 따로 만들어요(부모 = 이 객체). 허브는 호스트와 함께 먼저 만들어져 사라진 기체의 신호를 먼저 끊어요(5.12).
    auto& registry = host.vehicles();
    for (const auto& vehicle : registry.vehicles()) addVehicle(vehicle.data());
    using kgc::vehicle::registry::VehicleRegistry;
    connect(&registry, &VehicleRegistry::vehicleAdded, this, &AddonApi::addVehicle);
    connect(&registry, &VehicleRegistry::vehicleRemoved, this, &AddonApi::removeVehicle);
    connect(&registry, &VehicleRegistry::activeChanged, this, &AddonApi::followActive);
    connect(&host.settings(), &SettingsStore::changed, this, [this](const QString& name, const QString& key) {
        if (name != id_) return;
        touchPlugin();
        emit settingChanged(key);
    });
}

AddonApi* AddonApi::create(QQmlEngine* engine, QJSEngine*)
{
    if (!engine || kgc::ui::isAppEngine(engine)) return nullptr;
    auto* api = qobject_cast<AddonApi*>(engine->property("kgcAddonApi").value<QObject*>());
    if (api) QQmlEngine::setObjectOwnership(api, QQmlEngine::CppOwnership);
    return api;
}

QString AddonApi::id() const { return id_; }

QString AddonApi::version() const { return version_; }

QString AddonApi::apiVersion() const { return apiVersion_; }

QString AddonApi::appApiVersion() const { return apiText({kApiMajor, kApiMinor}); }

QUrl AddonApi::folder() const { return folder_; }

QString AddonApi::language() const { return host_.translator().language(); }

QList<AddonVehicle*> AddonApi::vehicles() const { return vehicles_.values(); }

AddonVehicle* AddonApi::activeVehicle() const { return vehicles_.value(activeSysid_, nullptr); }

AddonVehicle* AddonApi::vehicle(int sysid) const { return vehicles_.value(sysid, nullptr); }

QVariant AddonApi::setting(const QString& key, const QVariant& fallback) const
{
    return host_.settings().value(id_, key, fallback);
}

bool AddonApi::setSetting(const QString& key, const QVariant& value)
{
    // QML이 JS 객체를 QJSValue째 넘기는 때가 있어요. 저장소는 QJSValue::toVariant()의 값을 받아요(§6.6).
    const QVariant plain = value.metaType() == QMetaType::fromType<QJSValue>() ? value.value<QJSValue>().toVariant() : value;
    const SettingWrite result = host_.settings().setValue(id_, key, plain);
    if (result == SettingWrite::TooMany || result == SettingWrite::TooLarge) {
        addApiProblem(host_, id_, version_, QStringLiteral("settings"), QStringLiteral("Settings limit reached: %1").arg(key));
    }
    return result == SettingWrite::Written;
}

void AddonApi::removeSetting(const QString& key) { host_.settings().remove(id_, key); }

QStringList AddonApi::settingKeys() const { return host_.settings().keys(id_); }

AddonHost& AddonApi::host() const { return host_; }

void AddonApi::addVehicle(kgc::vehicle::registry::Vehicle* vehicle)
{
    if (!vehicle || vehicles_.contains(vehicle->sysid())) return;
    auto* added = new AddonVehicle(host_, id_, *vehicle, this);
    // 부모가 있어도 C++ 소유를 걸어 둬요: 플러그인 JS의 GC가 지우지 않아요(§3.2).
    QQmlEngine::setObjectOwnership(added, QQmlEngine::CppOwnership);
    vehicles_.insert(vehicle->sysid(), added);
    touchPlugin();
    emit vehiclesChanged();
    followActive();
}

void AddonApi::removeVehicle(kgc::vehicle::registry::Vehicle* vehicle)
{
    // 5.12의 ③·④예요: 이 플러그인의 그 기체를 지우고 목록과(활성이었으면) 활성 기체를 알려요.
    if (!vehicle) return;
    AddonVehicle* removed = vehicles_.take(vehicle->sysid());
    if (!removed) return;
    removed->deleteLater();
    touchPlugin();
    emit vehiclesChanged();
    followActive();
}

void AddonApi::followActive()
{
    // 등록부는 사라지는 기체를 vehicleRemoved 동안 아직 활성으로 둬요. 목록에 없으면 활성 없음으로 봐요.
    const auto* active = host_.vehicles().active();
    AddonVehicle* now = active ? vehicles_.value(active->sysid(), nullptr) : nullptr;
    const int sysid = now ? now->sysid() : 0;
    if (sysid == activeSysid_) return;
    AddonVehicle* before = vehicles_.value(activeSysid_, nullptr);
    activeSysid_ = sysid;
    touchPlugin();
    if (before) emit before->activeChanged();
    if (now) emit now->activeChanged();
    emit activeVehicleChanged();
}

void AddonApi::touchPlugin() const
{
    if (Watchdog* watchdog = host_.watchdog()) watchdog->touch(id_);
}
}
