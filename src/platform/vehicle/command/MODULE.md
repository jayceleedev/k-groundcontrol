# vehicle/command (바탕 2층)
역할: COMMAND_LONG·COMMAND_INT를 한 큐로 하나씩 보내고 ACK·시간 초과·재시도·끼어들기를 맡고, 플러그인 단계 목록을 하나씩 실행해요.
수명: 기체별(Vehicle이 CommandQueue와 StepRunner를 하나씩 만들어 commands()·steps()로 내요).
받는 것: 송신 함수 SendFn, 대상 sysid, Vehicle이 넘기는 COMMAND_ACK와 stop. StepRunner는 VehicleStates의 arming·armingChanged·vehicleMessage와 부르는 쪽이 넘기는 플러그인 단계 목록.
주는 것: CommandQueue(send 둘 — CommandLong·CommandInt, sendNow(줄 밖에서 곧바로 한 번, ACK 없음, 송신 결과 — 앱 끝의 플러그인 스트림 되돌리기만)·withdraw(줄에 선 그 문맥의 명령을 Preempted로 끝냄)), CommandLong, CommandInt(frame·x·y·z), CommandOptions(timeout·retries·kind·preempt), CommandResult, CommandFailure(Timeout·Gone·NoLink·Preempted), StepRunner(start·busy·running·busyChanged; 양보 실행은 busy를 켜지 않고 단계를 재시도 없이 보내며 다음 start에 Preempted로 끝나고, 그 단계가 아직 줄에 있으면 뺌; 기체마다 하나 — Vehicle.steps()), StepError·make·errorText(문맥 Command).
기여: 없음.
의존: app/errors, app/log, app/constants(ACK 시간·횟수), app/scheduler(Timeout — commandAck·stepConfirm·stepReasonGrace), vehicle/firmware(CommandStep), vehicle/states(arming·vehicleMessage·isReason), comm/mavlink(명령 패킹), vehicle/outbound(VehicleSender::PackFn, OutboundKind).
안 하는 것: 무슨 명령을 보낼지는 기능 모듈이 정해요. 큐의 LinkSuspended 처리는 쓰는 버전에서 더해요.
송신 종류: 명령마다 CommandOptions.kind로 보내요(기본 Command; StepRunner의 단계는 시동 Arm, 그 밖 Motion).
끼어들기: preempt가 참이면 보내고 기다리던 명령(어느 context든)과 같은 context로 줄 선 명령을 Preempted로 끝내고 send 안에서 곧바로 보내요. 다른 context로 줄 선 명령은 그대로 뒤에 나가요. 끼어든 명령의 ACK와 번호가 같은 앞 명령의 늦은 ACK는 구별하지 못해요(StepRunner가 시동 끄기·비상 정지에만 쓰고, 시동 상태로 끝을 정해요). 밀린 다른 context의 명령을 다시 넣는 것은 낸 쪽의 일이에요. 멈춘 큐에는 preempt와 상관없이 Gone이에요.
순수 함수(tests/): StepPacking의 toCommandLong·toCommandInt·outboundKindOf·errorOf.
흐름(단계 실행):
1. 기능 모듈이 Vehicle.steps()->start(단계, preempt, 문맥, done, late, 양보)를 불러요. 남은 실행은 먼저 done(Preempted)으로 끝나요. 그것이 양보 실행이었으면 아직 줄에 있는 그 단계를 CommandQueue::withdraw로 빼요.
2. StepPacking — 단계를 CommandLong·CommandInt로 옮기고 CommandQueue::send로 하나씩 보내요(문맥은 늘 StepRunner, 끼어들기는 첫 단계만, 양보 실행은 재시도 0).
3. ACK ACCEPTED면 HEARTBEAT 모드·시동 확인을 3초 기다리고 다음 단계로 가요. 다른 ACK는 곧바로 그 오류로 끝나요. 시동 끄기·비상 정지 단계는 ACK와 상관없이 시동 상태로 정해요.
4. 끝나면 done(결과, 마지막 기체 글) 다음에 busyChanged를 내요. 이유 없이 실패했으면 1초 더 듣고 첫 글을 late로 알려요. 로그는 부르는 쪽이 남겨요.
