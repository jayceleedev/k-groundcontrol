// [0.7.0 5.7 T10] specs/features/0.7.0-mission-code.md
#include "MissionWatch.h"
#include "Constants.h"
#include "MissionRows.h"
#include <limits>
namespace kgc::mission {
using kgc::vehicle::firmware::MissionOutcome;
MissionWatch::MissionWatch(const kgc::vehicle::firmware::MissionRules& rules) : rules_(rules) {}
bool MissionWatch::current(const CurrentMessage& message, std::optional<int> knownCount)
{
    if (last_ && last_->seq != message.seq) reached_.reset();
    CurrentMessage kept = message;
    // 65535는 "미션 없음"이라 0으로 둬요.
    if (kept.total == std::numeric_limits<std::uint16_t>::max()) kept.total = 0;
    last_ = kept;
    // 보내는 동안 ArduPilot의 total은 모든 값을 지나서, 견줄 목록이 없으면 셈만 지워요.
    if (!knownCount) {
        mismatches_ = 0;
        return false;
    }
    if (!differs(*knownCount)) {
        mismatches_ = 0;
        tried_.reset();
        return false;
    }
    if (++mismatches_ < kMismatchCount) return false;
    const std::pair<int, quint32> now{kept.total, rules_.hasMissionId() ? kept.missionId : 0};
    // 그 값으로 이미 받아 봤으면 되풀이하지 않아요(그 칸이 없는 펌웨어의 맞지 않는 total).
    if (tried_ == now) return false;
    mismatches_ = 0;
    tried_ = now;
    return true;
}
bool MissionWatch::differs(int count) const
{
    if (!last_) return false;
    return last_->total != count || (rules_.hasMissionId() && last_->missionId != knownId_);
}
void MissionWatch::reached(int seq) { reached_ = seq; }
void MissionWatch::vehicleText(const QString& text, bool afterUpload)
{
    rejectText_ = text;
    if (afterUpload) windowText_ = text;
}
void MissionWatch::startDenied(const QString& reason) { windowText_ = reason; }
void MissionWatch::uploaded(quint32 missionId, bool keepTexts)
{
    forget(keepTexts);
    uploadedSinceRun_ = true;
    knownId_ = missionId;
}
void MissionWatch::looked(quint32 missionId) { knownId_ = missionId; }
void MissionWatch::ran() { uploadedSinceRun_ = false; }
void MissionWatch::forget(bool keepTexts)
{
    reached_.reset();
    if (keepTexts) return;
    rejectText_.clear();
    windowText_.clear();
}
bool MissionWatch::uploadedSinceRun() const { return uploadedSinceRun_; }
MissionSyncBundle MissionWatch::fill(MissionSyncBundle sync, bool homeKnown, bool inMissionMode, const QString& firmwareVersion) const
{
    sync.total = last_ ? last_->total : -1;
    sync.missionState = last_ ? last_->missionState : 0;
    sync.currentRow = last_ ? rowOfSeq(rules_.homeIsItem(), last_->seq, last_->total) : 0;
    sync.finished = false;
    sync.rejected = false;
    if (last_) {
        const int lastSeq = last_->total - 1;
        // PX4 1.16까지는 ITEM_REACHED를 되풀이하고 미션 모드에 다시 들어갈 때 seq가 바뀌어, 모드 밖에서만 끝으로 봐요.
        const bool lastItemDone = reached_ == lastSeq && last_->seq == lastSeq && !inMissionMode;
        const auto outcome = rules_.outcome(last_->missionState, last_->total, homeKnown, lastItemDone, firmwareVersion);
        sync.finished = outcome == MissionOutcome::Finished;
        sync.rejected = outcome == MissionOutcome::Rejected;
    }
    if (sync.rejected) sync.rejectText = rejectText_;
    else if (!rules_.reportsState(firmwareVersion)) sync.rejectText = windowText_;
    else sync.rejectText.clear();
    return sync;
}
}
