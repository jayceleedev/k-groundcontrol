// [0.8.3 7] specs/features/0.8.3-addon-search.md
// [0.8.0 7.4] specs/features/0.8.0-addon.md
// [0.8.0 7.4] specs/features/0.8.0-addon.md
// [0.8.0 3.1] specs/features/0.8.0-addon-code.md
#pragma once
#include <cstdint>
namespace kgc::addon {
inline constexpr auto kCategory = "kgc.addon";
enum class AddonEvent : std::uint16_t {
    PluginsScanned = 1, PluginStarted, PluginStopped, PluginProblem, PluginConsole, PluginUnresponsive, StallUnattributed,
    PluginRequest, PluginRequestRefused, PluginsReloaded, PluginsDisabled, OrderChanged, RecordFailed,
    PluginWindowRefused = 60, PluginWorkerRefused, PluginEngineLeaked, FileOpenRefused, ProblemsSuppressed,
    QtMessagesSuppressed, GuiBusy, PluginUninterruptible, PluginIconRefused, AppIdentityRestored, PluginFontRemoved,
    // 수는 기능 스펙 §7.4의 차례예요(20~29).
    PluginCommand = 20, PluginCommandRefused, PluginCommandFinished, PluginMode, PluginSend, PluginSendRefused, PluginParamWritten,
    PluginParamRefused, PluginNotified = 28, PluginStreamRestored = 29,
    // 수는 기능 스펙 §7.4의 차례예요(40~47).
    InstallStarted = 40, Installed, InstallFailed, UpdateChecked, RolledBack, Removed, JournalRecovered, GithubLimited,
    // 수는 검색 스펙 §7의 것이에요.
    PluginIndexLoaded = 48, PluginIndexFailed = 49
};
}
