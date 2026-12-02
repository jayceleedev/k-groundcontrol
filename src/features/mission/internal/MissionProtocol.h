// [0.7.0 5.5 T9] specs/features/0.7.0-mission-code.md
#pragma once
#include "MissionCodec.h"
#include <kgc/app/errors/ErrorCode.h>
#include <kgc/vehicle/firmware/MissionRules.h>
#include <QList>
#include <QtGlobal>
#include <chrono>
#include <optional>
namespace kgc::mission {
// 전송 기계가 내는 할 일의 종류예요. 앞 여섯은 보내기, Wait는 기다림 시작, Progress는 진행, Ignored는 무시한 ACK, Finish는 끝이에요.
enum class ProtocolAction { SendCount, SendItem, SendRequestList, SendRequestItem, SendClearAll, SendAck, Wait, Progress, Ignored, Finish };
// 전송의 끝이에요. Unknown은 마지막 항목 뒤 답이 모호해 기체에서 받아 견줘야 하는 끝이에요.
enum class ProtocolEnd { Done, Unknown, Failed, Cancelled };
// 할 일 하나예요. 칸의 뜻은 action마다 달라요(아래 주석).
struct ProtocolStep {
    ProtocolAction action = ProtocolAction::Wait;
    int seq = 0;                                // SendItem·SendRequestItem은 번호, SendCount는 항목 수, Progress는 끝난 항목 수, Ignored는 ACK 값이에요
    int total = 0;                              // Progress의 전체 항목 수예요
    int ack = 0;                                // SendAck로 보낼 값이에요. 0 = 받음, 15 = 취소
    std::chrono::milliseconds wait{0};          // Wait의 기다릴 시간이에요
    ProtocolEnd end = ProtocolEnd::Done;        // Finish가 알리는 전송의 끝이에요
    std::optional<kgc::app::errors::ErrorCode> error;   // Finish가 Failed일 때의 오류예요
    quint32 missionId = 0;                      // Finish가 Done일 때 기체가 알려 준 미션 id예요
};
/** 보내기·받기·지우기 하나를 다루는 순수 전송 기계예요(코드 스펙 §5.5 P1~P40).
 * 입력: 기체의 메시지(request·count·item·ack)와 시간 다 됨(expired), 사용자의 취소(cancel)예요.
 * 출력: 사건마다 차례대로 할 일 목록이에요. Wait는 앞의 기다림을 대신하고 Finish는 늘 마지막 걸음이에요.
 * 실패: 그 단계에 적히지 않은 사건, 범위 밖 번호, 시작 전과 끝난 뒤의 사건은 빈 목록이에요.
 */
class MissionProtocol {                         // 전송 하나에 객체 하나를 써요. 메시지와 시간 다 됨이 들어가고 할 일이 나와요
public:
    static MissionProtocol upload(QList<MissionWire> items, kgc::vehicle::firmware::UploadCancel cancel);
    static MissionProtocol download();
    static MissionProtocol clearing();
    QList<ProtocolStep> begin();
    QList<ProtocolStep> request(int seq);       // MISSION_REQUEST와 MISSION_REQUEST_INT가 모두 여기로 와요
    QList<ProtocolStep> count(int count, quint32 missionId);
    QList<ProtocolStep> item(const MissionWire& item);
    QList<ProtocolStep> ack(int result, quint32 missionId);
    QList<ProtocolStep> expired();
    QList<ProtocolStep> cancel();
    const QList<MissionWire>& items() const;    // 보내기면 보낼 항목, 받기면 받은 항목이에요
    int lastSeq() const;                        // 보내기면 마지막으로 보낸 항목 번호, 받기면 마지막으로 청한 번호이고, 없으면 −1이에요
private:
    enum class Kind { Upload, Download, Clear };
    enum class Stage { Idle, WaitFirst, Items, LastSent, WaitCount, WaitItem, WaitClear, Cancelling, Ended };
    explicit MissionProtocol(Kind kind) : kind_(kind) {}
    QList<ProtocolStep> sendItem(int seq);
    QList<ProtocolStep> resend(ProtocolStep step);
    QList<ProtocolStep> finish(ProtocolEnd end, std::optional<kgc::app::errors::ErrorCode> error = std::nullopt, quint32 missionId = 0);
    QList<ProtocolStep> fail(int result);
    QList<ProtocolStep> ignore(int result) const;
    QList<ProtocolStep> uploadAck(int result, quint32 missionId);
    QList<ProtocolStep> downloadAck(int result);
    QList<ProtocolStep> clearAck(int result, quint32 missionId);
    Kind kind_;
    Stage stage_ = Stage::Idle;
    kgc::vehicle::firmware::UploadCancel cancel_ = kgc::vehicle::firmware::UploadCancel::Ack;
    QList<MissionWire> items_;
    int total_ = 0;                             // 보내기·받기의 항목 수예요
    int retries_ = 0;                           // 지금 기다림을 다시 보낸 횟수예요
    int highest_ = -1;                          // 보내기에서 지금까지 보낸 가장 큰 번호예요
    int lastSeq_ = -1;
    quint32 countId_ = 0;                       // 받기에서 받은 COUNT의 opaque_id예요
    bool sawDenied_ = false;                    // 받기에서 목록을 기다리는 동안 ACK 14를 봤으면 참이에요
};
}
