// [0.7.0 6.6-4 6.6-8 T13] specs/features/0.7.0-mission.md
// [0.7.0 6.2 T13] specs/features/0.7.0-mission-code.md
// [0.7.0 6.2] specs/features/0.7.0-mission-code.md
// [0.7.0 7.1 7.2 7.3] specs/features/0.7.0-mission.md
#include "MissionText.h"
#include "MissionEdits.h"
#include "MissionRows.h"
#include <kgc/app/units/Units.h>
#include <kgc/comm/mavlink/Mavlink.h>
#include <kgc/mission/Errors.h>
#include <kgc/vehicle/command/Errors.h>
#include <QCoreApplication>
#include <QStringList>
#include <algorithm>
#include <cmath>
#include <limits>
namespace kgc::mission {
namespace {
using kgc::vehicle::command::StepError;
using kgc::vehicle::firmware::EndWithoutItem;
QString missionText(const char* key) { return QCoreApplication::translate("Mission", key); }
// 글 id는 기능 스펙 §7.2예요. 줄을 모를 때 따로 있는 글(w3·er17b·er18b)은 rowKnown으로 골라요.
const char* failureKey(MissionError error, bool rowKnown)
{
    switch (error) {
    case MissionError::NoLink: return QT_TRANSLATE_NOOP("Mission", "기체 연결 없음");
    case MissionError::Gone: return QT_TRANSLATE_NOOP("Mission", "기체 사라짐");
    case MissionError::ClassUnknown: return QT_TRANSLATE_NOOP("Mission", "기체 종류 아직 모름");
    case MissionError::Busy: return QT_TRANSLATE_NOOP("Mission", "다른 전송이나 명령 진행 중");
    case MissionError::InMission: return QT_TRANSLATE_NOOP("Mission", "미션 진행 중");
    case MissionError::PolicyDenied: return QT_TRANSLATE_NOOP("Mission", "현재 이 명령 전송 불가");
    case MissionError::NotReady: return QT_TRANSLATE_NOOP("Mission", "현재 불가");
    case MissionError::LockedItem:
        return rowKnown ? QT_TRANSLATE_NOOP("Mission", "%1번 패턴 항목 보내기 불가") : QT_TRANSLATE_NOOP("Mission", "패턴 항목 보내기 불가");
    case MissionError::NoTakeoffPoint: return QT_TRANSLATE_NOOP("Mission", "이륙 위치 모름");
    case MissionError::NoPosition: return QT_TRANSLATE_NOOP("Mission", "%1번 항목에 위치 또는 고도 없음");
    case MissionError::JumpTarget: return QT_TRANSLATE_NOOP("Mission", "%1번 항목: 점프 대상 없음");
    case MissionError::NoAnswer: return QT_TRANSLATE_NOOP("Mission", "기체 응답 없음");
    case MissionError::Stalled: return QT_TRANSLATE_NOOP("Mission", "기체의 항목 요청 멈춤");
    case MissionError::VehicleDenied: return QT_TRANSLATE_NOOP("Mission", "기체가 다른 지상국과 작업 중");
    case MissionError::NoSpace: return QT_TRANSLATE_NOOP("Mission", "기체 저장 한도 초과");
    case MissionError::Unsupported:
        return rowKnown ? QT_TRANSLATE_NOOP("Mission", "%1번은 기체가 지원하지 않는 항목") : QT_TRANSLATE_NOOP("Mission", "기체가 지원하지 않는 항목 있음");
    case MissionError::BadItem:
        return rowKnown ? QT_TRANSLATE_NOOP("Mission", "기체가 %1번 항목 거부") : QT_TRANSLATE_NOOP("Mission", "기체가 항목 거부");
    case MissionError::VehicleError: return QT_TRANSLATE_NOOP("Mission", "기체 오류");
    case MissionError::VehicleCancelled: return QT_TRANSLATE_NOOP("Mission", "기체가 취소");
    case MissionError::DifferentAfterSend: return QT_TRANSLATE_NOOP("Mission", "기체에 다른 미션이 저장됨");
    case MissionError::SeqNotChanged: return QT_TRANSLATE_NOOP("Mission", "해당 항목으로 전환 안 됨");
    case MissionError::FileOpen: return QT_TRANSLATE_NOOP("Mission", "파일 없음 또는 접근 불가");
    case MissionError::FileNotPlan: return QT_TRANSLATE_NOOP("Mission", "미션 파일이 아님");
    case MissionError::FileVersion: return QT_TRANSLATE_NOOP("Mission", "더 새 버전의 파일");
    case MissionError::FileItem: return QT_TRANSLATE_NOOP("Mission", "%1번 항목 읽기 불가");
    case MissionError::FileJump: return QT_TRANSLATE_NOOP("Mission", "%1번 항목: 점프 대상 없음");
    case MissionError::FileWrite: return QT_TRANSLATE_NOOP("Mission", "폴더 없음, 저장 공간 부족 또는 쓰기 금지");
    }
    return nullptr;
}
QString missionName(MissionError error)
{
    switch (error) {
    case MissionError::NoLink: return QStringLiteral("NoLink");
    case MissionError::Gone: return QStringLiteral("Gone");
    case MissionError::ClassUnknown: return QStringLiteral("ClassUnknown");
    case MissionError::Busy: return QStringLiteral("Busy");
    case MissionError::InMission: return QStringLiteral("InMission");
    case MissionError::PolicyDenied: return QStringLiteral("PolicyDenied");
    case MissionError::NotReady: return QStringLiteral("NotReady");
    case MissionError::LockedItem: return QStringLiteral("LockedItem");
    case MissionError::NoTakeoffPoint: return QStringLiteral("NoTakeoffPoint");
    case MissionError::NoPosition: return QStringLiteral("NoPosition");
    case MissionError::JumpTarget: return QStringLiteral("JumpTarget");
    case MissionError::NoAnswer: return QStringLiteral("NoAnswer");
    case MissionError::Stalled: return QStringLiteral("Stalled");
    case MissionError::VehicleDenied: return QStringLiteral("VehicleDenied");
    case MissionError::NoSpace: return QStringLiteral("NoSpace");
    case MissionError::Unsupported: return QStringLiteral("Unsupported");
    case MissionError::BadItem: return QStringLiteral("BadItem");
    case MissionError::VehicleError: return QStringLiteral("VehicleError");
    case MissionError::VehicleCancelled: return QStringLiteral("VehicleCancelled");
    case MissionError::DifferentAfterSend: return QStringLiteral("DifferentAfterSend");
    case MissionError::SeqNotChanged: return QStringLiteral("SeqNotChanged");
    case MissionError::FileOpen: return QStringLiteral("FileOpen");
    case MissionError::FileNotPlan: return QStringLiteral("FileNotPlan");
    case MissionError::FileVersion: return QStringLiteral("FileVersion");
    case MissionError::FileItem: return QStringLiteral("FileItem");
    case MissionError::FileJump: return QStringLiteral("FileJump");
    case MissionError::FileWrite: return QStringLiteral("FileWrite");
    }
    return {};
}
QString stepName(StepError error)
{
    switch (error) {
    case StepError::NoLink: return QStringLiteral("NoLink");
    case StepError::NoAck: return QStringLiteral("NoAck");
    case StepError::Denied: return QStringLiteral("Denied");
    case StepError::Unsupported: return QStringLiteral("Unsupported");
    case StepError::TemporarilyRejected: return QStringLiteral("TemporarilyRejected");
    case StepError::Failed: return QStringLiteral("Failed");
    case StepError::ModeNotChanged: return QStringLiteral("ModeNotChanged");
    case StepError::ArmNotChanged: return QStringLiteral("ArmNotChanged");
    case StepError::Preempted: return QStringLiteral("Preempted");
    case StepError::Gone: return QStringLiteral("Gone");
    }
    return {};
}
}
QString failureText(kgc::app::errors::ErrorCode error, int row)
{
    if (error.module == kgc::vehicle::command::kModuleId) return kgc::vehicle::command::errorText(error);
    if (error.module != kModuleId) return {};
    const char* key = failureKey(static_cast<MissionError>(error.code), row > 0);
    if (!key) return {};
    const QString text = QCoreApplication::translate("Mission", key);
    // 번호 자리가 없는 글에 arg를 부르면 Qt가 경고하므로 자리가 있을 때만 채워요.
    if (!text.contains(QStringLiteral("%1"))) return text;
    return text.arg(row > 0 ? QString::number(row) : QStringLiteral("?"));
}
QString missionErrorName(kgc::app::errors::ErrorCode error)
{
    if (error.module == kgc::vehicle::command::kModuleId) return stepName(static_cast<StepError>(error.code));
    if (error.module != kModuleId) return {};
    return missionName(static_cast<MissionError>(error.code));
}
QString commandTitle(std::uint16_t command)
{
    switch (command) {
    case MAV_CMD_NAV_TAKEOFF: return missionText(QT_TRANSLATE_NOOP("Mission", "이륙"));
    case MAV_CMD_NAV_VTOL_TAKEOFF: return missionText(QT_TRANSLATE_NOOP("Mission", "VTOL 이륙"));
    case MAV_CMD_NAV_WAYPOINT: return missionText(QT_TRANSLATE_NOOP("Mission", "웨이포인트"));
    case MAV_CMD_NAV_RETURN_TO_LAUNCH: return missionText(QT_TRANSLATE_NOOP("Mission", "RTL"));
    case MAV_CMD_NAV_LAND: return missionText(QT_TRANSLATE_NOOP("Mission", "착륙"));
    case MAV_CMD_NAV_VTOL_LAND: return missionText(QT_TRANSLATE_NOOP("Mission", "VTOL 착륙 지점"));
    default: return missionText(QT_TRANSLATE_NOOP("Mission", "명령 %1")).arg(command);
    }
}
QString endTitle(std::uint16_t command, EndWithoutItem none)
{
    switch (command) {
    case MAV_CMD_NAV_RETURN_TO_LAUNCH: return missionText(QT_TRANSLATE_NOOP("Mission", "RTL"));
    case MAV_CMD_NAV_VTOL_LAND: return missionText(QT_TRANSLATE_NOOP("Mission", "VTOL 착륙 지점"));
    case MAV_CMD_NAV_LAND:
        // 끝 항목 없이도 선회하거나 돌아오는 기체에서 21은 그 점에 내리는 것이라 "착륙 지점"이라 불러요.
        return none == EndWithoutItem::Circle || none == EndWithoutItem::Rtl ? missionText(QT_TRANSLATE_NOOP("Mission", "착륙 지점"))
                                                                              : missionText(QT_TRANSLATE_NOOP("Mission", "착륙"));
    case 0:
        switch (none) {
        case EndWithoutItem::Hover: return missionText(QT_TRANSLATE_NOOP("Mission", "제자리"));
        case EndWithoutItem::Circle: return missionText(QT_TRANSLATE_NOOP("Mission", "선회"));
        case EndWithoutItem::Rtl: return missionText(QT_TRANSLATE_NOOP("Mission", "RTL (홈에서 선회)"));
        case EndWithoutItem::Unknown: return missionText(QT_TRANSLATE_NOOP("Mission", "없음"));
        }
        return {};
    default: return {};
    }
}
QString rowTitle(const MissionEntry& entry, RowKind kind)
{
    switch (kind) {
    case RowKind::Takeoff:
    case RowKind::Other: return commandTitle(entry.item.command);
    case RowKind::Waypoint: return missionText(QT_TRANSLATE_NOOP("Mission", "웨이포인트"));
    case RowKind::End: return missionText(QT_TRANSLATE_NOOP("Mission", "끝나면"));
    case RowKind::Locked: return missionText(QT_TRANSLATE_NOOP("Mission", "패턴 (편집 불가)"));
    }
    return {};
}
QString rowValue(const QList<MissionEntry>& entries, int index, RowKind kind, bool relative)
{
    if (index < 0 || index >= entries.size() || kind == RowKind::End || kind == RowKind::Locked) return {};
    const MissionEntry& entry = entries.at(index);
    const auto& item = entry.item;
    if (altitudeEditable(entry, kind) || (kind == RowKind::Takeoff && relative))
        return std::isfinite(item.param7) ? kgc::app::units::lengthNumber(item.param7) + QStringLiteral(" m") : QStringLiteral("—");
    QList<double> values{item.param1, item.param2, item.param3, item.param4, item.param5, item.param6, item.param7};
    // 점프 줄의 첫 수는 기체 번호가 아니라 대상 줄의 지금 번호라, 줄이 옮겨져도 같은 줄을 가리켜요.
    if (item.command == MAV_CMD_DO_JUMP) {
        const int target = indexOfId(entries, entry.jumpTarget);
        values[0] = target >= 0 ? target + 1 : std::numeric_limits<double>::quiet_NaN();
    }
    while (!values.isEmpty() && (values.last() == 0 || std::isnan(values.last()))) values.removeLast();
    QStringList parts;
    for (const double value : std::as_const(values))
        parts << (std::isnan(value) ? QStringLiteral("—") : QString::number(value, 'g', 10));
    return parts.join(QStringLiteral(", "));
}
bool relativeTakeoff(const kgc::vehicle::firmware::MissionRules& rules, kgc::vehicle::firmware::VehicleClass vehicleClass)
{
    using kgc::vehicle::firmware::VehicleClass;
    return vehicleClass == VehicleClass::Vtol
        && rules.takeoffPlace(vehicleClass, MAV_CMD_NAV_VTOL_TAKEOFF) == kgc::vehicle::firmware::TakeoffPlace::Ignored;
}
QString statsText(const MissionStats& stats)
{
    if (stats.distanceM == 0) return {};
    // 초에는 파일·기체에서 온 대기 시간(param1)이 그대로 더해져 int에 담기지 않을 만큼 클 수 있어요.
    // qRound는 그런 수를 바꾸지 못하므로(디버그 빌드는 멈춰요) 같은 반올림(0.5는 0에서 먼 쪽)을 실수로 해요. NaN이면 1분이에요.
    const double minutes = std::max(1.0, std::round(stats.seconds / 60));
    return missionText(QT_TRANSLATE_NOOP("Mission", "%1 · 약 %2분"))
        .arg(kgc::app::units::distanceText(stats.distanceM))
        .arg(minutes, 0, 'f', 0);
}
QString warningText(const RowWarning& warning, const QString& landingParam)
{
    switch (warning.warning) {
    case MissionWarning::None: return {};
    case MissionWarning::Pattern: return missionText(QT_TRANSLATE_NOOP("Mission", "패턴 항목 보내기 불가"));
    case MissionWarning::JumpTarget: return missionText(QT_TRANSLATE_NOOP("Mission", "%1번 항목: 점프 대상 없음")).arg(warning.row);
    case MissionWarning::WrongKind:
        return missionText(QT_TRANSLATE_NOOP("Mission", "%1번 항목은 다른 기체 종류용. 삭제 또는 교체")).arg(warning.row);
    case MissionWarning::NoTakeoff: return missionText(QT_TRANSLATE_NOOP("Mission", "첫 항목이 이 기체용 이륙이 아님. 지상에서 시작 불가"));
    case MissionWarning::NoLanding:
        return missionText(QT_TRANSLATE_NOOP("Mission", "착륙 항목 없음. 기체가 거부할 수 있음 (%1)")).arg(landingParam);
    }
    return {};
}
QString blockText(MissionBlock block, const QString& restartParam)
{
    switch (block) {
    case MissionBlock::None: return {};
    case MissionBlock::NoVehicle: return missionText(QT_TRANSLATE_NOOP("Mission", "기체 없음"));
    case MissionBlock::NoLink: return missionText(QT_TRANSLATE_NOOP("Mission", "기체 연결 없음"));
    case MissionBlock::ClassUnknown: return missionText(QT_TRANSLATE_NOOP("Mission", "기체 종류 아직 모름"));
    case MissionBlock::Busy: return missionText(QT_TRANSLATE_NOOP("Mission", "다른 명령 진행 중"));
    case MissionBlock::NotRead: return missionText(QT_TRANSLATE_NOOP("Mission", "기체 미션 아직 모름"));
    case MissionBlock::Empty: return missionText(QT_TRANSLATE_NOOP("Mission", "기체에 미션 없음"));
    case MissionBlock::OnlyTakeoff: return missionText(QT_TRANSLATE_NOOP("Mission", "이륙 다음 항목 없음"));
    case MissionBlock::NoTakeoff: return missionText(QT_TRANSLATE_NOOP("Mission", "첫 항목이 이 기체용 이륙이 아님"));
    case MissionBlock::Unsent: return missionText(QT_TRANSLATE_NOOP("Mission", "보내지 않은 변경 있음. 보내기 또는 기체에서 받기"));
    case MissionBlock::Rejected: return missionText(QT_TRANSLATE_NOOP("Mission", "기체가 미션 거부"));
    case MissionBlock::Running: return missionText(QT_TRANSLATE_NOOP("Mission", "미션 진행 중"));
    case MissionBlock::LandedUnknown: return missionText(QT_TRANSLATE_NOOP("Mission", "착륙 상태 모름"));
    case MissionBlock::RestartUnknown: return missionText(QT_TRANSLATE_NOOP("Mission", "%1 값 아직 모름")).arg(restartParam);
    case MissionBlock::RestartOn: return missionText(QT_TRANSLATE_NOOP("Mission", "기체 설정 %1에 따라 이륙부터 다시 시작")).arg(restartParam);
    case MissionBlock::NotInAir: return missionText(QT_TRANSLATE_NOOP("Mission", "비행 중에만 가능"));
    case MissionBlock::NotNavigation: return missionText(QT_TRANSLATE_NOOP("Mission", "비행 지점 아님"));
    }
    return {};
}
QString actionFailure(MissionAction action)
{
    switch (action) {
    case MissionAction::None: return {};
    case MissionAction::Start:
    case MissionAction::StartInAir: return missionText(QT_TRANSLATE_NOOP("Mission", "미션 시작 실패"));
    case MissionAction::Continue: return missionText(QT_TRANSLATE_NOOP("Mission", "미션 이어가기 실패"));
    case MissionAction::GoFrom: return missionText(QT_TRANSLATE_NOOP("Mission", "여기부터 비행 실패"));
    }
    return {};
}
QString missionActionName(MissionAction action)
{
    switch (action) {
    case MissionAction::None: return {};
    case MissionAction::Start: return QStringLiteral("Start");
    case MissionAction::StartInAir: return QStringLiteral("StartInAir");
    case MissionAction::Continue: return QStringLiteral("Continue");
    case MissionAction::GoFrom: return QStringLiteral("GoFrom");
    }
    return {};
}
}
