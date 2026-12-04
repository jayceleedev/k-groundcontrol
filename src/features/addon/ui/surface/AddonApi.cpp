// [0.8.0 3.2 3.3] specs/features/0.8.0-addon-code.md
#include "AddonApi.h"
#include "AddonHost.h"
#include "AddonLook.h"
#include "Constants.h"
#include "PluginCatalog.h"
#include <kgc/app/i18n/Translator.h>
#include <kgc/ui/EngineGuard.h>
#include <QFileInfo>
namespace kgc::addon {
AddonApi::AddonApi(AddonHost& host, const QString& pluginId, QQmlEngine* engine) : QObject(engine), host_(host), id_(pluginId)
{
    // 엔진이 사는 동안 그 플러그인의 plugin.json은 바뀌지 않아요(다시 읽기는 엔진을 먼저 지워요).
    const PluginRecord* record = host.catalog().find(pluginId);
    if (!record || !record->found.manifest) return;
    id_ = record->found.manifest->id;
    version_ = record->found.manifest->version;
    apiVersion_ = record->found.manifest->apiVersion;
    // 엔진이 파일을 읽는 정규 경로와 같아야 Addon.folder + "icon.svg"가 폴더 안으로 판정돼요.
    folder_ = QUrl::fromLocalFile(QFileInfo(record->found.folder).canonicalFilePath() + QLatin1Char('/'));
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

AddonHost& AddonApi::host() const { return host_; }
}
