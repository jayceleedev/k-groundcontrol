// [0.7.0 6.3-1 6.3-2 6.3-13] specs/features/0.7.0-mission.md
// [0.7.0 5.8 T11] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/mission/Errors.h>
#include <kgc/mission/MissionStates.h>
#include <kgc/mission/MissionTypes.h>
#include <optional>
namespace kgc::mission {
// 시작·여기부터 단추를 정하는 입력이에요(코드 스펙 §5.8). 서비스가 기체 상태·목록·규칙에서 채우고, 칸끼리 맞지 않는 값이어도 받아요.
struct ReadinessInput {
    bool hasSteps = false;                      // startSteps(종류, false, −1)이 비지 않으면 참이에요
    bool classKnown = false, linkOk = false, busy = false;    // busy는 StepRunner가 바쁜지만 봐요(보내기·지우기 중에는 listKnown이 먼저 거짓이 되어 막히고, 받기 중에는 막지 않아요)
    bool armed = false;
    int landedState = -1;
    bool inMissionMode = false, inRtlItemMode = false;        // 모드가 missionModes / modesAfterRtlItem에 있으면 참이에요
    bool listKnown = false, listStateKnown = false;           // 목록을 견줄 수 있으면(§5.10) / 목록 상태가 Known이면 참이에요
    int count = 0;                              // 기체 목록의 줄 수예요
    int airStartRow = 0;                        // 기체 목록의 A예요(§4). 0 = 없음
    bool onlyTakeoff = false;                   // 줄이 있는데 A가 0이면 참이에요
    bool startsWithTakeoff = false, needsTakeoff = false;     // 기체 목록의 MissionRows / 종류의 규칙에서 와요
    DraftRelation relation = DraftRelation::NoVehicle;
    int currentSeq = 0, currentRow = 0, total = -1;
    bool finished = false, rejected = false, uploadedSinceRun = false;
    bool currentIsRtl = false, currentIsTakeoff = false;      // 현재 줄의 명령이 20 / 22·84면 참이에요
    bool vtol = false, launchesOnGround = false;
    bool restartBlocks = false;                 // restartBlocksAir(종류)의 값이에요
    std::optional<double> restartValue;         // restartParam 파라미터의 값이에요
};
/** 상단바 시작 단추가 할 일과 흐린 이유를 정해요(§5.8 할 일 A1~A8과 R1~R15, 처음 맞는 줄).
 * 입력: 기체·목록·초안 관계·규칙을 담은 in이에요.
 * 출력: 땅이면 Start, 공중이고 A1~A8 가운데 하나면 StartInAir(줄 = 공중 시작 줄), 그 밖의 공중이면 Continue(줄 = 현재 줄),
 *       나머지는 Start이고, 막히면 그 까닭이에요. 흐려도 할 일과 줄은 채워요(단추 글을 정해요).
 * 실패: 종류를 알고 시작 단계가 없으면 hidden만 참이고 나머지는 None·0이에요.
 */
MissionReadiness startReadiness(const ReadinessInput& in);
/** 고른 줄의 "여기부터" 단추를 정해요(§5.8 R1, R2, R4~R8, G1~G4; 미션 진행 중에도 돼요).
 * 입력: 판정 입력 in, 고른 줄 번호 row, 그 줄이 비행 줄인지 navigation, 이륙 줄(22·84)인지 takeoff예요.
 * 출력: 할 일 GoFrom과 그 줄, 막히면 그 까닭(공중이 아니면 NotInAir, 비행 줄이 아니거나 이륙이면 NotNavigation)이에요.
 * 실패: 종류를 알고 시작 단계가 없으면 hidden만 참이고 나머지는 None·0이에요.
 */
MissionReadiness rowReadiness(const ReadinessInput& in, int row, bool navigation, bool takeoff);       // "여기부터" 단추에 써요
// 보내기·받기·지우기를 막을지 정하는 입력이에요. busy는 전송이 돌거나 단계 실행기가 바쁜지, denied는 시동 정책이 거부했는지예요.
struct TransferInput { bool linkOk = false, classKnown = false, busy = false, armed = false, inMissionMode = false, denied = false; };
/** 보내기·지우기를 막는 까닭을 정해요(§5.8 X1~X5, 처음 맞는 것).
 * 입력: 링크·종류·바쁨·시동·미션 모드·정책 거부 in이에요.
 * 출력: 막는 까닭 NoLink·ClassUnknown·Busy·InMission·PolicyDenied 가운데 하나예요.
 * 실패: 막을 까닭이 없으면 빈 값이에요.
 */
std::optional<MissionError> writeBlock(const TransferInput& in);                                       // 보내기와 지우기에 써요
/** 받기를 막는 까닭을 정해요(§5.8 X1~X3, X5; 미션 모드는 막지 않아요).
 * 입력: 링크·종류·바쁨·정책 거부 in이에요.
 * 출력: 막는 까닭 NoLink·ClassUnknown·Busy·PolicyDenied 가운데 하나예요.
 * 실패: 막을 까닭이 없으면 빈 값이에요.
 */
std::optional<MissionError> readBlock(const TransferInput& in);
}
