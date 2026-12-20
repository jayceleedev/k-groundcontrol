// [0.8.3 F1 F2 F3 F4 F7 F8 8] specs/features/0.8.3-addon-search.md
#pragma once
#include <QByteArray>
#include <QDateTime>
#include <QJsonValue>
#include <QList>
#include <QObject>
#include <QString>
#include <expected>
#include <optional>
namespace kgc::app::net { class Http; }
namespace kgc::addon {
class GithubClient;
struct GithubReply;
// 등록된 플러그인 하나예요. repo: 주인 없이 저장소 이름만, name·description: 글 또는 언어 → 글 객체 그대로(textIn으로 읽어요)
struct IndexEntry { QString id; QString owner; QString repo; QJsonValue name; QJsonValue description; QString author; };
// plugins.json을 읽은 값이에요. skipped: 규칙에 어긋나거나 앞의 것과 겹쳐서 뺀 배열 칸의 수
struct IndexFile { QList<IndexEntry> entries; int skipped = 0; };
// 목록을 쓰지 못한 까닭이에요. Network: 네트워크·HTTP 오류, Newer: 이 앱이 모르는 더 새 형식, BadShape: JSON이 아니거나 꼴이 다름
enum class IndexFailure { Network, Limited, TooLarge, Newer, BadShape };
// plugins.json을 읽어요(F1·F2).
// 입력: json — 받은 본문 그대로.
// 출력: 받아들인 항목(파일의 차례)과 뺀 칸의 수.
// 실패: Newer·BadShape만이에요. 항목 하나가 어긋난 것은 실패가 아니라 그 항목만 빠져요.
std::expected<IndexFile, IndexFailure> parsePluginIndex(const QByteArray& json);
// 검색 글의 낱말이 모두 든 항목을 지금 언어의 이름 차례로 골라요(F7·F8).
// 입력: entries — 받은 목록, query — 검색 칸의 글(빈 글이면 모두), language — 이름 차례에 쓸 앱 언어.
// 출력: 맞는 항목. 이름이 같으면 "주인/저장소" 온 글의 차례예요.
// 실패: 없어요(맞는 것이 없으면 빈 목록).
QList<IndexEntry> searchIndex(const QList<IndexEntry>& entries, const QString& query, const QString& language);

// 등록된 플러그인 목록을 GitHub에서 받아 메모리에 쥐어요(디스크에 두지 않아요). AddonHost가 하나 만들어요(GUI 스레드).
class PluginIndex : public QObject {
    Q_OBJECT
public:
    /** 목록 받을 준비를 해요. 요청은 보내지 않아요.
     * 입력: 앱의 http, 시험용 주소 githubHost("" = 진짜 GitHub), 부모 parent(AddonHost)예요.
     * 출력: 아직 받지 않은 빈 목록이에요.
     * 실패: 없어요.
     */
    PluginIndex(kgc::app::net::Http& http, const QString& githubHost, QObject* parent);
    /** 찾기를 열 때 불러요: 이 실행에서 아직 받아 본 적이 없을 때만 받아요(F4).
     * 입력: 없어요.
     * 출력: 받기를 시작하면 refresh와 같아요.
     * 실패: 이미 받았거나 받는 중이거나 앞의 받기가 실패했으면 아무것도 하지 않아요(실패를 그대로 보여요).
     * 흐름:
     * 1. loaded·loading·failure를 보고, 셋 다 아니면 refresh예요.
     */
    void open();
    /** 목록을 새로 받아요(새로 고침·다시 시도).
     * 입력: 없어요.
     * 출력: 시작할 때와 끝날 때 changed예요. 성공하면 entries가 새 목록으로 바뀌고 INFO Plugin list loaded예요.
     * 실패: 받는 중이면 아무것도 하지 않아요. 받기에 실패하면 failure가 생기고 WARN Plugin list failed이며, 앞서 받은 목록은 남아요.
     * 흐름:
     * 1. failure를 비우고 loading → changed.
     * 2. GithubClient::pluginIndex — Http의 기본 시간·재시도로 1 MiB까지 받아요(한도면 GithubClient가 WARN GithubLimited도 남겨요).
     * 3. parsePluginIndex — 본문을 읽어 목록 또는 까닭을 둬요 → changed.
     */
    void refresh();
    bool loading() const;
    bool loaded() const;                          // 이 실행에서 한 번이라도 받아 읽음
    const QList<IndexEntry>& entries() const;     // 마지막으로 성공한 목록(파일의 차례)
    std::optional<IndexFailure> failure() const;  // 마지막 받기의 실패, 받기를 시작하면 비움
    QDateTime limitedUntil() const;               // Limited일 때 풀리는 시각(UTC), 그 밖에는 무효
signals:
    void changed();
private:
    void replied(const GithubReply& reply);
    void fail(IndexFailure failure);
    GithubClient* client_ = nullptr;
    QList<IndexEntry> entries_;
    std::optional<IndexFailure> failure_;
    QDateTime limitedUntil_;
    bool loading_ = false;
    bool loaded_ = false;
};
}
