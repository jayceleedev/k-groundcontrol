// [0.8.3 F1 F2 F3 F4 F7 F8 7 8] specs/features/0.8.3-addon-search.md
#include "PluginIndex.h"
#include "Constants.h"
#include "Events.h"
#include "GithubClient.h"
#include "GithubUrl.h"
#include "Manifest.h"
#include <kgc/addon/ModuleId.h>
#include <kgc/app/log/Log.h>
#include <QByteArrayView>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QSet>
#include <QStringList>
#include <algorithm>
#include <cmath>
#include <utility>
namespace kgc::addon {
namespace {
// 이 앱이 읽는 plugins.json의 형식 번호예요.
constexpr double kIndexFormat = 1;

// 배열 칸 하나를 읽어요. 다섯 칸 가운데 하나라도 없거나 규칙에 어긋나면 빈 값이에요(F2).
std::optional<IndexEntry> indexEntryOf(const QJsonValue& value)
{
    const QJsonObject object = value.toObject();
    const QString id = object.value(QStringLiteral("id")).toString();
    const QJsonValue name = object.value(QStringLiteral("name"));
    const QJsonValue description = object.value(QStringLiteral("description"));
    const QJsonValue author = object.value(QStringLiteral("author"));
    if (!pluginIdAllowed(id) || !pluginNameAllowed(name) || !pluginDescriptionAllowed(description) || !pluginAuthorAllowed(author))
        return std::nullopt;
    // 글자 그대로 되돌아와야 해요: ".git"이나 주소 꼴을 받으면 보이는 저장소와 설치하는 저장소가 달라질 수 있어요.
    const QString address = object.value(QStringLiteral("repo")).toString();
    const auto repo = parseGithubUrl(address);
    if (!repo || !repo->pastedRef.isEmpty() || repo->owner + u'/' + repo->repo != address) return std::nullopt;
    return IndexEntry{id, repo->owner, repo->repo, name, description, author.toString()};
}

// 글 하나, 또는 언어 → 글 객체의 모든 언어예요.
QStringList everyLanguage(const QJsonValue& text)
{
    if (!text.isObject()) return {text.toString()};
    QStringList texts;
    const QJsonObject object = text.toObject();
    for (const QJsonValue& one : object) texts.append(one.toString());
    return texts;
}

// 검색이 보는 글이에요. 낱말에는 공백이 없어서 줄바꿈으로 이으면 두 칸에 걸쳐 맞는 일이 없어요.
QString indexSearchText(const IndexEntry& entry)
{
    QStringList lines = everyLanguage(entry.name) + everyLanguage(entry.description);
    lines << entry.author << entry.owner + u'/' + entry.repo << entry.id;
    return lines.join(u'\n');
}

// 로그의 까닭 낱말이에요(검색 스펙 §7).
QString indexFailureWord(IndexFailure failure)
{
    switch (failure) {
    case IndexFailure::Network: return QStringLiteral("network");
    case IndexFailure::Limited: return QStringLiteral("limited");
    case IndexFailure::TooLarge: return QStringLiteral("too large");
    case IndexFailure::Newer: return QStringLiteral("newer format");
    case IndexFailure::BadShape: return QStringLiteral("bad format");
    }
    return {};
}
}

std::expected<IndexFile, IndexFailure> parsePluginIndex(const QByteArray& json)
{
    // Qt의 JSON 읽기는 앞의 UTF-8 BOM을 조용히 건너뛰므로 먼저 걸러요(F3).
    if (json.startsWith(QByteArrayView("\xEF\xBB\xBF"))) return std::unexpected(IndexFailure::BadShape);
    // JSON이 아니거나 맨 위가 객체가 아니면 빈 객체라 format이 없는 것으로 걸려요.
    const QJsonObject root = QJsonDocument::fromJson(json).object();
    const QJsonValue format = root.value(QStringLiteral("format"));
    const double number = format.toDouble();
    if (!format.isDouble() || number != std::floor(number) || number < kIndexFormat) return std::unexpected(IndexFailure::BadShape);
    // 더 새 형식은 다른 칸의 꼴도 다를 수 있어 보지 않고 앱 업데이트를 알려요.
    if (number > kIndexFormat) return std::unexpected(IndexFailure::Newer);
    const QJsonValue plugins = root.value(QStringLiteral("plugins"));
    if (!plugins.isArray()) return std::unexpected(IndexFailure::BadShape);
    IndexFile file;
    QSet<QString> ids;
    QSet<QString> repos;
    const QJsonArray array = plugins.toArray();
    for (const QJsonValue& value : array) {
        const auto entry = indexEntryOf(value);
        const QString repo = entry ? (entry->owner + u'/' + entry->repo).toLower() : QString();
        // 겹침은 받아들인 항목하고만 봐요: 빠진 항목이 뒤의 바른 항목을 막지 않게요.
        if (!entry || ids.contains(entry->id) || repos.contains(repo)) {
            ++file.skipped;
            continue;
        }
        ids.insert(entry->id);
        repos.insert(repo);
        file.entries.append(*entry);
    }
    return file;
}

QList<IndexEntry> searchIndex(const QList<IndexEntry>& entries, const QString& query, const QString& language)
{
    // simplified는 유니코드 공백도 빈칸 하나로 모아요(한국어 입력기의 전각 빈칸도 낱말을 나눠요).
    const QStringList words = query.simplified().split(u' ', Qt::SkipEmptyParts);
    struct Match { QString name; QString repo; const IndexEntry* entry; };
    QList<Match> matches;
    for (const IndexEntry& entry : entries) {
        const QString text = indexSearchText(entry);
        const bool all = std::ranges::all_of(words, [&text](const QString& word) { return text.contains(word, Qt::CaseInsensitive); });
        if (all) matches.append({textIn(entry.name, language), entry.owner + u'/' + entry.repo, &entry});
    }
    std::ranges::sort(matches, [](const Match& left, const Match& right) {
        const int order = QString::localeAwareCompare(left.name, right.name);
        return order != 0 ? order < 0 : QString::compare(left.repo, right.repo) < 0;
    });
    QList<IndexEntry> found;
    found.reserve(matches.size());
    for (const Match& match : std::as_const(matches)) found.append(*match.entry);
    return found;
}

PluginIndex::PluginIndex(kgc::app::net::Http& http, const QString& githubHost, QObject* parent)
    : QObject(parent), client_(new GithubClient(http, githubHost, this))
{
}

void PluginIndex::open()
{
    if (!loaded_ && !loading_ && !failure_) refresh();
}

void PluginIndex::refresh()
{
    if (loading_) return;
    loading_ = true;
    failure_.reset();
    limitedUntil_ = {};
    emit changed();
    client_->pluginIndex([this](const GithubReply& reply) { replied(reply); });
}

void PluginIndex::replied(const GithubReply& reply)
{
    loading_ = false;
    if (reply.outcome == GithubOutcome::Limited) {
        limitedUntil_ = reply.limitedUntil;
        fail(IndexFailure::Limited);
    } else if (reply.outcome == GithubOutcome::TooLarge) {
        fail(IndexFailure::TooLarge);
    } else if (reply.outcome != GithubOutcome::Ok) {
        fail(IndexFailure::Network);
    } else if (auto file = parsePluginIndex(reply.body); !file) {
        fail(file.error());
    } else {
        entries_ = std::move(file->entries);
        loaded_ = true;
        KGC_LOG_INFO(kCategory, AddonEvent::PluginIndexLoaded, "Plugin list loaded: %1 entries, %2 skipped", entries_.size(), file->skipped);
    }
    emit changed();
}

void PluginIndex::fail(IndexFailure failure)
{
    failure_ = failure;
    KGC_LOG_WARN(kCategory, AddonEvent::PluginIndexFailed, "Plugin list failed: %1", indexFailureWord(failure));
}

bool PluginIndex::loading() const { return loading_; }
bool PluginIndex::loaded() const { return loaded_; }
const QList<IndexEntry>& PluginIndex::entries() const { return entries_; }
std::optional<IndexFailure> PluginIndex::failure() const { return failure_; }
QDateTime PluginIndex::limitedUntil() const { return limitedUntil_; }
}
