// [0.8.0 7.2] specs/features/0.8.0-addon.md
// [0.8.0 3.1 5.11] specs/features/0.8.0-addon-code.md
// [0.8.0 3.1] specs/features/0.8.0-addon-code.md
#include <kgc/addon/Errors.h>
#include <QCoreApplication>
namespace kgc::addon {
namespace {
// 번역 원문을 한 표에 모아 lupdate가 문맥 "Addon"으로 찾게 해요.
const char* addonErrorSource(std::uint16_t code)
{
    switch (static_cast<AddonError>(code)) {
    case AddonError::BadManifest: return QT_TRANSLATE_NOOP("Addon", "plugin.json 오류");
    case AddonError::MissingFile: return QT_TRANSLATE_NOOP("Addon", "파일 없음");
    case AddonError::FolderMismatch: return QT_TRANSLATE_NOOP("Addon", "폴더 이름과 id 다름");
    case AddonError::NativeCode: return QT_TRANSLATE_NOOP("Addon", "네이티브 코드");
    case AddonError::Incompatible: return QT_TRANSLATE_NOOP("Addon", "API %1 필요");
    case AddonError::LoadFailed: return QT_TRANSLATE_NOOP("Addon", "불러오기 실패");
    case AddonError::BadRoot: return QT_TRANSLATE_NOOP("Addon", "잘못된 루트 형식");
    case AddonError::Unresponsive: return QT_TRANSLATE_NOOP("Addon", "응답 없음");
    case AddonError::RecordFailed: return QT_TRANSLATE_NOOP("Addon", "플러그인 기록 저장 안 됨");
    case AddonError::Link: return QT_TRANSLATE_NOOP("Addon", "링크 포함");
    case AddonError::WorkerScript: return QT_TRANSLATE_NOOP("Addon", "WorkerScript 사용 불가");
    case AddonError::CommandDenied: return QT_TRANSLATE_NOOP("Addon", "앱이 거부");
    case AddonError::VehicleUnknown: return QT_TRANSLATE_NOOP("Addon", "알 수 없는 기체");
    case AddonError::ComponentUnknown: return QT_TRANSLATE_NOOP("Addon", "알 수 없는 컴포넌트");
    case AddonError::Armed: return QT_TRANSLATE_NOOP("Addon", "시동 중 사용 불가");
    case AddonError::Busy: return QT_TRANSLATE_NOOP("Addon", "작업 중");
    case AddonError::ModeUnknown: return QT_TRANSLATE_NOOP("Addon", "알 수 없는 모드");
    case AddonError::ModeNotChoosable: return QT_TRANSLATE_NOOP("Addon", "착륙 상태에서만 선택 가능한 모드");
    case AddonError::MessageNotAllowed: return QT_TRANSLATE_NOOP("Addon", "허용되지 않는 메시지");
    case AddonError::MessageInvalid: return QT_TRANSLATE_NOOP("Addon", "잘못된 메시지 필드");
    case AddonError::RateLimited: return QT_TRANSLATE_NOOP("Addon", "요청 횟수 초과");
    case AddonError::ParamUnknown: return QT_TRANSLATE_NOOP("Addon", "알 수 없는 파라미터");
    case AddonError::ParamRejected: return QT_TRANSLATE_NOOP("Addon", "파라미터 쓰기 실패");
    case AddonError::CommandUnknown: return QT_TRANSLATE_NOOP("Addon", "알 수 없는 명령");
    case AddonError::BadAddress: return QT_TRANSLATE_NOOP("Addon", "GitHub 저장소 주소가 아님");
    case AddonError::RepoNotFound: return QT_TRANSLATE_NOOP("Addon", "저장소 없음 또는 비공개");
    case AddonError::GithubLimited: return QT_TRANSLATE_NOOP("Addon", "GitHub 요청 한도 도달. %1 이후 재시도");
    case AddonError::DownloadFailed: return QT_TRANSLATE_NOOP("Addon", "받기 실패");
    case AddonError::DownloadTooLarge: return QT_TRANSLATE_NOOP("Addon", "받기 용량 초과");
    case AddonError::ZipUnsafe: return QT_TRANSLATE_NOOP("Addon", "안전하지 않은 zip: %1");
    case AddonError::ZipNoManifest: return QT_TRANSLATE_NOOP("Addon", "zip에 plugin.json 없음");
    case AddonError::ApiOutdated: return QT_TRANSLATE_NOOP("Addon", "앱 업데이트 필요");
    case AddonError::SwapFailed: return QT_TRANSLATE_NOOP("Addon", "작업 실패: 폴더 사용 중");
    case AddonError::IdMismatch: return QT_TRANSLATE_NOOP("Addon", "플러그인 id 불일치");
    case AddonError::NotFromGithub: return QT_TRANSLATE_NOOP("Addon", "GitHub에서 설치한 플러그인이 아님");
    case AddonError::NoPrevious: return QT_TRANSLATE_NOOP("Addon", "이전 버전 없음");
    case AddonError::JobRunning: return QT_TRANSLATE_NOOP("Addon", "다른 플러그인 작업 진행 중");
    case AddonError::AlreadyInstalled: return QT_TRANSLATE_NOOP("Addon", "같은 id의 플러그인이 폴더에 이미 있음: %1");
    case AddonError::PreviousIncompatible: return QT_TRANSLATE_NOOP("Addon", "이전 버전은 이 앱에서 쓸 수 없음");
    case AddonError::PluginsDisabled: return QT_TRANSLATE_NOOP("Addon", "플러그인 없이 시작됨");
    }
    return nullptr;
}
}
QString errorText(kgc::app::errors::ErrorCode error, const QString& detail)
{
    if (error.module != kModuleId) return {};
    const char* source = addonErrorSource(error.code);
    if (!source) return {};
    const QString text = QCoreApplication::translate("Addon", source);
    // 세부가 없으면 %1을 그대로 둬요: 빈 글로 채우면 "API  필요"처럼 뜻이 사라져요.
    if (detail.isEmpty() || !text.contains(QStringLiteral("%1"))) return text;
    return text.arg(detail);
}
}
