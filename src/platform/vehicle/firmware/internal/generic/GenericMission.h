// [0.7.0 3.1 3.5 T3] specs/features/0.7.0-mission-code.md
#pragma once
#include "px4/Px4Mission.h"
namespace kgc::vehicle::firmware {
// 펌웨어를 모르면 수는 온 그대로 두고 틀만 PX4처럼 맞춰요. 모드·단계·같음 비교용 값은 없고 끝남은 늘 모름이에요. 이륙과 끝 명령·거부 글은 PX4와 같아요.
class GenericMission final : public Px4Mission {
public:
    int planFirmwareType() const override;
    bool hasMissionId() const override;
    QList<std::uint32_t> missionModes(VehicleClass vehicleClass) const override;
    QList<std::uint32_t> modesAfterRtlItem(VehicleClass vehicleClass) const override;
    bool launchesOnGround(VehicleClass vehicleClass) const override;
    EndWithoutItem endWithoutItem(VehicleClass vehicleClass) const override;
    TakeoffPlace takeoffPlace(VehicleClass vehicleClass, std::uint16_t command) const override;
    std::optional<MissionItem> normalised(VehicleClass vehicleClass, const MissionItem& item) const override;
    QList<CommandStep> startSteps(VehicleClass vehicleClass, bool armed, qint64 modeId) const override;
    QList<CommandStep> airSteps(VehicleClass vehicleClass, int row, bool rtlItem) const override;
    QList<CommandStep> continueSteps(VehicleClass vehicleClass, int row, bool rtlItem) const override;
    bool confirmsCurrent() const override;
    bool reportsState(const QString& firmwareVersion) const override;
    MissionOutcome outcome(int missionState, int total, bool homeKnown, bool lastItemDone, const QString& firmwareVersion) const override;
    bool deniedMeansRejected() const override;
    QString landingParam() const override;
    bool landingRequired(VehicleClass vehicleClass, std::optional<double> landingParamValue, bool hasTakeoff) const override;
};
}
