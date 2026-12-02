// [0.7.0 5.4 T8] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/app/errors/ErrorCode.h>
#include <kgc/mission/MissionTypes.h>
#include <kgc/vehicle/firmware/MissionRules.h>
#include <QList>
#include <cstdint>
#include <expected>
namespace kgc::mission {
// MISSION_ITEM_INT에서 target과 mission_type을 뺀 것이에요. x·y는 선 위의 정수(전역 틀이면 도 × 1e7)예요.
struct MissionWire {                            // MISSION_ITEM_INT에서 target과 mission_type을 뺀 것이에요
    std::uint16_t seq = 0, command = 0;
    std::uint8_t frame = 0, current = 0, autocontinue = 1;
    float param1 = 0, param2 = 0, param3 = 0, param4 = 0;
    std::int32_t x = 0, y = 0;
    float z = 0;
};
// 보내기를 막은 오류와 그 줄 번호(1부터)예요.
struct CodecFailure { kgc::app::errors::ErrorCode error; int row = 0; };          // row = 막은 줄 번호
/** 초안의 줄을 기체에 보낼 항목으로 바꿔요(§5.4 E1~E11).
 * 입력: 기체 펌웨어의 규칙 rules와 보낼 것 plan(줄·줄마다의 자리·H)이에요.
 * 출력: seq 0부터의 선 위 항목이에요. 홈이 항목인 펌웨어는 맨 앞에 홈이 들고, 첫 항목만 current 1이에요.
 * 실패: 줄 차례로 처음 걸린 줄의 LockedItem·JumpTarget·NoTakeoffPoint·NoPosition과 그 줄 번호예요.
 */
std::expected<QList<MissionWire>, CodecFailure> encodeMission(const kgc::vehicle::firmware::MissionRules& rules, const MissionPlan& plan);
// 기체에서 받은 목록을 푼 줄과 홈이에요.
struct DecodedMission { QList<MissionEntry> entries; PlanPlace home; };
/** 기체에서 받은 항목을 줄로 풀어요(§5.4 D1~D5).
 * 입력: 기체 펌웨어의 규칙 rules와 seq 차례의 항목 wires예요.
 * 출력: 줄마다 새 id를 단, 기체에서 온 자기 자리 줄과 홈(홈이 항목인 펌웨어의 항목 0)이에요.
 * 실패: 없어요. 홈이 항목이 아니거나 항목이 없으면 홈은 모르는 자리예요.
 */
DecodedMission decodeMission(const kgc::vehicle::firmware::MissionRules& rules, const QList<MissionWire>& wires);
/** 초안과 기체 목록이 같은 미션인지 기체가 저장하는 값으로 견줘요(§5.4 S1~S11).
 * 입력: 규칙 rules, 기체 종류 vehicleClass, 초안 draft, 기체의 줄 vehicle, 보낸 뒤 확인인지 afterUpload예요.
 * 출력: 줄 수와 줄마다의 명령·수·자리가 같으면 참이에요. afterUpload면 되읽어야 하는 줄은 명령과 자리만 견줘요.
 * 실패: 없어요.
 */
bool sameMission(const kgc::vehicle::firmware::MissionRules& rules, kgc::vehicle::firmware::VehicleClass vehicleClass,
                 const MissionPlan& draft, const QList<MissionEntry>& vehicle, bool afterUpload = false);   // afterUpload면 되읽어야 하는 줄은 명령과 자리만 견줘요
/** 보낸 뒤 한 번 되읽어야 하는지 알려요(§5.4 Q1).
 * 입력: 규칙 rules, 기체 종류 vehicleClass, 보낼 줄 entries예요.
 * 출력: 기체에서 온 것이 아닌 줄 가운데 같음 비교용 값이 없는 줄이 있으면 참이에요.
 * 실패: 없어요.
 */
bool needsReadBack(const kgc::vehicle::firmware::MissionRules& rules, kgc::vehicle::firmware::VehicleClass vehicleClass, const QList<MissionEntry>& entries);
}
