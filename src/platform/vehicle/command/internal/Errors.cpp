// [0.7.0 2.3 T1] specs/features/0.7.0-mission-code.md
#include <kgc/vehicle/command/Errors.h>
#include <QCoreApplication>
namespace kgc::vehicle::command {
QString errorText(kgc::app::errors::ErrorCode error)
{
    if (error.module != kModuleId) return {};
    const char* key = nullptr;
    switch (static_cast<StepError>(error.code)) {
    case StepError::NoLink: key = QT_TRANSLATE_NOOP("Command", "기체 연결 없음"); break;
    case StepError::NoAck: key = QT_TRANSLATE_NOOP("Command", "기체 응답 없음"); break;
    case StepError::Denied: key = QT_TRANSLATE_NOOP("Command", "기체가 거부"); break;
    case StepError::Unsupported: key = QT_TRANSLATE_NOOP("Command", "기체가 지원하지 않는 명령"); break;
    case StepError::TemporarilyRejected: key = QT_TRANSLATE_NOOP("Command", "기체가 현재 수락 불가"); break;
    case StepError::Failed: key = QT_TRANSLATE_NOOP("Command", "기체에서 실행 안 됨"); break;
    case StepError::ModeNotChanged: key = QT_TRANSLATE_NOOP("Command", "기체 모드 변경 안 됨"); break;
    case StepError::ArmNotChanged: key = QT_TRANSLATE_NOOP("Command", "기체 시동 상태 변경 안 됨"); break;
    case StepError::Preempted: key = QT_TRANSLATE_NOOP("Command", "시동 끄기 또는 비상 정지로 중단"); break;
    case StepError::Gone: key = QT_TRANSLATE_NOOP("Command", "기체 사라짐"); break;
    }
    return key ? QCoreApplication::translate("Command", key) : QString{};
}
}
