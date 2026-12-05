// [0.8.0 5.4] specs/features/0.8.0-addon-code.md
#pragma once
#include <kgc/vehicle/command/CommandQueue.h>
#include <kgc/vehicle/outbound/OutboundKind.h>
#include <kgc/vehicle/safety/ArmedPolicy.h>
#include <QList>
#include <QString>
#include <QVariantMap>
#include <array>
#include <cstdint>
#include <expected>
namespace kgc::addon {
// 플러그인 명령의 판정이에요: 허용, 거부 표, 고정 방언 밖, 앱이 읽는 스트림의 511, 511 칸 틀림.
enum class CommandVerdict { Allow, Denied, Unknown, IntervalOwned, BadParam };
// 명령이 나가는 큐예요: 플러그인·기체마다의 큐, 또는 기체의 큐(자동조종기로 가는 511·512).
enum class CommandRoute { PluginQueue, AppQueue };
struct CommandRequest {                     // 플러그인의 명령 객체를 검사한 값
    int command = 0;
    bool intForm = false;                   // form "int" = COMMAND_INT
    std::array<float, 7> params{};          // param1~7, COMMAND_INT는 1~4만
    std::uint8_t frame = 0;                 // COMMAND_INT만
    std::int32_t x = 0;                     // COMMAND_INT만
    std::int32_t y = 0;                     // COMMAND_INT만
    float z = 0.0F;                         // COMMAND_INT만
    int targetCompid = 1;
};
std::expected<CommandRequest, QString> parseCommand(const QVariantMap& command);   // 실패 = reason "field <이름>: <말>"
CommandVerdict commandVerdict(const CommandRequest& request, const QList<std::uint32_t>& appReadIds);
QString commandReason(int command, CommandVerdict verdict);                       // Allow는 빈 글
CommandRoute commandRoute(int command, int targetCompid);
kgc::vehicle::outbound::OutboundKind commandKind(int command);
int commandFrameBytes(const CommandRequest& request);                             // 바이트 몫에 세는 길이: 12 + 33(LONG) / 35(INT)
QVariantMap commandStatus(const kgc::vehicle::command::CommandResult& result);    // {status, result, reason}
struct HeadCommand { int command = 0; int targetCompid = 1; };
bool ackMatches(HeadCommand head, int ackCommand, int ackSourceCompid);
struct SendCheck {                          // 보내기 전 PluginCommands가 모은 것
    CommandRequest request;                 // parseCommand의 값
    QList<int> components;                  // ComponentsBundle.compids
    kgc::vehicle::safety::Decision decision = kgc::vehicle::safety::Decision::Allow;   // AddonCommand
    bool runnerBusy = false;                // steps()->busy()
    int waitingOwn = 0;                     // 이 플러그인·기체의 큐에서 끝나지 않은 명령 수
    int waitingApp = 0;                     // 이 기체의 큐에서 끝나지 않은 플러그인 쪽 511·512 수(어느 플러그인이든, 되돌림 포함)
    int streams = 0;                        // 이 플러그인이 이 기체에 바꾼 스트림(대상 0·1, id) 수
    bool streamKnown = false;               // 이 511의 (대상, id)가 이미 그 안에 있음
    bool appModeHeld = false;               // 이 기체의 ModeGate::appModeHeld(5.5-7)
};
QString sendRefusal(const SendCheck& check, const QList<std::uint32_t>& appReadIds);   // 빈 글 = 보냄
}
