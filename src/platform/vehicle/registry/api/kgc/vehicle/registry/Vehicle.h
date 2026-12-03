// [0.8.0 2.7] specs/features/0.8.0-addon-code.md
// [0.7.0 2.4] specs/features/0.7.0-mission-code.md
// [0.6.0 5.6] specs/features/0.6.0-fly.md
// [0.3.0 5.1] specs/features/0.3.0-params.md
// [0.2.0 5.7] specs/features/0.2.0-fcflash.md
// [0.1.0 T1–T6] specs/features/0.1.0-link.md
#pragma once
#include <kgc/comm/links/LinkConfig.h>
#include <kgc/vehicle/states/VehicleStates.h>
#include <QObject>
#include <memory>
#include <cstdint>
struct __mavlink_message;
namespace kgc::app::scheduler { class Scheduler; }
namespace kgc::comm::links { class LinkManager; }
namespace kgc::vehicle::command { class CommandQueue; class StepRunner; }
namespace kgc::vehicle::firmware { class FirmwarePlugin; struct MessageInterval; }
namespace kgc::vehicle::outbound { class VehicleSender; }
namespace kgc::vehicle::registry {
class VehicleRegistry;
/** 발견한 기체의 상태와 생성 당시 연결 값을 소유해요.
 * 입력: 등록부가 확인한 sysid·autopilot과 생성 당시 링크 정보예요.
 * 출력: 기체별 읽기 전용 상태와 연결 값이에요.
 * 실패: 없어요.
 */
class Vehicle : public QObject {
    Q_OBJECT
    Q_PROPERTY(int sysid READ sysid CONSTANT)
    Q_PROPERTY(kgc::vehicle::states::VehicleStates* states READ states CONSTANT)
public:
/** 반복 작업을 먼저 끝내고 기체 자원을 정리해요.
 * 입력: 없어요.
 * 출력: 명령 큐를 Gone으로 끝낸 뒤 송신·상태 소유자와 자식 객체를 해제해요.
 * 실패: 없어요.
 */
    ~Vehicle() override;
/** 기체 시스템 번호를 읽어요.
 * 입력: 없어요.
 * 출력: 처음 발견한 HEARTBEAT의 sysid이며 객체 수명 동안 고정돼요.
 * 실패: 없어요.
 */
    int sysid() const;
/** 기체 상태를 읽기 전용 경계로 내놓아요.
 * 입력: 없어요.
 * 출력: 기체가 소유하는 VehicleStates 포인터이며 소유권은 넘기지 않아요.
 * 실패: 없어요.
 */
    kgc::vehicle::states::VehicleStates* states() const;
/** 생성 당시의 연결 값을 복사해요.
 * 입력: 없어요.
 * 출력: 기체를 처음 발견한 링크의 LinkConfig 복사본이에요.
 * 실패: 없어요.
 */
    kgc::comm::links::LinkConfig linkConfig() const;
/** 이 기체의 명령 큐를 읽어요.
 * 입력: 없어요.
 * 출력: 기체가 소유하는 CommandQueue의 비소유 포인터예요.
 * 실패: 없어요.
 */
    kgc::vehicle::command::CommandQueue* commands() const;
/** 이 기체의 명령 단계 실행기를 읽어요.
 * 입력: 없어요.
 * 출력: 기체가 소유하는 StepRunner의 비소유 포인터이며, nullptr가 되지 않아요. 비행 단추와 미션이 같이 써요.
 * 실패: 없어요.
 */
    kgc::vehicle::command::StepRunner* steps() const;
/** 이 기체의 송신 문을 읽어요.
 * 입력: 없어요.
 * 출력: 기체가 소유하는 VehicleSender의 비소유 포인터이며, stop 뒤에는 nullptr예요.
 * 실패: 없어요.
 */
    kgc::vehicle::outbound::VehicleSender* sender() const;
/** 이 기체의 펌웨어 플러그인을 읽어요.
 * 입력: 없어요.
 * 출력: 기체가 소유하는 플러그인의 읽기 전용 참조예요. 기체가 살아 있는 동안만 쓸 수 있어요.
 * 실패: 없어요.
 */
    const kgc::vehicle::firmware::FirmwarePlugin& plugin() const;
signals:
/** 이 기체의 자동조종기에서 온 메시지를 알려요.
 * 입력: 받은 MAVLink 메시지예요.
 * 출력: consume 끝에서 나와요. 같은 스레드의 직접 호출로 이어요.
 * 실패: 없어요.
 */
    void messageReceived(const __mavlink_message& message);
/** 이 기체의 자동조종기 밖 컴포넌트(compid ≠ 1)에서 온 메시지를 알려요.
 * 입력: 받은 MAVLink 메시지예요.
 * 출력: consumeComponent 끝에서, Components 묶음을 고친 뒤 메시지 하나마다 나와요. 같은 스레드의 직접 호출로 이어요.
 *       COMMAND_ACK도 앱의 명령 큐에 넘기지 않고 이 신호로만 나와요.
 * 실패: 없어요.
 */
    void componentMessageReceived(const __mavlink_message& message);   // [0.8.0] 이 sysid의 compid ≠ 1 메시지 하나마다, 상태를 고친 뒤
private:
    friend class VehicleRegistry;
    Vehicle(int sysid, std::uint8_t autopilot, kgc::comm::links::LinkManager& links,
            kgc::app::scheduler::Scheduler& scheduler, QObject* parent);
    void consume(const __mavlink_message& message);
    void consumeComponent(const __mavlink_message& message);           // [0.8.0] VehicleRegistry(friend)만 부름
    void stop();
    std::uint8_t autopilot() const;
    // 플러그인의 메시지 주기마다 SET_MESSAGE_INTERVAL을 넣어요.
    void requestMessageIntervals();
    // 메시지 주기 하나를 청하고, 응답 없음·링크 없음·끼어든 명령에 밀림이면 retry일 때 한 번만 다시 넣어요.
    void requestMessageInterval(const kgc::vehicle::firmware::MessageInterval& interval, bool retry = true);
    // REQUEST_MESSAGE 하나를 청하고, 같은 규칙으로 한 번만 다시 넣어요.
    void requestMessage(std::uint16_t messageId, bool retry = true);
    struct Private;
    std::unique_ptr<Private> d_;
};
}
