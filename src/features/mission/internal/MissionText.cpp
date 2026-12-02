// [0.7.0 6.2] specs/features/0.7.0-mission-code.md
// [0.7.0 7.1 7.2 7.3] specs/features/0.7.0-mission.md
#include "MissionText.h"
#include <kgc/mission/Errors.h>
#include <kgc/vehicle/command/Errors.h>
#include <QCoreApplication>
namespace kgc::mission {
namespace {
using kgc::vehicle::command::StepError;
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
}
