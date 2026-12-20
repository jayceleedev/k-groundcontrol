// [0.8.3 F4 F5 F6 F7 F8 F9 F10 F12 8] specs/features/0.8.3-addon-search.md
#include "AddonSearchController.h"
#include "AddonHost.h"
#include "Manifest.h"
#include "PluginCatalog.h"
#include "PluginIndex.h"
#include <kgc/addon/Errors.h>
#include <kgc/app/i18n/Translator.h>
#include <kgc/ui/EngineGuard.h>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QUrl>
#include <QVariantMap>
#include <utility>
namespace kgc::addon {
AddonSearchController::AddonSearchController(AddonHost& host, kgc::app::i18n::Translator& translator, QObject* parent)
    : QObject(parent), host_(host), index_(host.index()), translator_(translator)
{
    Q_ASSERT(!instance_);
    instance_ = this;
    connect(&index_, &PluginIndex::changed, this, [this] {
        rebuildResults();
        emit stateChanged();
    });
    // "설치됨"은 설치된 목록이 정해요: 설치·지우기·손으로 넣고 다시 읽기를 모두 따라가요(F9).
    connect(&host_, &AddonHost::catalogChanged, this, &AddonSearchController::rebuildResults);
    connect(&host_.catalog(), &PluginCatalog::wasReset, this, &AddonSearchController::rebuildResults);
    // 이름·설명·차례와 실패 까닭은 지금 언어로 만들어요: 열린 화면도 언어를 바꾸면 곧바로 바뀌어요.
    connect(&translator_, &kgc::app::i18n::Translator::languageChanged, this, [this] {
        rebuildResults();
        emit stateChanged();
    });
}

AddonSearchController* AddonSearchController::create(QQmlEngine* engine, QJSEngine*)
{
    return kgc::ui::appEngineOnly(engine, instance_.data());
}

QString AddonSearchController::query() const { return query_; }

void AddonSearchController::setQuery(const QString& query)
{
    if (query == query_) return;
    query_ = query;
    emit queryChanged();
    rebuildResults();
}

QVariantList AddonSearchController::results() const { return results_; }
bool AddonSearchController::loading() const { return index_.loading(); }
bool AddonSearchController::loaded() const { return index_.loaded(); }
bool AddonSearchController::empty() const { return index_.loaded() && index_.entries().isEmpty(); }
bool AddonSearchController::failed() const { return index_.failure().has_value(); }

QString AddonSearchController::failureReason() const
{
    const auto failure = index_.failure();
    if (!failure) return {};
    switch (*failure) {
    case IndexFailure::Limited:
        return errorText(make(AddonError::GithubLimited), index_.limitedUntil().toLocalTime().toString(QStringLiteral("HH:mm")));
    case IndexFailure::TooLarge: return errorText(make(AddonError::DownloadTooLarge));
    case IndexFailure::Newer: return errorText(make(AddonError::ApiOutdated));
    case IndexFailure::BadShape: return QCoreApplication::translate("Addon", QT_TRANSLATE_NOOP("Addon", "목록 형식 오류"));
    case IndexFailure::Network: break;
    }
    return {};
}

void AddonSearchController::open() { index_.open(); }

void AddonSearchController::refresh() { index_.refresh(); }

void AddonSearchController::openRepository(const QString& repo)
{
    QDesktopServices::openUrl(QUrl(QStringLiteral("https://github.com/") + repo));
}

void AddonSearchController::rebuildResults()
{
    const QString language = translator_.language();
    QVariantList rows;
    for (const IndexEntry& entry : searchIndex(index_.entries(), query_, language)) {
        rows.append(QVariantMap{{QStringLiteral("id"), entry.id},
                                {QStringLiteral("repo"), entry.owner + u'/' + entry.repo},
                                {QStringLiteral("name"), textIn(entry.name, language)},
                                {QStringLiteral("description"), textIn(entry.description, language)},
                                {QStringLiteral("author"), entry.author},
                                {QStringLiteral("installed"), host_.catalog().find(entry.id) != nullptr}});
    }
    // 설치 작업은 목록을 여러 번 바꿔요. 줄이 같으면 화면을 다시 만들지 않아요(초점·스크롤이 남아요).
    if (rows == results_) return;
    results_ = std::move(rows);
    emit resultsChanged();
}
}
