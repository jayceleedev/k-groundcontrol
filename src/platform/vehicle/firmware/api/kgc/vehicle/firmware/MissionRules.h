// [0.7.0 6.1-52] specs/features/0.7.0-mission.md
// [0.7.0 3.3 T3] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/vehicle/firmware/FirmwarePlugin.h>
#include <kgc/vehicle/firmware/MissionItem.h>
#include <QList>
#include <QString>
#include <cstdint>
#include <optional>
namespace kgc::vehicle::firmware {
/** RTL·착륙 항목(20·21·85) 없이 목록이 끝나면 기체가 하는 일이에요.
 * 입력: 없어요(MissionRules::endWithoutItem이 정해요).
 * 출력: Unknown은 모름, Hover는 제자리, Circle은 선회, Rtl은 RTL로 바뀜이에요.
 * 실패: 없어요.
 */
enum class EndWithoutItem { Unknown, Hover, Circle, Rtl };
/** 이륙 항목의 위도·경도가 뜻하는 것이에요.
 * 입력: 없어요(MissionRules::takeoffPlace가 정해요).
 * 출력: Ignored는 쓰지 않음, AtHome은 오른 뒤 그 점으로 감(홈에 두어요), Ahead는 그 점 쪽으로 나아감(앞에 두어요)이에요.
 * 실패: 없어요.
 */
enum class TakeoffPlace { Ignored, AtHome, Ahead };
/** 보내기를 중간에 끊는 방법이에요.
 * 입력: 없어요(MissionRules::uploadCancel이 정해요).
 * 출력: ClearAll은 기체 미션을 지움, Ack는 취소 응답을 보냄이에요.
 * 실패: 없어요.
 */
enum class UploadCancel { ClearAll, Ack };
/** MISSION_CURRENT가 기체의 미션에 대해 말하는 것이에요.
 * 입력: 없어요(MissionRules::outcome이 정해요).
 * 출력: Unknown은 말하지 않음, Finished는 끝남, Rejected는 기체가 미션을 거부함이에요.
 * 실패: 없어요.
 */
enum class MissionOutcome { Unknown, Finished, Rejected };
/** 펌웨어와 기체 종류에 따라 달라지는 미션의 데이터와 순수 함수를 모아요.
 * 입력: 기체 종류 vehicleClass, 항목, 줄 번호, 기체가 보낸 값이에요.
 * 출력: 번호·모드·이륙과 끝 명령·보내는 꼴·같음 비교용 값·단계 목록·거부와 끝남 판정·파라미터 이름이에요.
 *       보내지 않고 상태를 쓰지 않아요. 참조는 그것을 낸 플러그인이 살아 있는 동안만 써요.
 * 실패: 모르는 종류(Unknown)는 모드·끝 명령·단계·같음 비교용 값이 없어요. 범용 펌웨어는 모드·단계·같음 비교용 값·파라미터 이름이 없고,
 *       이륙과 끝 명령·보내는 꼴·거부 글은 있어요.
 */
class MissionRules {
public:
/** 규칙 자원을 정리해요.
 * 입력: 없어요.
 * 출력: 플러그인이 소유하던 규칙의 자원을 해제해요.
 * 실패: 없어요.
 */
    virtual ~MissionRules() = default;
/** .plan의 firmwareType에 쓰는 값을 돌려줘요.
 * 입력: 없어요.
 * 출력: MAV_AUTOPILOT 값이에요(ArduPilot 3, PX4 12, 범용 0).
 * 실패: 없어요.
 */
    virtual int planFirmwareType() const = 0;
/** 기체 목록의 항목 0이 홈인지 알려요.
 * 입력: 없어요.
 * 출력: 참이면 줄은 seq 1부터예요(ArduPilot). 거짓이면 첫 줄이 seq 0이에요.
 * 실패: 없어요.
 */
    virtual bool homeIsItem() const = 0;
/** 보내기가 실패해도 기체에 앞 미션이 남는지 알려요.
 * 입력: 없어요.
 * 출력: 참이면 앞 미션이 그대로예요. 거짓이면 일부만 바뀌었을 수 있어요(ArduPilot).
 * 실패: 없어요.
 */
    virtual bool keepsOldOnFailure() const = 0;
/** 보내기를 끊는 방법을 돌려줘요.
 * 입력: 없어요.
 * 출력: ArduPilot은 ClearAll, PX4와 범용은 Ack예요.
 * 실패: 없어요.
 */
    virtual UploadCancel uploadCancel() const = 0;
/** 기체가 MISSION_CURRENT의 mission_id를 채우는지 알려요.
 * 입력: 없어요.
 * 출력: 참이면 이 번호로 기체 미션이 바뀐 것을 알아요(PX4).
 * 실패: 없어요.
 */
    virtual bool hasMissionId() const = 0;
/** 미션을 나는 모드를 돌려줘요.
 * 입력: 기체 종류 vehicleClass예요.
 * 출력: 사용자 모드 번호 목록이에요. 첫째가 단계가 거는 모드예요.
 * 실패: 모르면 빈 목록이에요.
 */
    virtual QList<std::uint32_t> missionModes(VehicleClass vehicleClass) const = 0;
/** RTL 항목에 닿은 기체가 있는 모드를 돌려줘요.
 * 입력: 기체 종류 vehicleClass예요.
 * 출력: 사용자 모드 번호 목록이에요. RTL 줄로 가는 단계는 이 모드여도 성공이에요.
 * 실패: 미션 모드에 머물거나 모르면 빈 목록이에요.
 */
    virtual QList<std::uint32_t> modesAfterRtlItem(VehicleClass vehicleClass) const = 0;
/** 땅에서 시동이 걸린 채 미션 모드면 이륙하는 중인지 알려요.
 * 입력: 기체 종류 vehicleClass예요.
 * 출력: 참이면 출발한 것으로 봐요.
 * 실패: 모르면 거짓이에요.
 */
    virtual bool launchesOnGround(VehicleClass vehicleClass) const = 0;
/** 땅에서 시작하려면 첫 비행 항목이 이륙이어야 하는지 알려요.
 * 입력: 기체 종류 vehicleClass예요.
 * 출력: 참이면 이륙 줄 없이는 시작하지 않아요(ArduPilot).
 * 실패: 모르면 거짓이에요.
 */
    virtual bool needsTakeoff(VehicleClass vehicleClass) const = 0;
/** 이 종류의 이륙 명령을 돌려줘요.
 * 입력: 기체 종류 vehicleClass예요.
 * 출력: MAV_CMD 번호예요(22 또는 84).
 * 실패: 이륙 줄이 없는 종류는 0이에요.
 */
    virtual std::uint16_t takeoffCommand(VehicleClass vehicleClass) const = 0;
/** 이 종류의 이륙 22가 param1(최소 피치)을 가져야 하는지 알려요.
 * 입력: 기체 종류 vehicleClass예요.
 * 출력: 참이면 param1이 0이거나 NaN인 22를 다른 종류용 줄로 봐요(ArduPilot 고정익).
 * 실패: 모르는 종류는 거짓이에요. PX4와 범용은 늘 거짓이에요(PX4는 22의 param1을 0으로 저장해요).
 */
    virtual bool takeoffNeedsPitch(VehicleClass vehicleClass) const = 0;
/** 고를 수 있는 끝 명령을 돌려줘요.
 * 입력: 기체 종류 vehicleClass예요.
 * 출력: MAV_CMD 번호 목록이고 첫째가 기본이에요.
 * 실패: 모르는 종류는 빈 목록이에요.
 */
    virtual QList<std::uint16_t> endCommands(VehicleClass vehicleClass) const = 0;
/** 끝 항목 없이 목록이 끝나면 기체가 하는 일을 돌려줘요.
 * 입력: 기체 종류 vehicleClass예요.
 * 출력: 제자리·선회·RTL 중 하나예요.
 * 실패: 모르면 Unknown이에요.
 */
    virtual EndWithoutItem endWithoutItem(VehicleClass vehicleClass) const = 0;
/** 이륙 항목의 위도·경도가 뜻하는 것을 돌려줘요.
 * 입력: 기체 종류 vehicleClass와 이륙 명령 command(22 또는 84)예요.
 * 출력: 쓰지 않음·홈 자리·앞쪽 중 하나예요.
 * 실패: 없어요.
 */
    virtual TakeoffPlace takeoffPlace(VehicleClass vehicleClass, std::uint16_t command) const = 0;
/** 웨이포인트의 대기 시간 칸을 보일지 알려요.
 * 입력: 기체 종류 vehicleClass예요.
 * 출력: 기체가 대기 시간을 지키면 참이에요(멀티콥터).
 * 실패: 모르는 종류는 거짓이에요.
 */
    virtual bool keepsHold(VehicleClass vehicleClass) const = 0;
/** 이 펌웨어가 param5~7을 자리로 저장하는 명령인지 알려요.
 * 입력: MAV_CMD 번호 command예요.
 * 출력: 참이면 위도·경도·고도예요.
 * 실패: 그 밖의 명령은 거짓이에요.
 */
    virtual bool isPlace(std::uint16_t command) const = 0;
/** 항목을 보내는 꼴로 바꿔요.
 * 입력: 항목 item이에요.
 * 출력: 틀을 맞춘 항목이에요. ArduPilot은 NaN을 0으로 바꾸고 고도에 cm 보정을 더해요.
 * 실패: 없어요.
 */
    virtual MissionItem wireForm(const MissionItem& item) const = 0;
/** 되읽은 항목을 들고 있을 꼴로 바꿔요.
 * 입력: 되읽은 항목 item이에요(param5·6은 x·y를 이 함수가 낼 틀에 맞춰 바꾼 값).
 * 출력: 틀을 맞춘 항목이에요. ArduPilot은 뜻 없는 param4를 NaN으로, 고도를 cm로 되돌려요. 두 번 해도 같아요.
 * 실패: 없어요.
 */
    virtual MissionItem receivedForm(const MissionItem& item) const = 0;
/** 같음 비교용 값(기체가 저장했다가 되돌려 줄 값)을 돌려줘요.
 * 입력: 기체 종류 vehicleClass와 wireForm을 거친 항목 item이에요.
 * 출력: 비교용 항목이에요. ArduPilot의 자리 명령은 param7이 cm예요.
 * 실패: 종류나 펌웨어를 모르거나 표에 없는 명령·틀이거나 수가 기체의 칸에 들어가지 않으면 값이 없어요.
 */
    virtual std::optional<MissionItem> normalised(VehicleClass vehicleClass, const MissionItem& item) const = 0;
/** 땅에서 시작하는 단계를 돌려줘요.
 * 입력: 기체 종류 vehicleClass, 시동 상태 armed, HEARTBEAT custom_mode인 modeId(모르면 -1)예요.
 * 출력: 모드·현재 항목·시동·시작 단계 목록이에요.
 * 실패: 시작을 지원하지 않으면 빈 목록(단추 숨김)이에요.
 */
    virtual QList<CommandStep> startSteps(VehicleClass vehicleClass, bool armed, qint64 modeId) const = 0;
/** 공중에서 시작하거나 여기부터 나는 단계를 돌려줘요.
 * 입력: 기체 종류 vehicleClass, 줄 번호 row(1부터), 그 줄이 RTL(20)인지 rtlItem이에요.
 * 출력: 그 줄로 가는 단계 목록이에요. rtlItem이면 모드 확인 목록에 modesAfterRtlItem도 들어요.
 * 실패: 지원하지 않으면 빈 목록이에요.
 */
    virtual QList<CommandStep> airSteps(VehicleClass vehicleClass, int row, bool rtlItem) const = 0;
/** 이어가는 단계를 돌려줘요.
 * 입력: 기체 종류 vehicleClass, 현재 줄 번호 row(1부터), 그 줄이 RTL(20)인지 rtlItem이에요.
 * 출력: 현재 줄을 이어 나는 단계 목록이에요.
 * 실패: 지원하지 않으면 빈 목록이에요.
 */
    virtual QList<CommandStep> continueSteps(VehicleClass vehicleClass, int row, bool rtlItem) const = 0;
/** airSteps가 끝난 뒤 MISSION_CURRENT도 기다릴지 알려요.
 * 입력: 없어요.
 * 출력: 참이면 현재 항목이 그 줄이 된 것까지 봐요(PX4).
 * 실패: 없어요.
 */
    virtual bool confirmsCurrent() const = 0;
/** mission_state로 끝남·거부를 알 수 있는지 알려요.
 * 입력: CapabilitiesBundle.firmwareVersion인 firmwareVersion("major.minor.patch" 또는 빈 값)이에요.
 * 출력: 거짓이면 닿은 항목과 기체 글로만 알아요.
 * 실패: 모르는 버전은 거짓이에요(ArduPilot은 늘 참, 범용은 늘 거짓).
 */
    virtual bool reportsState(const QString& firmwareVersion) const = 0;
/** MISSION_CURRENT가 기체의 미션에 대해 말하는 것을 정해요.
 * 입력: mission_state missionState, 전체 수 total, 홈을 아는지 homeKnown, 마지막 항목에 닿았는지 lastItemDone(부르는 쪽이 셈),
 *       펌웨어 버전 firmwareVersion이에요.
 * 출력: 끝남·거부·모름 중 하나예요.
 * 실패: 정할 수 없으면 Unknown이에요.
 */
    virtual MissionOutcome outcome(int missionState, int total, bool homeKnown, bool lastItemDone, const QString& firmwareVersion) const = 0;
/** 기체의 미션이 거부됐다는 STATUSTEXT인지 알려요.
 * 입력: 기체 글 text예요.
 * 출력: 거부를 알리는 글이면 참이에요(대소문자를 구별해요).
 * 실패: 그런 글이 없는 펌웨어는 거짓이에요.
 */
    virtual bool isRejectText(const QString& text) const = 0;
/** 시작 명령의 DENIED가 거부된 미션일 수 있는지 알려요.
 * 입력: 없어요.
 * 출력: 참이면 기체 글과 함께 보이기만 하고 막지 않아요(PX4).
 * 실패: 없어요.
 */
    virtual bool deniedMeansRejected() const = 0;
/** 미션을 처음부터 다시 시작하게 하는 파라미터 이름을 돌려줘요.
 * 입력: 없어요.
 * 출력: 파라미터 이름(ArduPilot MIS_RESTART)이에요.
 * 실패: 없으면 빈 글이에요.
 */
    virtual QString restartParam() const = 0;
/** 공중 시작·이어가기에 restartParam 값이 0이어야 하는지 알려요.
 * 입력: 기체 종류 vehicleClass예요.
 * 출력: 참이면 0이 아니거나 모를 때 막아요(쿼드플레인 — 이륙 항목부터 다시 시작해요).
 * 실패: 모르면 거짓이에요.
 */
    virtual bool restartBlocksAir(VehicleClass vehicleClass) const = 0;
/** 착륙 항목을 요구하는지 정하는 파라미터 이름을 돌려줘요.
 * 입력: 없어요.
 * 출력: 파라미터 이름(PX4 MIS_TKO_LAND_REQ)이에요.
 * 실패: 없으면 빈 글이에요.
 */
    virtual QString landingParam() const = 0;
/** 착륙 항목(21·85)이 있어야 하는지 정해요(경고 줄).
 * 입력: 기체 종류 vehicleClass, landingParam 값 landingParamValue(모르면 없음), 목록에 이륙이 있는지 hasTakeoff예요.
 * 출력: 없으면 기체가 미션을 거부할 때 참이에요.
 * 실패: PX4 고정익·VTOL에서 값을 모르면 참, 그 밖의 종류와 펌웨어는 거짓이에요.
 */
    virtual bool landingRequired(VehicleClass vehicleClass, std::optional<double> landingParamValue, bool hasTakeoff) const = 0;
};
}
