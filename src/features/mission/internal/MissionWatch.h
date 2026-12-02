// [0.7.0 5.7 T10] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/mission/MissionStates.h>
#include <kgc/vehicle/firmware/MissionRules.h>
#include <QString>
#include <QtGlobal>
#include <optional>
namespace kgc::mission {
// MISSION_CURRENT 하나에서 쓰는 값이에요.
struct CurrentMessage { int seq = 0; int total = 0; int missionState = 0; quint32 missionId = 0; };
/** MISSION_CURRENT·닿은 항목·거부 글을 기억해 미션 동기 묶음의 나머지 칸을 채우는 순수 기억이에요(코드 스펙 §5.7).
 * 입력: 기체가 보낸 현재 항목·전체 수·상태·id, 닿은 항목, 거부 글과 서비스의 사건(보냄·받음·시동 미션·잊기)이에요.
 * 출력: 다시 받을 때인지, 아는 목록과 다른지, 묶음의 total·missionState·currentRow·finished·rejected·rejectText예요.
 * 실패: 없어요. 규칙은 플러그인과 수명이 같아 서비스가 사는 동안만 써요.
 */
class MissionWatch {
public:
    explicit MissionWatch(const kgc::vehicle::firmware::MissionRules& rules);     // rules는 플러그인과 수명이 같아요
    bool current(const CurrentMessage& message, std::optional<int> knownCount);   // 참이면 다시 받을 때예요. 목록이 Known이 아니거나 전송 중이면 knownCount를 비워 넘겨요
    bool differs(int count) const;              // C4의 다름을 봐요. MISSION_CURRENT를 받기 전이면 거짓이에요
    void reached(int seq);                      // MISSION_ITEM_REACHED가 오면 불러요
    void vehicleText(const QString& text, bool afterUpload);                      // 거부 글을 받아요(부르는 쪽이 걸러요). afterUpload는 우리 보내기의 마지막 항목이 나간 뒤부터 받아들여지고 3초까지 참이에요
    void startDenied(const QString& reason);    // 홈을 알 때 시작 명령이 Denied로 끝나면 불러요
    void uploaded(quint32 missionId, bool keepTexts = false);   // 우리 보내기가 받아들여지면 불러요. keepTexts는 끝을 몰라 확인한 보내기일 때 참이에요
    void looked(quint32 missionId);             // 받기가 끝나면 불러요
    void ran();                                 // 시동이 걸린 채 미션 모드일 때 불러요
    void forget(bool keepTexts = false);        // keepTexts면 닿은 항목만 잊어요
    bool uploadedSinceRun() const;
    MissionSyncBundle fill(MissionSyncBundle sync, bool homeKnown, bool inMissionMode, const QString& firmwareVersion) const;
private:
    const kgc::vehicle::firmware::MissionRules& rules_;
    std::optional<CurrentMessage> last_;        // 마지막 MISSION_CURRENT예요(total은 65535를 0으로 바꿔 둬요)
    std::optional<int> reached_;                // 닿은 항목의 seq예요
    int mismatches_ = 0;                        // 잇달아 다른 메시지 수예요
    std::optional<std::pair<int, quint32>> tried_;   // 그 값으로 한 번 받아 본 (total, id)예요
    quint32 knownId_ = 0;                       // 우리가 보냈거나 받은 미션의 id예요
    QString rejectText_;                        // 마지막 거부 글이에요
    QString windowText_;                        // 보낸 뒤 창에 온 거부 글이나 시작 거부의 이유예요
    bool uploadedSinceRun_ = false;
};
}
