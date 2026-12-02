// [0.7.0 5.6] specs/features/0.7.0-mission-code.md
#pragma once
#include "MissionProtocol.h"
#include <kgc/app/job/Job.h>
#include <kgc/mission/MissionStates.h>
#include <kgc/vehicle/registry/Vehicle.h>
#include <QObject>
#include <QPointer>
#include <optional>
struct __mavlink_message;
namespace kgc::app::scheduler { class Timeout; }
namespace kgc::mission {
// 전송 하나의 끝이에요. items는 보내기면 보낸 항목, 받기면 받은 항목이에요.
struct TransferResult {
    MissionTransferKind kind; ProtocolEnd end; std::optional<kgc::app::errors::ErrorCode> error;
    QList<MissionWire> items; quint32 missionId = 0; int lastSeq = -1;
};
/** 순수 전송 기계 하나를 시간 재기·송신·메시지 거르기로 감싸요.
 * 입력: 기체(송신 문, sysid), 시작할 기계, 그 기계의 진행률과 취소를 쓸 Job, 기체에서 온 메시지예요.
 * 출력: 진행(progressed)과 끝(finished)이에요. 기계가 없으면 받은 메시지를 모두 버려요.
 * 실패: 송신 문이 없으면 Failed·Gone으로 끝나요. 송신 실패는 답 없음과 같아 시간이 다 되면 다시 보내요.
 */
class MissionTransfer : public QObject {        // MissionProtocol 하나를 Timeout·VehicleSender·메시지 거르기로 감싸요
    Q_OBJECT
public:
    MissionTransfer(kgc::vehicle::registry::Vehicle& vehicle, QObject* parent);
    bool busy() const;                          // 기계가 있고 끝나지 않았으면 참이에요
    void start(MissionProtocol protocol, MissionTransferKind kind, kgc::app::job::Job* job);   // Job은 부르는 쪽 것이에요. 진행률과 취소만 써요
    void receive(const __mavlink_message& message);
signals:
    void progressed(int done, int total);       // 선 위의 수예요
    void finished(const kgc::mission::TransferResult& result);
private:
    void run(const QList<ProtocolStep>& steps);
    bool send(const ProtocolStep& step);
    void end(const ProtocolStep& step);
    kgc::vehicle::registry::Vehicle& vehicle_;
    kgc::app::scheduler::Timeout* timeout_;
    std::optional<MissionProtocol> protocol_;
    MissionTransferKind kind_ = MissionTransferKind::Download;
    QPointer<kgc::app::job::Job> job_;
    QMetaObject::Connection cancelled_;
};
}
