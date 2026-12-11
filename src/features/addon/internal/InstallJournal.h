// [0.8.0 7.8] specs/features/0.8.0-addon-code.md
#pragma once
#include <kgc/app/errors/Result.h>
#include <QByteArray>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>
#include <expected>
#include <functional>
#include <optional>
namespace kgc::app::scheduler {
class Timeout;
}
namespace kgc::addon {
// 교체의 종류와, journal.json에 남기는 마지막으로 마친 걸음이에요.
enum class JournalOp { Install, Update, Rollback, Remove };
enum class JournalStep { Begin, PreviousTrashed, LiveMoved, NewPlaced, RecordsTrashed };
// journal.json의 내용이에요. staging·source: 설치·업데이트만
struct Journal { JournalOp op = JournalOp::Install; QString id; JournalStep step = JournalStep::Begin;
                 QString staging; QString trash; QJsonObject source; };
enum class JournalRead { Corrupt, Newer };   // Newer: version > 1이거나 모르는 op·step(새 판의 앱이 쓴 것)
std::expected<Journal, JournalRead> parseJournal(const QByteArray& json);
QByteArray writeJournal(const Journal& journal);
// 복구가 디스크에서 본 사실이에요(있으면 참). liveMatches: L의 plugin.json이 journal의 id·새 판
struct SwapFacts { bool live = false; bool staging = false; bool previous = false; bool trashLive = false;
                   bool trashPrevious = false; bool records = false; bool trashRecords = false;
                   bool liveMatches = false; };
enum class SwapMove { StagingToLive, LiveToPrevious, PreviousToLive, LiveToTrash, PreviousToTrash, TrashLiveToLive,
                      TrashPreviousToPrevious, RecordsToTrash };
enum class PreviousRecord { Write, Keep, Remove };   // 업데이트의 기록 쓰기가 previous.json에 하는 일
struct Recovery { QList<SwapMove> moves; bool writeRecords = false; bool forgetOrder = false; bool undone = false;
                  PreviousRecord previous = PreviousRecord::Write; };
Recovery recoveryPlan(const Journal& journal, const SwapFacts& facts);
bool removeTree(const QString& path);   // 링크·정션·바로 가기를 따라가지 않고 지워요; 다 지웠으면 참
enum class Recovered { NoJournal, Finished, Undone, NotDone };   // NotDone: journal.json이 남았거나 읽을 수 없어 치움
// 플러그인 폴더의 교체(설치·업데이트·되돌리기·지우기)를 이름 바꾸기와 교체 기록으로 하고, 끊긴 교체를 마치거나 되돌려요.
class InstallJournal : public QObject {
    Q_OBJECT
public:
    InstallJournal(QString pluginsDir, QString recordsDir, QObject* parent);   // 둘 다 비지 않은 경로(§7.11)
    void run(Journal journal, std::function<void(kgc::app::errors::Result<void> result)> done);
    Recovered recover(Journal* recovered = nullptr);   // journal.json이 있으면 고치고 지워요. 이름 바꾸기는 한 번씩만
    void clean();                     // .staging/ .download/ .trash/ 안을 removeTree로 비워요
    bool pending() const;             // journal.json이 있음
    // 시험만 불러요: run이 step을 쓴 뒤 / run의 이름 바꾸기가 실패한 뒤
    void setTestHooks(std::function<void(JournalStep step)> afterStep, std::function<void(int failedTry)> beforeRetry);
private:
    // run의 한 걸음이에요: 이름 바꾸기(from → to) 또는 journal.json에 step 쓰기.
    struct SwapStep { QString from; QString to; std::optional<JournalStep> step; };
    void planSteps();
    void advance();
    void renameFailed();
    void finishRecords();
    void writeStep(JournalStep step);
    void finishRun(kgc::app::errors::Result<void> result);
    QString pluginsDir_;
    QString recordsDir_;
    std::function<void(JournalStep step)> afterStep_;
    std::function<void(int failedTry)> beforeRetry_;
    bool active_ = false;             // run이 끝나기 전(늦은 재시도 시간이 끝난 run을 다시 돌리지 않게)
    Journal journal_;
    std::function<void(kgc::app::errors::Result<void> result)> done_;
    QList<SwapStep> steps_;
    qsizetype next_ = 0;
    int failedTries_ = 0;
    kgc::app::scheduler::Timeout* retry_ = nullptr;
};
}
