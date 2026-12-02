// [0.7.0 5.9 5.12 T37] specs/features/0.7.0-mission-code.md
// [0.7.0 5.3 5.12] specs/features/0.7.0-mission-code.md
#include "MissionServicePrivate.h"
#include "Constants.h"
#include "Events.h"
#include <kgc/app/log/Log.h>
#include <kgc/app/scheduler/Timeout.h>
#include <kgc/comm/mavlink/Mavlink.h>
#include <kgc/params/Params.h>
#include <kgc/vehicle/command/StepRunner.h>
#include <kgc/vehicle/firmware/FirmwarePlugin.h>
#include <kgc/vehicle/states/VehicleStates.h>
#include <QAbstractItemModel>
#include <cmath>
namespace kgc::mission {
using kgc::vehicle::states::VehicleStates;
void MissionService::Private::connectSignals()
{
    QObject::connect(&vehicle, &kgc::vehicle::registry::Vehicle::messageReceived, &q, [this](const mavlink_message_t& message) {
        receive(message);
    });
    QObject::connect(&states, &VehicleStates::linkChanged, &q, [this] { linkUpdated(); });
    QObject::connect(&states, &VehicleStates::armingChanged, &q, [this] { armingUpdated(); });
    QObject::connect(&states, &VehicleStates::capabilitiesChanged, &q, [this] { kindUpdated(); });
    QObject::connect(&states, &VehicleStates::flightChanged, &q, [this] { kindUpdated(); });
    QObject::connect(&states, &VehicleStates::positionChanged, &q, [this] { positionUpdated(); });
    QObject::connect(&states, &VehicleStates::vehicleMessage, &q, [this](const kgc::vehicle::states::VehicleMessage& message) {
        textArrived(message);
    });
    QObject::connect(vehicle.steps(), &kgc::vehicle::command::StepRunner::busyChanged, &q, &MissionService::readinessChanged);
    QObject::connect(transfer, &MissionTransfer::progressed, &q, [this](int doneWire, int totalWire) { progressed(doneWire, totalWire); });
    QObject::connect(transfer, &MissionTransfer::finished, &q, [this](const TransferResult& result) { transferEnded(result); });
    QObject::connect(reject, &kgc::app::scheduler::Timeout::expired, &q, [this] { rejectRunning = false; });
    QObject::connect(run, &MissionRun::finished, &q,
        [this](MissionAction action, const kgc::app::errors::Result<void>& result, const QString& reason) { runFinished(action, result, reason); });
    QObject::connect(run, &MissionRun::reasonArrived, &q, [this](MissionAction action, const QString& reason) { runReason(action, reason); });
    if (params) {
        // 착륙 요구 값과 공중 시작·이어가기 판정의 재시작 값이 바뀌었을 수 있어요.
        QObject::connect(params, &QAbstractItemModel::dataChanged, &q, [this] { paramsUpdated(); });
        QObject::connect(params, &QAbstractItemModel::modelReset, &q, [this] { paramsUpdated(); });
        QObject::connect(params, &QAbstractItemModel::rowsInserted, &q, [this] { paramsUpdated(); });
    }
}
// 묶음을 다시 채워요. 바뀌었거나 force면 syncChanged와 readinessChanged를 내고 참을 돌려줘요.
bool MissionService::Private::refill(bool force)
{
    MissionSyncBundle next;
    next.state = int(state);
    const bool counted = state == MissionListState::Known
        || (state == MissionListState::Reading && readFrom == MissionListState::Known);
    next.count = counted ? int(list.size()) : -1;
    next = watch.fill(next, homeKnown(), inMissionMode(), states.capabilities().firmwareVersion);
    const bool wasRejected = sync.rejected || !sync.rejectText.isEmpty();
    const bool rejected = next.rejected || !next.rejectText.isEmpty();
    const bool changed = next != sync;
    sync = next;
    if (rejected && !wasRejected) {
        KGC_LOG_WARN(kCategory, MissionEvent::MissionRejected, "Vehicle rejected mission: %1",
                     next.rejectText.isEmpty() ? QStringLiteral("-") : next.rejectText);
    }
    if (!changed && !force) return false;
    emit q.syncChanged();
    emit q.readinessChanged();
    return true;
}
// 까닭이 있고 링크·종류·system_status가 갖춰졌고 전송이 없으면 받기를 시작해요. 시동과 StepRunner는 보지 않아요.
void MissionService::Private::maybeRead()
{
    if (!pendingRead || job || transfer->busy()) return;
    if (!linkOk() || !classKnown || states.arming().systemStatus < MAV_STATE_STANDBY) return;
    const ReadCause cause = *pendingRead;
    pendingRead.reset();
    startRead(cause, true);
}
// §5.3 종류: fly와 같은 판정으로 종류를 알면 들고, 끊겨도 든 종류는 그대로예요. 바뀌면 참이에요.
bool MissionService::Private::updateKind()
{
    const int type = states.capabilities().vehicleType;
    const int vtol = states.flight().vtolState;
    if (vehicle.plugin().vtolStateDecidesClass(type) && vtol < 0) return false;
    const auto found = kgc::vehicle::firmware::vehicleClassOf(type, vtol);
    if (found == kgc::vehicle::firmware::VehicleClass::Unknown || (classKnown && found == vehicleClass)) return false;
    vehicleClass = found;
    classKnown = true;
    emit q.kindChanged();
    return true;
}
void MissionService::Private::receive(const mavlink_message_t& message)
{
    transfer->receive(message);
    if (message.msgid == MAVLINK_MSG_ID_MISSION_CURRENT) {
        mavlink_mission_current_t current;
        mavlink_msg_mission_current_decode(&message, &current);
        const bool knownBefore = listKnown();
        const auto knownCount = state == MissionListState::Known && !job ? std::optional<int>(int(list.size())) : std::nullopt;
        const bool changed = watch.current({current.seq, current.total, current.mission_state, current.mission_id}, knownCount);
        if (changed) {
            KGC_LOG_INFO(kCategory, MissionEvent::MissionChanged, "Vehicle mission changed: total %1, id %2", current.total,
                         current.mission_id);
            pendingRead = ReadCause::Changed;
        }
        refill(knownBefore != listKnown());
        if (changed) maybeRead();
        run->receiveSeq(current.seq);
    } else if (message.msgid == MAVLINK_MSG_ID_MISSION_ITEM_REACHED) {
        mavlink_mission_item_reached_t reached;
        mavlink_msg_mission_item_reached_decode(&message, &reached);
        watch.reached(reached.seq);
        refill();
    }
}
void MissionService::Private::linkUpdated()
{
    const bool now = linkOk();
    if (now != wasLinkOk) {
        wasLinkOk = now;
        // 다시 이어지면 앞 항목 기록(닿은 항목·거부 글)을 잊고 다시 받아요. 끊길 때는 도는 전송이 스스로 시간이 다해요.
        if (now) {
            watch.forget();
            pendingRead = ReadCause::Regained;
            refill();
        }
        emit q.readinessChanged();
    }
    maybeRead();
}
void MissionService::Private::armingUpdated()
{
    const int status = states.arming().systemStatus;
    // system_status가 3 이상이었다가 0~2로 떨어진 뒤 다시 3 이상이면 재부팅한 것이에요.
    if (status >= MAV_STATE_STANDBY) {
        if (statusDropped) {
            watch.forget();
            pendingRead = ReadCause::Reboot;
        }
        statusUp = true;
        statusDropped = false;
    } else if (status >= 0 && statusUp) {
        statusDropped = true;
    }
    if (states.arming().armed && inMissionMode()) watch.ran();
    refill();
    emit q.readinessChanged();
    maybeRead();
}
void MissionService::Private::kindUpdated()
{
    const bool changed = updateKind();
    refill();
    emit q.readinessChanged();
    if (changed) maybeRead();
}
void MissionService::Private::positionUpdated()
{
    const bool now = homeKnown();
    if (now == wasHomeKnown) return;
    wasHomeKnown = now;
    if (now) watch.forget();
    refill();
}
void MissionService::Private::textArrived(const kgc::vehicle::states::VehicleMessage& message)
{
    if (message.severity > kRejectSeverityMax || !rules.isRejectText(message.text)) return;
    const bool uploading = job && transferKind == MissionTransferKind::Upload && lastItemOut;
    watch.vehicleText(message.text, rejectRunning || uploading);
    refill();
}
void MissionService::Private::progressed(int doneWire, int totalWire)
{
    const int home = rules.homeIsItem() ? 1 : 0;
    done = std::max(0, doneWire - home);
    total = std::max(0, totalWire - home);
    // 보내기의 마지막 항목이 처음 나가면 앞 보내기의 거부 글과 닿은 항목을 지우고, 이제부터 온 거부 글은 이 보내기의 것이에요.
    if (transferKind == MissionTransferKind::Upload && !checking && !lastItemOut && doneWire == totalWire) {
        watch.forget();
        lastItemOut = true;
    }
    if (!refill()) emit q.syncChanged();
}
void MissionService::Private::paramsUpdated()
{
    const auto value = paramValue(rules.landingParam());
    if (value != landing) {
        landing = value;
        emit q.landingValueChanged();
    }
    emit q.readinessChanged();
}
std::optional<double> MissionService::Private::paramValue(const QString& name) const
{
    if (name.isEmpty() || !params) return std::nullopt;
    const auto* param = params->find(name);
    if (!param || !std::isfinite(param->value)) return std::nullopt;
    return param->value;
}
}
