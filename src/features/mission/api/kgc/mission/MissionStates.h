// [0.7.0 5.2] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/app/errors/Result.h>
#include <QObject>
#include <QString>
#include <optional>
namespace kgc::mission {
/** 기체 목록을 지금 얼마나 아는지예요(코드 스펙 §5.10).
 * 입력: 없어요(MissionService가 정해요).
 * 출력: Unknown은 모름, Reading은 받는 중, Known은 앎, Writing은 보내기·확인·지우기 중, Mixed는 일부만 저장됐을 수 있음,
 *       Failed는 받기 실패예요.
 * 실패: 없어요.
 */
enum class MissionListState { Unknown, Reading, Known, Writing, Mixed, Failed };
/** 전송 하나가 무엇인지예요.
 * 입력: 없어요.
 * 출력: Upload는 보내기, Download는 받기, Clear는 지우기예요.
 * 실패: 없어요.
 */
enum class MissionTransferKind { Upload, Download, Clear };
/** 상태가 Writing일 때 하는 일이에요(상태 줄 글을 골라요).
 * 입력: 없어요.
 * 출력: None은 Writing이 아님, Sending은 보내는 중, Checking은 보낸 뒤 확인 중, Clearing은 지우는 중,
 *       Cancelling은 보내기 취소의 답을 기다리는 중이에요.
 * 실패: 없어요.
 */
enum class MissionWriteStep { None, Sending, Checking, Clearing, Cancelling };
/** 전송 하나가 어떻게 끝났는지예요.
 * 입력: 없어요.
 * 출력: Done은 성공, Failed는 실패, Cancelled는 취소예요.
 * 실패: 없어요.
 */
enum class TransferEnd { Done, Failed, Cancelled };
/** 전송 하나의 끝이에요(결과 줄과 토스트가 읽어요).
 * 입력: 없어요(MissionService가 채워요).
 * 출력: 전송 종류 kind, 끝 end, 실패일 때의 오류 error, 기체가 거부한 줄 번호 row(0 = 없음),
 *       사용자가 시킨 것이 아닌지 automatic(참이면 토스트·결과 줄 없음)이에요.
 * 실패: Failed가 아니면 error가 비어 있어요.
 */
struct TransferOutcome {
    MissionTransferKind kind = MissionTransferKind::Download;
    TransferEnd end = TransferEnd::Done;
    std::optional<kgc::app::errors::ErrorCode> error;   // Failed일 때만
    int row = 0;                                // 기체가 거부한 줄 번호, 0 = 없음
    bool automatic = false;                     // 사용자가 시킨 것이 아님(토스트·결과 줄 없음)
};
/** 시작 단추를 누르면 할 일이에요.
 * 입력: 없어요(판정표가 정해요).
 * 출력: None은 없음, Start는 땅에서 시작, StartInAir는 공중에서 처음부터, Continue는 이어가기, GoFrom은 여기부터예요.
 * 실패: 없어요.
 */
enum class MissionAction { None, Start, StartInAir, Continue, GoFrom };
/** 시작·여기부터 단추가 흐린 이유예요.
 * 입력: 없어요(판정표가 정해요).
 * 출력: None은 누를 수 있음이고 나머지는 그 이유예요. NoVehicle은 기체가 없을 때 컨트롤러만 써요.
 * 실패: 없어요.
 */
enum class MissionBlock {                       // 단추가 흐린 이유. NoVehicle은 컨트롤러만 쓴다(기체 없음)
    None, NoVehicle, NoLink, ClassUnknown, Busy, NotRead, Empty, OnlyTakeoff, NoTakeoff, Unsent, Rejected, Running, LandedUnknown,
    RestartUnknown, RestartOn, NotInAir, NotNavigation
};
/** 시작 단추의 판정이에요.
 * 입력: 없어요(판정표가 정해요).
 * 출력: 종류에 시작 단계가 없어 숨기는지 hidden, 누르면 할 일 action(흐려도 채워요), 흐린 이유 block, 갈 줄 row예요.
 * 실패: Start는 row가 0이에요.
 */
struct MissionReadiness {
    bool hidden = false;                        // 종류에 시작 단계가 없음
    MissionAction action = MissionAction::None; // 누르면 할 일(흐려도 채움, 글을 정한다)
    MissionBlock block = MissionBlock::None;    // None = 누를 수 있음
    int row = 0;                                // StartInAir·Continue·GoFrom이 갈 줄, Start는 0
/** 두 판정이 같은지 견줘요.
 * 입력: 견줄 판정이에요.
 * 출력: 모든 칸이 같으면 참이에요.
 * 실패: 없어요.
 */
    bool operator==(const MissionReadiness&) const = default;
};
/** 기체 하나의 미션 동기 상태 묶음 MissionSync예요(QML이 그대로 읽어요).
 * 입력: 없어요(MissionService가 채워요).
 * 출력: 목록 상태 state(MissionListState 값), 아는 목록의 줄 수 count(모르면 −1), MISSION_CURRENT의 현재 줄 currentRow(0 = 없음)와
 *       전체 수 total(받기 전 −1, 65535는 0), mission_state 그대로인 missionState, 기체가 거부라고 하는지 rejected,
 *       기체가 미션을 끝냈는지 finished, 거부라고 말한 기체 글 rejectText예요.
 * 실패: 없어요.
 */
struct MissionSyncBundle {                      // 기체 상태 묶음 MissionSync
    Q_GADGET
    Q_PROPERTY(int state MEMBER state)
    Q_PROPERTY(int count MEMBER count)
    Q_PROPERTY(int currentRow MEMBER currentRow)
    Q_PROPERTY(int total MEMBER total)
    Q_PROPERTY(int missionState MEMBER missionState)
    Q_PROPERTY(bool rejected MEMBER rejected)
    Q_PROPERTY(bool finished MEMBER finished)
    Q_PROPERTY(QString rejectText MEMBER rejectText)
public:
    int state = 0;                              // MissionListState 값
    int count = -1;                             // 아는 목록의 줄 수, 모르면 −1
    int currentRow = 0;                         // MISSION_CURRENT.seq의 줄 번호, 0 = 없음
    int total = -1;                             // MISSION_CURRENT.total, 받기 전 −1, 65535는 0
    int missionState = 0;                       // MISSION_CURRENT.mission_state 그대로
    bool rejected = false;                      // mission_state가 거부라고 함(시작을 막음)
    bool finished = false;                      // 기체가 미션을 끝냄
    QString rejectText;                         // 거부라고 말한 기체 글(이것만으로는 보이기만 함)
/** 두 묶음이 같은지 견줘요.
 * 입력: 견줄 묶음이에요.
 * 출력: 모든 칸이 같으면 참이에요.
 * 실패: 없어요.
 */
    bool operator==(const MissionSyncBundle&) const = default;
};
}
Q_DECLARE_METATYPE(kgc::mission::MissionSyncBundle)   // 이름공간 밖
