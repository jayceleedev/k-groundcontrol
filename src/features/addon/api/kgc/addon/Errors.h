// [0.8.0 7.2] specs/features/0.8.0-addon.md
// [0.8.0 3.1 5.11] specs/features/0.8.0-addon-code.md
// [0.8.0 3.1] specs/features/0.8.0-addon-code.md
#pragma once
#include <kgc/addon/ModuleId.h>
#include <QString>
#include <cstdint>
namespace kgc::addon {
/** 플러그인을 쓰지 못하거나 멈춘 까닭과, 플러그인의 보내기를 앱이 거절한 까닭을 나타내요.
 * 입력: 기능 스펙 §7.2의 실패 상황이에요(폴더 읽기, 불러오기, 감시, 기록; 명령·모드·원시 메시지·파라미터 쓰기의 거절;
 *       GitHub 설치·업데이트·되돌리기·지우기의 실패).
 * 출력: 각 상황에 대응하는 AddonError 값이에요. 화면 글은 errorText가 만들어요. 플러그인은 같은 거절을 영어 reason 글로 받아요.
 * 실패: 없어요.
 */
enum class AddonError : std::uint16_t {
    BadManifest = 1, MissingFile, FolderMismatch, NativeCode, Incompatible,
    LoadFailed, BadRoot, Unresponsive, RecordFailed, Link, WorkerScript,
    CommandDenied = 20, VehicleUnknown, ComponentUnknown, Armed, Busy, ModeUnknown,
    ModeNotChoosable, MessageNotAllowed, MessageInvalid, RateLimited, ParamUnknown, ParamRejected, CommandUnknown,
    BadAddress = 40, RepoNotFound, GithubLimited, DownloadFailed, DownloadTooLarge, ZipUnsafe, ZipNoManifest,
    ApiOutdated, SwapFailed, IdMismatch, NotFromGithub, NoPrevious, JobRunning, AlreadyInstalled,
    PreviousIncompatible, PluginsDisabled
};
/** 플러그인 오류를 공통 코드로 바꿔요.
 * 입력: 바꿀 AddonError인 error예요.
 * 출력: addon 모듈 번호(116)와 오류 번호를 담은 ErrorCode예요.
 * 실패: 없어요.
 */
inline kgc::app::errors::ErrorCode make(AddonError error) { return {kModuleId, static_cast<std::uint16_t>(error)}; }
/** 플러그인 오류를 번역 문맥 "Addon"의 화면 글로 바꿔요.
 * 입력: 공통 오류 코드 error와, 글의 %1을 채울 detail이에요(예: Incompatible의 필요한 API).
 * 출력: 지금 언어의 글이에요. 글에 %1이 있고 detail이 비지 않았으면 detail로 한 번 채우고, 아니면 글 그대로예요.
 * 실패: 다른 모듈의 코드와 모르는 번호는 빈 글이에요.
 */
QString errorText(kgc::app::errors::ErrorCode error, const QString& detail = {});
}
