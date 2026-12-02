// [0.7.0 7.9.2 T9] specs/features/0.7.0-mission-code.md
#include "test_T9_mission_protocol.h"
namespace {
struct LinkCase { const char* name; const char* start; const char* sequence; };
// 7.9.2 링크 경우: 기체 모형(ArduPilot 4.7.3, PX4 1.18)에 물려 나온 사건 그대로예요. "둘 다"는 두 취소 방법 모두예요.
const LinkCase kLinks[] = {
    {"L1 L2 L4 L5", "보내기 4, 둘 다", "begin → COUNT 4, W T · req 0 → ITEM 0, P 1/4, W I · req 1 → ITEM 1, P 2/4, W I · req 2 → ITEM 2, P 3/4, W I · req 3 → ITEM 3, P 4/4, W F · ack 0 → DONE 0"},
    {"L3", "보내기 4, ClearAll", "begin → COUNT 4, W T · exp → COUNT 4, W T · req 0 → ITEM 0, P 1/4, W I · req 1 → ITEM 1, P 2/4, W I · req 2 → ITEM 2, P 3/4, W I · req 3 → ITEM 3, P 4/4, W F · ack 0 → DONE 0"},
    {"L6", "보내기 4, ClearAll", "begin → COUNT 4, W T · req 0 → ITEM 0, P 1/4, W I · req 1 → ITEM 1, P 2/4, W I · req 2 → ITEM 2, P 3/4, W I · req 2 → ITEM 2, W I · req 3 → ITEM 3, P 4/4, W F · ack 0 → DONE 0"},
    {"L7", "보내기 4, ClearAll", "begin → COUNT 4, W T · req 0 → ITEM 0, P 1/4, W I · req 1 → ITEM 1, P 2/4, W I · req 2 → ITEM 2, P 3/4, W I · req 3 → ITEM 3, P 4/4, W F · req 3 → ITEM 3, W F · ack 0 → DONE 0"},
    {"L8 L12 L17", "보내기 4, ClearAll", "begin → COUNT 4, W T · req 0 → ITEM 0, P 1/4, W I · req 1 → ITEM 1, P 2/4, W I · req 2 → ITEM 2, P 3/4, W I · req 3 → ITEM 3, P 4/4, W F · exp → UNKNOWN"},
    {"L9", "보내기 4, ClearAll", "begin → COUNT 4, W T · req 0 → ITEM 0, P 1/4, W I · req 0 → ITEM 0, W I · req 1 → ITEM 1, P 2/4, W I · req 1 → ITEM 1, W I · ack 13 ×2 → ign 13 · req 2 → ITEM 2, P 3/4, W I · req 2 → ITEM 2, W I · ack 13 ×2 → ign 13 · req 3 → ITEM 3, P 4/4, W F · req 3 → ITEM 3, W F · ack 13 ×2 → ign 13 · ack 0 → DONE 0"},
    {"L10", "보내기 4, Ack", "begin → COUNT 4, W T · req 0 → ITEM 0, P 1/4, W I · req 0 → ITEM 0, W I · req 1 → ITEM 1, P 2/4, W I · req 1 → ITEM 1, W I · req 2 → ITEM 2, P 3/4, W I · req 2 → ITEM 2, W I · req 3 → ITEM 3, P 4/4, W F · req 3 → ITEM 3, W F · ack 0 → DONE 0"},
    {"L11", "보내기 4, ClearAll", "begin → COUNT 4, W T · req 0 → ITEM 0, P 1/4, W I · req 1 → ITEM 1, P 2/4, W I · req 2 → ITEM 2, P 3/4, W I · ack 8 → FAIL BadItem"},
    {"L13", "보내기 4, ClearAll", "begin → COUNT 4, W T · exp ×5 → COUNT 4, W T · exp → FAIL NoAnswer"},
    {"L14 L16", "보내기 4, ClearAll", "begin → COUNT 4, W T · req 0 → ITEM 0, P 1/4, W I · req 1 → ITEM 1, P 2/4, W I · req 2 → ITEM 2, P 3/4, W I · exp → FAIL Stalled"},
    {"L15", "보내기 4, Ack", "begin → COUNT 4, W T · req 0 → ITEM 0, P 1/4, W I · req 0 → ITEM 0, W I · req 1 → ITEM 1, P 2/4, W I · req 1 → ITEM 1, W I · req 2 → ITEM 2, P 3/4, W I · exp → FAIL Stalled"},
    {"L18", "보내기 4, ClearAll", "begin → COUNT 4, W T · req 0 → ITEM 0, P 1/4, W I · cancel → CLEAR, W T · req 1 → — · ack 0 → CANCELLED"},
    {"L19", "보내기 4, ClearAll", "begin → COUNT 4, W T · req 0 → ITEM 0, P 1/4, W I · cancel → CLEAR, W T · req 1 ×2 → — · exp → CLEAR, W T · ack 0 → CANCELLED"},
    {"L20", "보내기 4, Ack", "begin → COUNT 4, W T · req 0 → ITEM 0, P 1/4, W I · cancel → ACK 15, CANCELLED"},
    {"L21", "받기", "begin → LIST, W T · count 3 → REQ 0, W T · item 0 → P 1/3, REQ 1, W T · item 1 → P 2/3, REQ 2, W T · item 2 → P 3/3, ACK 0, DONE 0"},
    {"L22", "받기", "begin → LIST, W T · exp → LIST, W T · count 3 → REQ 0, W T · item 0 → P 1/3, REQ 1, W T · exp → REQ 1, W T · item 1 → P 2/3, REQ 2, W T · item 2 → P 3/3, ACK 0, DONE 0"},
    {"L23", "받기", "begin → LIST, W T · count 3 → REQ 0, W T · count 3 → — · item 0 → P 1/3, REQ 1, W T · item 0 → — · item 1 → P 2/3, REQ 2, W T · item 1 → — · item 2 → P 3/3, ACK 0, DONE 0"},
    {"L24", "받기", "begin → LIST, W T · ack 14 → ign 14 · exp → LIST, W T · ack 14 → ign 14 · exp → LIST, W T · ack 14 → ign 14 · exp → LIST, W T · ack 14 → ign 14 · exp → LIST, W T · ack 14 → ign 14 · exp → LIST, W T · ack 14 → ign 14 · ack 15 → ign 15 · exp → FAIL VehicleDenied"},
    {"L25", "받기", "begin → LIST, W T · req 3 → — · ack 14 → ign 14 · req 3 → — · exp → LIST, W T · ack 14 → ign 14 · req 3 → — · exp → LIST, W T · req 3 → — · ack 14 → ign 14 · req 3 → — · exp → LIST, W T · ack 14 → ign 14 · ack 15 → ign 15 · exp → LIST, W T · count 3 → REQ 0, W T · item 0 → P 1/3, REQ 1, W T · item 1 → P 2/3, REQ 2, W T · item 2 → P 3/3, ACK 0, DONE 0"},
    {"L26", "받기", "begin → LIST, W T · count 4 → REQ 0, W T · item 0 → P 1/4, REQ 1, W T · item 1 → P 2/4, REQ 2, W T · item 2 → P 3/4, REQ 3, W T · item 3 → P 4/4, ACK 0, DONE 0"},
};
}
class MissionProtocolLinksTest : public QObject {
    Q_OBJECT
private slots:
    void test_T9_links_data() { addRows(kLinks); }
    /** T9: 잃은 메시지·두 번 온 메시지·끊김·거부·취소의 링크 경우에서도 사건마다 같은 걸음이 나와요(§7.9.2 L1~L26). */
    void test_T9_links()
    {
        QFETCH(int, index);
        const LinkCase& c = kLinks[index];
        const QString start = QString::fromUtf8(c.start);
        const bool both = start.endsWith(QStringLiteral("둘 다"));
        for (const UploadCancel cancel : {UploadCancel::ClearAll, UploadCancel::Ack}) {
            MissionProtocol machine = both ? machineOf(start, cancel) : machineOf(start);
            const QString wrong = runSequence(machine, QString::fromUtf8(c.sequence));
            QVERIFY2(wrong.isEmpty(), qPrintable(wrong));
            if (!both) break;
        }
    }
};
QTEST_GUILESS_MAIN(MissionProtocolLinksTest)
#include "test_T9_mission_protocol_links.moc"
