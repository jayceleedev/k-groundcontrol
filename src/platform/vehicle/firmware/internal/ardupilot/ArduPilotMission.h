// [0.7.0 6.1-52] specs/features/0.7.0-mission.md
// [0.7.0 3.1 3.5 T3] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/vehicle/firmware/MissionRules.h>
namespace kgc::vehicle::firmware {
class ArduPilotMission final : public MissionRules {
public:
    int planFirmwareType() const override;
    bool homeIsItem() const override;
    bool keepsOldOnFailure() const override;
    UploadCancel uploadCancel() const override;
    bool hasMissionId() const override;
    QList<std::uint32_t> missionModes(VehicleClass vehicleClass) const override;
    QList<std::uint32_t> modesAfterRtlItem(VehicleClass vehicleClass) const override;
    bool launchesOnGround(VehicleClass vehicleClass) const override;
    bool needsTakeoff(VehicleClass vehicleClass) const override;
    std::uint16_t takeoffCommand(VehicleClass vehicleClass) const override;
    bool takeoffNeedsPitch(VehicleClass vehicleClass) const override;
    QList<std::uint16_t> endCommands(VehicleClass vehicleClass) const override;
    EndWithoutItem endWithoutItem(VehicleClass vehicleClass) const override;
    TakeoffPlace takeoffPlace(VehicleClass vehicleClass, std::uint16_t command) const override;
    bool keepsHold(VehicleClass vehicleClass) const override;
    bool isPlace(std::uint16_t command) const override;
    MissionItem wireForm(const MissionItem& item) const override;
    MissionItem receivedForm(const MissionItem& item) const override;
    std::optional<MissionItem> normalised(VehicleClass vehicleClass, const MissionItem& item) const override;
    QList<CommandStep> startSteps(VehicleClass vehicleClass, bool armed, qint64 modeId) const override;
    QList<CommandStep> airSteps(VehicleClass vehicleClass, int row, bool rtlItem) const override;
    QList<CommandStep> continueSteps(VehicleClass vehicleClass, int row, bool rtlItem) const override;
    bool confirmsCurrent() const override;
    bool reportsState(const QString& firmwareVersion) const override;
    MissionOutcome outcome(int missionState, int total, bool homeKnown, bool lastItemDone, const QString& firmwareVersion) const override;
    bool isRejectText(const QString& text) const override;
    bool deniedMeansRejected() const override;
    QString restartParam() const override;
    bool restartBlocksAir(VehicleClass vehicleClass) const override;
    QString landingParam() const override;
    bool landingRequired(VehicleClass vehicleClass, std::optional<double> landingParamValue, bool hasTakeoff) const override;
};
}
