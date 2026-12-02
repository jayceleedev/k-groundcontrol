// [0.7.0 5.8 5.9 5.13] specs/features/0.7.0-mission-code.md
// [0.7.0 6.3] specs/features/0.7.0-mission.md
#include "MissionServicePrivate.h"
#include "Events.h"
#include "MissionRows.h"
#include "MissionText.h"
#include <kgc/app/log/Log.h>
#include <kgc/comm/mavlink/Mavlink.h>
#include <kgc/mission/Errors.h>
#include <kgc/vehicle/command/Errors.h>
#include <kgc/vehicle/command/StepRunner.h>
#include <kgc/vehicle/firmware/FirmwarePlugin.h>
#include <kgc/vehicle/states/VehicleStates.h>
namespace kgc::mission {
namespace {
using kgc::vehicle::firmware::VehicleClass;
bool isTakeoffCommand(std::uint16_t command) { return command == MAV_CMD_NAV_TAKEOFF || command == MAV_CMD_NAV_VTOL_TAKEOFF; }
}
// §5.9 ReadinessInput 채우기: 기체 상태·목록·묶음과 든 종류의 규칙이에요.
ReadinessInput MissionService::Private::readinessInput(DraftRelation relation) const
{
    const auto arming = states.arming();
    const qint64 mode = arming.modeId;
    const int count = int(list.size());
    const MissionRows rows = missionRows(list, rules.takeoffCommand(vehicleClass));
    ReadinessInput in;
    in.hasSteps = !rules.startSteps(vehicleClass, false, -1).isEmpty();
    in.classKnown = classKnown;
    in.linkOk = linkOk();
    in.busy = vehicle.steps()->busy();
    in.armed = arming.armed;
    in.landedState = states.flight().landedState;
    in.inMissionMode = inMissionMode();
    in.inRtlItemMode = mode >= 0 && rules.modesAfterRtlItem(vehicleClass).contains(std::uint32_t(mode));
    in.listKnown = listKnown();
    in.listStateKnown = state == MissionListState::Known;
    in.count = count;
    in.airStartRow = rows.airStartRow;
    in.onlyTakeoff = count > 0 && rows.airStartRow == 0;
    // 고정익은 VTOL 이륙(84)을 건너뛰므로 날지 않는 이륙이에요(§3.5).
    in.startsWithTakeoff = rows.startsWithTakeoff
        && !(vehicleClass == VehicleClass::FixedWing && rows.lo > 0 && list.at(rows.lo - 1).item.command == MAV_CMD_NAV_VTOL_TAKEOFF);
    in.needsTakeoff = rules.needsTakeoff(vehicleClass);
    in.relation = relation;
    in.currentRow = sync.currentRow;
    in.currentSeq = sync.currentRow > 0 ? seqOfRow(rules.homeIsItem(), sync.currentRow) : 0;
    in.total = sync.total;
    in.finished = sync.finished;
    in.rejected = sync.rejected;
    in.uploadedSinceRun = watch.uploadedSinceRun();
    if (sync.currentRow >= 1 && sync.currentRow <= count) {
        const std::uint16_t command = list.at(sync.currentRow - 1).item.command;
        in.currentIsRtl = command == MAV_CMD_NAV_RETURN_TO_LAUNCH;
        in.currentIsTakeoff = isTakeoffCommand(command);
    }
    in.vtol = vehicleClass == VehicleClass::Vtol;
    in.launchesOnGround = rules.launchesOnGround(vehicleClass);
    in.restartBlocks = rules.restartBlocksAir(vehicleClass);
    in.restartValue = paramValue(rules.restartParam());
    return in;
}
// row 뒤의 첫 비행 줄이에요. 없으면 row 자신이에요(확인 범위의 끝).
int MissionService::Private::nextNavigationRow(int row) const
{
    for (int next = row + 1; next <= list.size(); ++next)
        if (kgc::vehicle::firmware::isNavCommand(list.at(next - 1).item.command)) return next;
    return row;
}
kgc::app::errors::Result<void> MissionService::Private::runAction(MissionReadiness readiness)
{
    using kgc::vehicle::safety::Decision;
    if (readiness.hidden || readiness.block != MissionBlock::None || readiness.action == MissionAction::None)
        return std::unexpected(make(MissionError::NotReady));
    if (policy.check(kgc::app::job::OperationKind::MissionStartStop, kgc::vehicle::safety::VehicleScope::One(&vehicle)) == Decision::Deny)
        return std::unexpected(make(MissionError::PolicyDenied));
    const int row = readiness.row;
    const bool rtlRow = row >= 1 && row <= list.size() && list.at(row - 1).item.command == MAV_CMD_NAV_RETURN_TO_LAUNCH;
    QList<kgc::vehicle::firmware::CommandStep> steps;
    switch (readiness.action) {
    case MissionAction::Start: steps = rules.startSteps(vehicleClass, states.arming().armed, states.arming().modeId); break;
    case MissionAction::StartInAir:
    case MissionAction::GoFrom: steps = rules.airSteps(vehicleClass, row, rtlRow); break;
    case MissionAction::Continue: steps = rules.continueSteps(vehicleClass, row, rtlRow); break;
    case MissionAction::None: break;
    }
    if (steps.isEmpty()) return std::unexpected(make(MissionError::NotReady));
    // 떠 있는 자리의 항목은 곧바로 끝나므로 그 줄부터 다음 비행 줄까지의 seq면 그 줄로 간 것이에요.
    std::optional<SeqRange> confirm;
    if (rules.confirmsCurrent() && (readiness.action == MissionAction::StartInAir || readiness.action == MissionAction::GoFrom))
        confirm = SeqRange{seqOfRow(rules.homeIsItem(), row), seqOfRow(rules.homeIsItem(), nextNavigationRow(row))};
    KGC_LOG_INFO(kCategory, MissionEvent::ActionStarted, "Mission action started: %1, sysid %2", missionActionName(readiness.action),
                 vehicle.sysid());
    run->start(readiness.action, std::move(steps), confirm);
    return {};
}
void MissionService::Private::runFinished(MissionAction action, const kgc::app::errors::Result<void>& result, const QString& reason)
{
    deniedRejects = false;
    if (result) {
        KGC_LOG_INFO(kCategory, MissionEvent::ActionFinished, "Mission action finished: %1", missionActionName(action));
        watch.forget();
    } else {
        const QString name = missionActionName(action);
        const QString error = missionErrorName(result.error());
        if (reason.isEmpty())
            KGC_LOG_WARN(kCategory, MissionEvent::ActionFailed, "Mission action failed: %1, %2", name, error);
        else
            KGC_LOG_WARN(kCategory, MissionEvent::ActionFailed, "Mission action failed: %1, %2, vehicle: %3", name, error, reason);
        // 옛 PX4는 거부된 미션을 시작 명령의 DENIED로만 알려요. 탭에 보일 뿐 단추는 살려 둬요(기체가 스스로 다시 검사해요).
        deniedRejects = result.error() == kgc::vehicle::command::make(kgc::vehicle::command::StepError::Denied)
            && (action == MissionAction::Start || action == MissionAction::StartInAir || action == MissionAction::GoFrom)
            && rules.deniedMeansRejected()
            && !rules.reportsState(states.capabilities().firmwareVersion) && homeKnown();
        if (deniedRejects) watch.startDenied(reason);
    }
    refill();
    emit q.actionFinished(action, result, reason);
}
void MissionService::Private::runReason(MissionAction action, const QString& reason)
{
    if (deniedRejects) {
        deniedRejects = false;
        watch.startDenied(reason);
        refill();
    }
    emit q.actionReason(action, reason);
}
MissionReadiness MissionService::readiness(DraftRelation relation) const { return startReadiness(d_->readinessInput(relation)); }
MissionReadiness MissionService::goFromReadiness(int row, DraftRelation relation) const
{
    const bool inList = row >= 1 && row <= d_->list.size();
    const std::uint16_t command = inList ? d_->list.at(row - 1).item.command : 0;
    return rowReadiness(d_->readinessInput(relation), row, inList && kgc::vehicle::firmware::isNavCommand(command), isTakeoffCommand(command));
}
kgc::app::errors::Result<void> MissionService::start(DraftRelation relation) { return d_->runAction(readiness(relation)); }
kgc::app::errors::Result<void> MissionService::goFrom(int row, DraftRelation relation)
{
    return d_->runAction(goFromReadiness(row, relation));
}
}
