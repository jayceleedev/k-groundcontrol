// [0.7.0 5.9] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/app/errors/Result.h>
#include <kgc/mission/MissionStates.h>
#include <kgc/vehicle/firmware/FirmwarePlugin.h>
#include <QList>
#include <QObject>
#include <QString>
#include <cstdint>
#include <optional>
namespace kgc::app::scheduler { class Timeout; }
namespace kgc::vehicle::command { class StepRunner; }
namespace kgc::vehicle::registry { class Vehicle; }
namespace kgc::vehicle::states { class VehicleStates; }
namespace kgc::mission {
// 시작 뒤 MISSION_CURRENT.seq가 이 사이(양 끝 포함)에 들면 기체가 그 줄로 간 것이에요.
struct SeqRange { int from = 0; int to = 0; };   // 이 사이의 MISSION_CURRENT.seq면 그 줄로 간 거예요
/** 시작·이어가기·여기부터 하나를 기체의 단계 실행기로 실행하고, 필요하면 MISSION_CURRENT로 그 줄에 갔는지 확인해요.
 * 입력: 기체(단계 실행기·상태)와 서비스가 넘기는 MISSION_CURRENT.seq예요.
 * 출력: 실행마다 finished를 한 번, 이유 없이 실패한 뒤 1초 안에 기체 글이 오면 reasonArrived를 내요.
 * 실패: 단계의 실패는 StepError, 2초 안에 그 줄로 가지 않으면 SeqNotChanged로 finished에 실어요.
 *       기체가 지워질 때는 아무것도 부르지 않아요(기체의 속이 먼저 사라져요).
 */
class MissionRun : public QObject {             // Vehicle::steps()로 한 번 실행하고, 필요하면 MISSION_CURRENT를 확인해요
    Q_OBJECT
public:
    MissionRun(kgc::vehicle::registry::Vehicle& vehicle, QObject* parent);
    void start(MissionAction action, QList<kgc::vehicle::firmware::CommandStep> steps, std::optional<SeqRange> confirm);
    void receiveSeq(int seq);                   // MISSION_CURRENT가 올 때마다 불러요
signals:
    void finished(kgc::mission::MissionAction action, kgc::app::errors::Result<void> result, const QString& reason);
    void reasonArrived(kgc::mission::MissionAction action, const QString& reason);
private:
    void stepsDone(int run, MissionAction action, const kgc::app::errors::Result<void>& result, const QString& reason);
    void endWait();
    bool inRange(int seq) const;
    kgc::vehicle::states::VehicleStates& states_;
    kgc::vehicle::command::StepRunner& steps_;
    kgc::app::scheduler::Timeout* confirmTimeout_;   // 이름이 missionSeqConfirm인 Timeout이에요
    MissionAction action_ = MissionAction::None;
    std::optional<SeqRange> confirm_;
    QList<std::uint32_t> lastModes_;            // 마지막 단계의 confirmModes예요
    std::optional<int> lastSeq_;                // 마지막으로 받은 seq예요
    int run_ = 0;                               // 지금 실행의 번호예요(앞 실행의 늦은 끝을 가려요)
    bool running_ = false;                      // 단계가 도는 중이면 참이에요
    bool waiting_ = false;                      // 단계가 끝나고 seq를 기다리는 중이면 참이에요
    bool seen_ = false;                         // 실행이 시작된 뒤 범위 안의 seq가 왔으면 참이에요
};
}
