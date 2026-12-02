// [0.7.0 4.2 T4 T5 T6 T7] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/vehicle/firmware/FirmwarePlugin.h>
#include <kgc/vehicle/firmware/MissionItem.h>
#include <QJsonObject>
#include <QList>
#include <QString>
#include <cstdint>
#include <limits>
namespace kgc::mission {
inline constexpr int kNoRow = 0;        // 고른 것 없음(줄 id는 1부터)
inline constexpr int kTopRow = -1;      // 가상 줄 "이륙 없음"
inline constexpr int kBottomRow = -2;   // 가상 줄 "끝나면"
inline constexpr int kHomeRow = -3;     // 편집기가 그리고 끄는 H
/** 줄의 종류예요. 목록에서 그때그때 셈하고 어디에도 저장하지 않아요.
 * 입력: 없어요(missionRows가 정해요).
 * 출력: Takeoff는 맨 위 이륙, Waypoint는 고칠 수 있는 웨이포인트, End는 맨 아래 RTL·착륙, Other는 읽기 전용, Locked는 패턴이에요.
 * 실패: 없어요.
 */
enum class RowKind { Takeoff, Waypoint, End, Other, Locked };
/** 파일 없는 초안의 이름을 정하는 출처예요.
 * 입력: 없어요(편집기가 정해요).
 * 출력: New는 새로 만든 것, Vehicle은 기체에서 받은 것이에요.
 * 실패: 없어요.
 */
enum class MissionOrigin { New, Vehicle };
/** 초안과 활성 기체 목록의 관계예요.
 * 입력: 없어요(편집기가 정해요).
 * 출력: NoVehicle은 기체 없음, Unknown은 기체 목록을 모름, Same은 같음, Differs는 다름이에요.
 * 실패: 없어요.
 */
enum class DraftRelation { NoVehicle, Unknown, Same, Differs };
/** 미션 줄 하나예요. 기체에 보내는 항목 하나와 같고 홈은 들지 않아요.
 * 입력: 편집·파일·기체 목록이 만들고, id는 nextMissionId가 줘요.
 * 출력: 목록이 사는 동안 바뀌지 않는 id, 항목 item, 177이 가리키는 줄의 id jumpTarget(0 = 없음), 자기 자리인지 ownPlace(거짓 = 자동 자리),
 *       기체에서 온 그대로인지 fromVehicle, .plan의 ComplexItem인지 locked, .plan에서 온 객체 json이에요.
 * 실패: locked 줄의 item은 기본값(명령 0)이라 비행 줄·자리·경로 어디에도 들지 않아요.
 */
struct MissionEntry {
    int id = 0;
    kgc::vehicle::firmware::MissionItem item;
    int jumpTarget = 0;                 // 177만: 가리키는 줄의 id, 0 = 없음
    bool ownPlace = true;               // 거짓 = 자동 자리(이륙, 멀티콥터 착륙, H를 몰랐던 착륙)
    bool fromVehicle = false;           // 기체에서 온 그대로인 줄(보낸 뒤 다시 읽지 않음)
    bool locked = false;                // .plan의 ComplexItem
    QJsonObject json;                   // .plan에서 온 객체, 비었으면 없음
};
/** 해수면 고도가 붙은 점이에요(H, 기체 위치, 첫 점).
 * 입력: 위도 latDeg·경도 lonDeg(도)와 해수면 고도 altAmslM(m)이에요.
 * 출력: 계획 홈과 자동 자리의 기준점이에요.
 * 실패: 모르는 칸은 NaN이에요.
 */
struct PlanPlace {
    double latDeg = std::numeric_limits<double>::quiet_NaN();
    double lonDeg = std::numeric_limits<double>::quiet_NaN();
    double altAmslM = std::numeric_limits<double>::quiet_NaN();
/** 아는 자리인지 알려요.
 * 입력: 없어요.
 * 출력: 위도·경도가 유한하고 (0, 0)이 아니면 참이에요. 고도는 보지 않아요.
 * 실패: 없어요.
 */
    bool known() const;
};
/** 줄을 짜는 기준(펌웨어 × 기체 종류)이에요.
 * 입력: HEARTBEAT autopilot 값 autopilot과 기체 종류 vehicleClass예요.
 * 출력: 쓸 미션 규칙과 이륙·끝 명령을 고르는 값이에요.
 * 실패: 모르는 종류는 Unknown이에요.
 */
struct MissionKind {
    std::uint8_t autopilot = 0;         // HEARTBEAT autopilot 값(3 ArduPilot, 12 PX4, 그 밖 범용)
    kgc::vehicle::firmware::VehicleClass vehicleClass = kgc::vehicle::firmware::VehicleClass::Unknown;
    bool operator==(const MissionKind&) const = default;
};
/** 초안이 어느 목록인지예요. 같은 문서 안의 되돌리기는 이것을 그대로 둬요.
 * 입력: 새 미션·열기·기체에서 받기·따라가기 때 편집기가 새로 만들어요.
 * 출력: 문서 번호 id, 출처 origin, 파일 filePath와 그 뿌리 객체 planRoot, 마지막으로 저장했거나 만든 때의 줄 savedEntries·홈 savedHome·종류 savedKind예요.
 * 실패: filePath가 비었으면 저장하거나 연 적이 없어요.
 */
struct MissionDocument {
    int id = 0;                         // 새 미션·열기·기체에서 받기·따라가기 때 nextMissionId()
    MissionOrigin origin = MissionOrigin::New;
    QString filePath;                   // 비었으면 저장하거나 연 적 없음
    QJsonObject planRoot;               // 연 파일의 뿌리 객체
    QList<MissionEntry> savedEntries;   // 만든 때·연 때·받은 때·마지막 저장 때의 줄
    PlanPlace savedHome;                // 그때의 plannedHome
    MissionKind savedKind;              // 그때의 초안의 kind(기체가 떠나면 그 기체의 것)
};
/** 되돌리기 한 단계가 되살리는 전부예요.
 * 입력: 편집기가 바꾸기 전의 값을 넣어요.
 * 출력: 줄 entries, 계획 홈 plannedHome, 기체가 종류를 주지 않을 때 쓰는 종류 kind, 어느 목록인지 document예요.
 * 실패: 없어요.
 */
struct MissionDraft {
    QList<MissionEntry> entries;
    PlanPlace plannedHome;
    MissionKind kind;                   // 기체가 종류를 주지 않을 때 쓰는 종류
    MissionDocument document;
};
/** 목록에서 셈한 줄 종류와 자리 범위예요(missionRows의 결과).
 * 입력: 없어요.
 * 출력: 줄마다의 종류 kinds, 새 점을 넣을 수 있는 자리 lo~hi, 가상 줄이 보이는지 virtualTop·virtualBottom, 첫 비행 줄이 이륙인지 startsWithTakeoff,
 *       공중 시작 줄 airStartRow(1부터), 21·85 줄이 있는지 hasLanding이에요.
 * 실패: 공중 시작 줄이 없으면 airStartRow가 0이에요.
 */
struct MissionRows {
    QList<RowKind> kinds;               // 줄마다 하나
    int lo = 0, hi = 0;                 // 새 점을 넣을 수 있는 자리의 범위
    bool virtualTop = false, virtualBottom = false;
    bool startsWithTakeoff = false;     // 첫 비행 줄이 22·84
    int airStartRow = 0;                // 공중 시작 줄 A(1부터), 0 = 없음
    bool hasLanding = false;            // 21·85 줄이 있음
};
/** 줄을 그릴 자리예요. 자동 자리면 보낼 자리이기도 해요.
 * 입력: 없어요(rowPlaces가 만들어요).
 * 출력: 지도에 자리가 있는지 known, 위도 latDeg·경도 lonDeg(도), 홈 위 높이 heightM(m), 경로 선에 드는지 onPath,
 *       끌 수 있는지 draggable, 자동 자리인지 automatic이에요.
 * 실패: 자리를 모르면 known이 거짓이고 위도·경도·높이가 NaN이에요.
 */
struct RowPlace {
    bool known = false;                 // 지도에 자리가 있음
    double latDeg = std::numeric_limits<double>::quiet_NaN();
    double lonDeg = std::numeric_limits<double>::quiet_NaN();
    double heightM = std::numeric_limits<double>::quiet_NaN();   // 홈 위 높이(그리기용)
    bool onPath = false;                // 경로 선에 듦
    bool draggable = false;
    bool automatic = false;             // 자동 자리
};
/** 보내고 견주는 것이에요(편집기가 만들어요).
 * 입력: 없어요.
 * 출력: 줄 entries, 줄마다의 자리 places, H인 home(ArduPilot 항목 0)이에요.
 * 실패: H를 모르면 home이 모르는 자리예요.
 */
struct MissionPlan {
    QList<MissionEntry> entries;
    QList<RowPlace> places;             // 줄마다 하나
    PlanPlace home;                     // H(ArduPilot 항목 0)
};
/** 보낸 뒤 다시 읽은 줄 하나예요.
 * 입력: 서비스가 보낸 줄과 되읽은 줄을 짝지어 만들어요.
 * 출력: 줄의 id, 보낸 항목 sent, 기체가 저장한 항목 stored예요.
 * 실패: 없어요.
 */
struct MissionReadBack { int id = 0; kgc::vehicle::firmware::MissionItem sent, stored; };
/** 경로의 거리와 시간이에요.
 * 입력: 없어요(missionStats가 만들어요).
 * 출력: 수평 거리 distanceM(m)과 걸리는 시간 seconds(초)예요.
 * 실패: 경로가 없으면 0이에요.
 */
struct MissionStats { double distanceM = 0; double seconds = 0; };
/** 탭의 경고 한 줄이 무엇인지예요. 먼저 맞는 것 하나예요.
 * 입력: 없어요(rowWarning이 정해요).
 * 출력: None은 없음, Pattern은 패턴 줄, JumpTarget은 점프 대상 없음, WrongKind는 종류가 다른 줄, NoTakeoff는 이륙으로 시작하지 않음, NoLanding은 착륙 없음이에요.
 * 실패: 없어요.
 */
enum class MissionWarning { None, Pattern, JumpTarget, WrongKind, NoTakeoff, NoLanding };
/** 탭의 경고와 그 경고가 가리키는 줄이에요.
 * 입력: 없어요(rowWarning이 만들어요).
 * 출력: 경고 warning과 줄 번호 row(1부터)예요.
 * 실패: 줄을 가리키지 않는 경고는 row가 0이에요.
 */
struct RowWarning { MissionWarning warning = MissionWarning::None; int row = 0; bool operator==(const RowWarning&) const = default; };
}
