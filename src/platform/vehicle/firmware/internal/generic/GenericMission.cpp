// [0.7.0 3.5–3.9 T3] specs/features/0.7.0-mission-code.md
#include "GenericMission.h"
#include <kgc/comm/mavlink/Mavlink.h>
namespace kgc::vehicle::firmware {
int GenericMission::planFirmwareType() const { return MAV_AUTOPILOT_GENERIC; }
bool GenericMission::hasMissionId() const { return false; }
QList<std::uint32_t> GenericMission::missionModes(VehicleClass) const { return {}; }
QList<std::uint32_t> GenericMission::modesAfterRtlItem(VehicleClass) const { return {}; }
bool GenericMission::launchesOnGround(VehicleClass) const { return false; }
EndWithoutItem GenericMission::endWithoutItem(VehicleClass) const { return EndWithoutItem::Unknown; }
TakeoffPlace GenericMission::takeoffPlace(VehicleClass, std::uint16_t) const { return TakeoffPlace::AtHome; }
std::optional<MissionItem> GenericMission::normalised(VehicleClass, const MissionItem&) const { return std::nullopt; }
QList<CommandStep> GenericMission::startSteps(VehicleClass, bool, qint64) const { return {}; }
QList<CommandStep> GenericMission::airSteps(VehicleClass, int, bool) const { return {}; }
QList<CommandStep> GenericMission::continueSteps(VehicleClass, int, bool) const { return {}; }
bool GenericMission::confirmsCurrent() const { return false; }
bool GenericMission::reportsState(const QString&) const { return false; }
MissionOutcome GenericMission::outcome(int, int, bool, bool, const QString&) const { return MissionOutcome::Unknown; }
bool GenericMission::deniedMeansRejected() const { return false; }
QString GenericMission::landingParam() const { return {}; }
bool GenericMission::landingRequired(VehicleClass, std::optional<double>, bool) const { return false; }
}
