// [0.8.0 4.12] specs/features/0.8.0-addon-code.md
// [0.8.0 8.4] specs/features/0.8.0-addon-code.md
// [0.8.0 4.1 4.7] specs/features/0.8.0-addon-code.md
// [0.8.0 8.5 4.9 4.2] specs/features/0.8.0-addon-code.md
#include "AddonUiLink.h"
#include "AddonApi.h"
#include "AddonHost.h"
#include "AddonLook.h"
#include "IconRaster.h"
#include "PluginCatalog.h"
#include "ProblemLog.h"
#include "Watchdog.h"
#include <kgc/app/i18n/Translator.h>
#include <kgc/ui/RuntimePanelRegistry.h>
#include <kgc/ui/ThemeSwitcher.h>
#include <kgc/ui/UiRegistry.h>
#include <QCoreApplication>
#include <QQmlEngine>
#include <QQuickWindow>
#include <QStringList>
#include <utility>
namespace kgc::addon {
namespace {
constexpr QLatin1StringView kIdPrefix("addon:");

// 좌 항목·가운데 오류 카드에 보일 문제 하나예요: 멈췄으면 이번 불러온 뒤의 가장 새 것, 아니면 그 첫 것(불러오기 문제가 맨 앞).
QString addonProblemText(const QList<Problem>& problems, PluginState state)
{
    const Problem* chosen = nullptr;
    for (const Problem& problem : problems) {
        if (!problem.sinceLoad) continue;
        if (!chosen) chosen = &problem;
        else if (state == PluginState::Stopped && problem.lastTime >= chosen->lastTime) chosen = &problem;
        if (state != PluginState::Stopped) break;
    }
    if (!chosen) return {};
    const QString place = problemPlace(chosen->file, chosen->line);
    return place.isEmpty() ? chosen->text : place + QStringLiteral("  ") + chosen->text;
}

// 목록의 플러그인 하나를 둘째 쪽 항목으로 옮겨요. 글은 지금 언어로 만들어요.
kgc::ui::RuntimePanelEntry addonEntry(AddonHost& host, const PluginRecord& record, const QString& language)
{
    const QString name = record.found.folderName;
    const auto& manifest = record.found.manifest;
    const QList<Problem> problems = host.problems().list(name);
    PluginFacts facts;
    facts.state = record.state;
    facts.reason = record.found.reason;
    facts.needApi = manifest ? manifest->apiVersion : QString();
    facts.problemsSinceLoad = host.problems().sinceLoad(name);
    facts.problemsKept = int(problems.size());
    facts.hasPanel = manifest && !manifest->panel.isEmpty();
    const EntryLook look = entryLook(facts);
    kgc::ui::RuntimePanelEntry entry;
    entry.id = kIdPrefix + name;
    entry.title = manifest ? textIn(manifest->name, language) : QString();
    if (entry.title.isEmpty()) entry.title = name;
    entry.icon = host.icons().iconUrl(name);
    entry.tint = QStringLiteral("addon");
    entry.statusText = look.statusText;
    entry.statusKind = look.statusKind;
    entry.enabled = look.enabled;
    entry.hasItem = look.hasItem;
    if (manifest)
        entry.subtitle = QCoreApplication::translate("Addon", QT_TRANSLATE_NOOP("Addon", "%1 · %2")).arg(manifest->version, manifest->author);
    entry.problemText = addonProblemText(problems, record.state);
    entry.detailPanel = QStringLiteral("appSettings");
    entry.detailArg = QStringLiteral("addons/") + name;
    return entry;
}
}

AddonPanels::AddonPanels(AddonHost& host, kgc::ui::RuntimePanelRegistry& registry, QObject* parent)
    : kgc::ui::PanelProvider(parent), host_(host), registry_(registry)
{
    // 무엇이든 지우기 전에 셸이 같은 차례에 창을 떼어 내요(직접 연결).
    connect(&host_, &AddonHost::panelReleasing, this, [this](const QString& name) {
        registry_.detach(kIdPrefix + name);
        detached_.insert(name);
    }, Qt::DirectConnection);
    // 멈춤·끄기는 셸이 다시 얻으려다 거절을 받아 오류 카드를 보이게 해요. 다시 읽기는 항목을 모두 빼므로 셸이 닫아요.
    connect(&host_, &AddonHost::catalogChanged, this, [this](const QString& name) {
        if (!detached_.remove(name)) return;
        const PluginRecord* record = host_.catalog().find(name);
        if (record && (record->state == PluginState::Stopped || record->state == PluginState::Off))
            registry_.resetItem(kIdPrefix + name);
    });
    connect(&host_.catalog(), &PluginCatalog::wasReset, this, [this] { detached_.clear(); });
}

QQuickWindow* AddonPanels::panelWindow(const QString& id)
{
    if (!id.startsWith(kIdPrefix)) return nullptr;
    return host_.openPanel(id.mid(kIdPrefix.size()));
}

void AddonPanels::releasePanel(const QString& id)
{
    if (id.startsWith(kIdPrefix)) host_.closePanel(id.mid(kIdPrefix.size()));
}

AddonUiLink::AddonUiLink(kgc::ui::UiRegistry& registry, AddonHost& host, kgc::app::i18n::Translator& translator, QObject* parent)
    : QObject(parent), registry_(registry.runtimePanels), themes_(registry.themes), host_(host), translator_(translator)
{
    // 항목을 먼저 고쳐야 공급자의 resetItem 뒤 셸이 새 문제 글로 오류 카드를 그려요(연결 차례).
    // 하나가 빠진 것(PluginCatalog::remove)은 changed만 오므로 publish가 그 항목만 빼요(다른 플러그인의 열린 패널은 그대로예요).
    connect(&host_.catalog(), &PluginCatalog::wasReset, this, &AddonUiLink::publishAll);
    connect(&host_, &AddonHost::catalogChanged, this, &AddonUiLink::publish);
    connect(&host_.problems(), &ProblemLog::changed, this, &AddonUiLink::publish);
    panels_ = new AddonPanels(host_, registry_, this);
    // E8: 그 엔진의 QML이 돌기 전에 Addon 객체와 테마를 둬요.
    connect(&host_, &AddonHost::engineCreated, this, [this](QQmlEngine* engine, const QString& name) {
        auto* api = new AddonApi(host_, name, engine);
        QQmlEngine::setObjectOwnership(api, QQmlEngine::CppOwnership);
        engine->setProperty("kgcAddonApi", QVariant::fromValue<QObject*>(api));
        themes_.attachEngine(*engine);
        apis_.insert(engine, api);
    }, Qt::DirectConnection);
    connect(&host_, &AddonHost::engineDestroying, this, [this](QQmlEngine* engine) {
        // §4.12 4: 엔진을 지우거나 붙잡기 직전에 그 Addon을 닫아요(internal은 표면 헤더를 모르므로 이 신호에서 닫아요).
        // 그 사이(명령 큐 멈춤·감시에서 빼기)에는 플러그인 JS가 돌지 않아요.
        if (AddonApi* api = apis_.value(engine)) api->close();
        themes_.detachEngine(*engine);
        apis_.remove(engine);
    }, Qt::DirectConnection);
    // 앱 엔진의 글은 Composition이 이미 다시 셈해요. 여기서는 플러그인 엔진과 항목 글만 맡아요.
    connect(&translator_, &kgc::app::i18n::Translator::languageChanged, this, [this] {
        for (auto it = apis_.cbegin(); it != apis_.cend(); ++it) {
            // retranslate와 languageChanged 모두 플러그인 코드를 돌려요. 감시가 이 플러그인을 먼저 보게 직전에 알려요(§4.7).
            if (Watchdog* watchdog = host_.watchdog()) watchdog->touch(it.value() ? it.value()->id() : host_.pluginOf(it.key()));
            it.key()->retranslate();
            if (it.value()) emit it.value()->languageChanged();
        }
        for (const PluginRecord& record : host_.catalog().records()) publish(record.found.folderName);
    });
}

AddonPanels& AddonUiLink::panels() { return *panels_; }

void AddonUiLink::publish(const QString& name)
{
    if (!host_.pluginsEnabled()) return;
    const PluginRecord* record = host_.catalog().find(name);
    if (!record) {
        // 하나 다시 읽기가 폴더를 찾지 못했어요. 열린 패널은 removed로 셸이 닫아요.
        static_cast<void>(registry_.remove(kIdPrefix + name));
        return;
    }
    kgc::ui::RuntimePanelEntry entry = addonEntry(host_, *record, translator_.language());
    if (!registry_.update(entry)) static_cast<void>(registry_.add(std::move(entry)));
    // 새 항목과 ▲▼는 등록부 차례를 목록 차례(listed)로 맞춰요. 차례가 그대로면 setOrder는 아무것도 하지 않아요.
    QStringList order;
    for (const PluginRecord& listed : host_.catalog().records()) order.append(kIdPrefix + listed.found.folderName);
    registry_.setOrder(order);
}

void AddonUiLink::publishAll()
{
    if (!host_.pluginsEnabled()) return;
    // 남은 id만 빼면 다시 읽기 전에 열려 있던 패널이 빈 몸통으로 남아요: 모두 빼고(removed로 셸이 닫음) 다시 넣어요.
    QStringList present;
    for (int row = 0; row < registry_.rowCount(); ++row) {
        const QString id = registry_.data(registry_.index(row), int(kgc::ui::RuntimePanelRegistry::Role::Id)).toString();
        if (id.startsWith(kIdPrefix)) present.append(id);
    }
    for (const QString& id : present) static_cast<void>(registry_.remove(id));
    QStringList order;
    const QString language = translator_.language();
    for (const PluginRecord& record : host_.catalog().records()) {
        kgc::ui::RuntimePanelEntry entry = addonEntry(host_, record, language);
        order.append(entry.id);
        static_cast<void>(registry_.add(std::move(entry)));
    }
    registry_.setOrder(order);
}
}
