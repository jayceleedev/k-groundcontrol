// [0.7.0 2.4 T1] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/app/errors/Result.h>
#include <kgc/vehicle/firmware/FirmwarePlugin.h>
#include <QList>
#include <QObject>
#include <QString>
#include <functional>
#include <memory>
namespace kgc::vehicle::states { class VehicleStates; }
namespace kgc::vehicle::command {
class CommandQueue;
/** 플러그인이 준 명령 단계를 하나씩 보내고, 단계마다 ACK와 HEARTBEAT 확인을 기다려요(기체마다 하나).
 * 입력: 기체의 명령 큐와 상태예요. 비행 단추와 미션이 같이 써서 busy와 끼어들기 문맥이 하나예요.
 * 출력: 실행마다 done을 한 번 불러요. 이유 없이 실패하면 1초 안에 늦게 온 기체 이유를 late로 한 번 더 알려요.
 * 실패: ACK 거부·응답 없음·확인 시간 초과·밀림은 done의 StepError로 알려요. 로그는 부르는 쪽이 남겨요.
 */
class StepRunner : public QObject {
    Q_OBJECT
public:
/** 실행 하나의 끝을 받는 함수예요.
 * 입력: 결과 result(오류는 make(StepError))와 실패 까닭이 된 마지막 기체 글 reason(성공·Preempted면 빈 글)이에요.
 * 출력: 없어요.
 * 실패: Preempted를 받은 자리에서는 start를 부르지 않아요. 다른 끝에서는 불러도 돼요.
 */
    using Done = std::function<void(kgc::app::errors::Result<void> result, const QString& reason)>;
/** 이유 없이 실패한 뒤 늦게 온 기체 글을 받는 함수예요(ArduPilot은 시동 거부 이유를 ACK 뒤에 보내요).
 * 입력: 실패가 끝난 뒤 1초 안에 온 첫 까닭 글 reason이에요.
 * 출력: 없어요.
 * 실패: 새 실행이 시작되거나 1초가 지나면 부르지 않아요.
 */
    using Late = std::function<void(const QString& reason)>;
/** 기체 글과 HEARTBEAT를 듣는 실행기를 만들어요.
 * 입력: 명령 큐 queue, 기체 상태 states, 부모 parent(기체)예요. 큐와 상태는 실행기보다 오래 살거나 같은 기체의 자식이에요.
 * 출력: 쉬는 실행기예요.
 * 실패: 없어요.
 */
    StepRunner(CommandQueue& queue, kgc::vehicle::states::VehicleStates& states, QObject* parent);
/** 아무것도 부르지 않고 사라져요.
 * 입력: 없어요.
 * 출력: 남은 실행의 done과 late도 부르지 않아요(기체가 지워질 때 큐와 상태가 먼저 지워져요).
 * 실패: 없어요.
 */
    ~StepRunner() override;
/** 실행 중인지 읽어요. 입력: 없어요. 출력: 끝나지 않은 실행이 있으면 참이에요. 실패: 없어요. */
    bool busy() const;
/** 단계 목록 실행을 시작해요.
 * 입력: 단계 steps, 첫 단계를 큐에 끼어들어 보낼지 preempt, done과 late를 부를지 정하는 문맥 context, 끝 done, 늦은 이유 late예요.
 * 출력: 끝에 done을 한 번 불러요. 목록이 비면 이 함수 안에서 done(성공, 빈 글)이고 아무것도 보내지 않아요.
 * 실패: 단계 결과는 done의 StepError로 알려요. context가 nullptr이거나 지워졌으면 done도 late도 부르지 않지만 실행은 끝까지 가요.
 * 흐름:
 * 1. 남은 실행이 있으면 이 함수 안에서 먼저 done(Preempted, 빈 글)으로 끝내고, 늦은 이유 듣기도 멈춰요.
 * 2. CommandQueue::send — 단계 하나를 COMMAND_LONG이나 COMMAND_INT로 보내요(첫 단계만 preempt, 큐에 넘기는 문맥은 이 실행기).
 * 3. ACK ACCEPTED면 HEARTBEAT 모드·시동 확인을 3초 기다리고, 맞으면 다음 단계로 가요. 다른 ACK는 곧바로 그 오류로 끝나요.
 *    시동 끄기 단계(confirmArmed 거짓)는 거부 ACK에도 확인을 기다리고, 시간이 다 되면 그 ACK의 오류로 끝나요.
 * 4. 마지막 단계가 끝나거나 실패하면 done을 부르고 busyChanged를 내요.
 * 5. Preempted가 아닌 실패가 빈 이유로 끝났으면 1초 더 듣고, 온 첫 까닭 글을 late로 알려요.
 */
    void start(QList<kgc::vehicle::firmware::CommandStep> steps, bool preempt, QObject* context, Done done, Late late = {});
signals:
/** busy()가 바뀌었음을 알려요. 입력: 없어요. 출력: start의 끝(참)과 실행이 끝나 done을 부른 다음(거짓)에 값이 바뀔 때만 와요. 실패: 없어요. */
    void busyChanged();
private:
    struct Private;
    std::unique_ptr<Private> d_;
};
}
