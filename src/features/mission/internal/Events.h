// [0.7.0 5.13] specs/features/0.7.0-mission-code.md
#pragma once
#include <cstdint>
namespace kgc::mission {
inline constexpr auto kCategory = "kgc.mission";
enum class MissionEvent : std::uint16_t {
    UploadStarted = 1, UploadFinished, UploadUnknown, UploadFailed, DownloadStarted, DownloadFinished, DownloadFailed,
    ClearStarted, ClearFinished, ClearFailed, TransferCancelled, AckIgnored, MissionChanged, MissionRejected,
    ActionStarted, ActionFinished, ActionFailed, FileOpened, FileSaved, FileFailed
};
}
