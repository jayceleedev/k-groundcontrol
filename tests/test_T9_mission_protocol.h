// [0.7.0 7.9 T9] specs/features/0.7.0-mission-code.md
#pragma once
#include "test_T4_mission_rows.h"
#include "MissionProtocol.h"
#include "MissionText.h"
using kgc::mission::MissionProtocol;
using kgc::mission::MissionWire;
using kgc::mission::ProtocolAction;
using kgc::mission::ProtocolEnd;
using kgc::mission::ProtocolStep;
using kgc::vehicle::firmware::UploadCancel;
// 걸음 하나를 §5.5의 걸음 글로 써요.
inline QString stepText(const ProtocolStep& step)
{
    switch (step.action) {
    case ProtocolAction::SendCount: return QStringLiteral("COUNT %1").arg(step.seq);
    case ProtocolAction::SendItem: return QStringLiteral("ITEM %1").arg(step.seq);
    case ProtocolAction::SendRequestList: return QStringLiteral("LIST");
    case ProtocolAction::SendRequestItem: return QStringLiteral("REQ %1").arg(step.seq);
    case ProtocolAction::SendClearAll: return QStringLiteral("CLEAR");
    case ProtocolAction::SendAck: return QStringLiteral("ACK %1").arg(step.ack);
    case ProtocolAction::Wait:
        if (step.wait.count() == 1500) return QStringLiteral("W T");
        if (step.wait.count() == 10000) return QStringLiteral("W I");
        if (step.wait.count() == 3000) return QStringLiteral("W F");
        return QStringLiteral("W %1").arg(step.wait.count());
    case ProtocolAction::Progress: return QStringLiteral("P %1/%2").arg(step.seq).arg(step.total);
    case ProtocolAction::Ignored: return QStringLiteral("ign %1").arg(step.seq);
    case ProtocolAction::Finish:
        switch (step.end) {
        case ProtocolEnd::Done: return QStringLiteral("DONE %1").arg(step.missionId);
        case ProtocolEnd::Unknown: return QStringLiteral("UNKNOWN");
        case ProtocolEnd::Failed: return QStringLiteral("FAIL ") + (step.error ? kgc::mission::missionErrorName(*step.error) : QString());
        case ProtocolEnd::Cancelled: return QStringLiteral("CANCELLED");
        }
    }
    return QStringLiteral("?");
}
inline QString stepsText(const QList<ProtocolStep>& steps)
{
    QStringList parts;
    for (const ProtocolStep& step : steps) parts << stepText(step);
    return parts.isEmpty() ? QStringLiteral("—") : parts.join(QStringLiteral(", "));
}
/** 시작 칸의 글로 기계를 만들어요.
 * 입력: "보내기 n, ClearAll"·"보내기 n, Ack"·"받기"·"지우기"와 보내기의 취소 방법 cancel(둘 다인 줄)이에요.
 * 출력: 보내기는 항목 i의 seq가 i이고 나머지 0인 항목 n개의 기계예요.
 * 실패: 읽지 못하면 시험을 멈춰요.
 */
inline MissionProtocol machineOf(const QString& start, std::optional<UploadCancel> cancel = std::nullopt)
{
    if (start == QStringLiteral("받기")) return MissionProtocol::download();
    if (start == QStringLiteral("지우기")) return MissionProtocol::clearing();
    static const QRegularExpression upload(QStringLiteral("^보내기 (\\d+), (ClearAll|Ack|둘 다)$"));
    const auto match = upload.match(start);
    if (!match.hasMatch()) qFatal("Bad start");
    QList<MissionWire> items;
    for (int i = 0; i < match.captured(1).toInt(); ++i) {
        MissionWire wire;
        wire.seq = std::uint16_t(i);
        items << wire;
    }
    if (!cancel) cancel = match.captured(2) == QLatin1String("Ack") ? UploadCancel::Ack : UploadCancel::ClearAll;
    return MissionProtocol::upload(items, *cancel);
}
// 사건 글 하나("begin", "req q", "count n #id", "item q", "ack r #id", "exp", "cancel")를 기계에 넣어요.
inline QList<ProtocolStep> feed(MissionProtocol& machine, const QString& event)
{
    static const QRegularExpression form(QStringLiteral("^(begin|req|count|item|ack|exp|cancel)(?: (-?\\d+))?(?: #(\\d+))?$"));
    const auto match = form.match(event);
    if (!match.hasMatch()) qFatal("Bad event");
    const QString name = match.captured(1);
    const int value = match.captured(2).toInt();
    const quint32 id = match.captured(3).toUInt();
    if (name == QLatin1String("begin")) return machine.begin();
    if (name == QLatin1String("req")) return machine.request(value);
    if (name == QLatin1String("count")) return machine.count(value, id);
    if (name == QLatin1String("item")) {
        MissionWire wire;
        wire.seq = std::uint16_t(value);
        return machine.item(wire);
    }
    if (name == QLatin1String("ack")) return machine.ack(value, id);
    if (name == QLatin1String("exp")) return machine.expired();
    return machine.cancel();
}
/** "사건 → 걸음 · 사건 ×k → 걸음 · …"을 차례로 넣고 사건마다 나온 걸음이 그 차례 그대로, 그것뿐인지 봐요.
 * 입력: 기계 machine과 사건 글 sequence예요.
 * 출력: 모두 맞으면 빈 글, 아니면 처음 어긋난 사건과 나온 걸음이에요.
 * 실패: 없어요.
 */
inline QString runSequence(MissionProtocol& machine, const QString& sequence)
{
    static const QRegularExpression times(QStringLiteral("^(.*) ×(\\d+)$"));
    for (const QString& part : sequence.split(QStringLiteral(" · "))) {
        const qsizetype arrow = part.indexOf(QStringLiteral(" → "));
        if (arrow < 0) qFatal("Bad sequence");
        QString event = part.left(arrow).trimmed();
        const QString want = part.mid(arrow + 3).trimmed();
        int count = 1;
        const auto repeat = times.match(event);
        if (repeat.hasMatch()) {
            event = repeat.captured(1);
            count = repeat.captured(2).toInt();
        }
        for (int i = 0; i < count; ++i) {
            const QString got = stepsText(feed(machine, event));
            if (got != want) return QStringLiteral("%1 → %2 (want %3)").arg(event, got, want);
        }
    }
    return {};
}
