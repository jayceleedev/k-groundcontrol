// [0.7.0 5.5 T9] specs/features/0.7.0-mission-code.md
// [0.7.0 7.9.1 T9] specs/features/0.7.0-mission-code.md
#include "test_T9_mission_protocol.h"
namespace {
struct StateCase { const char* name; const char* start; const char* sequence; int lastSeq; int items; };
// 7.9.1 상태 표(K11은 갈래가 있어 아래 시험이 따로 봐요). 끝 칸은 lastSeq()와 items()의 수예요.
const StateCase kStates[] = {
    {"K1", "보내기 3, ClearAll", "begin → COUNT 3, W T · req 0 → ITEM 0, P 1/3, W I · req 1 → ITEM 1, P 2/3, W I · req 2 → ITEM 2, P 3/3, W F · ack 0 #77 → DONE 77", 2, 3},
    {"K2", "보내기 1, Ack", "begin → COUNT 1, W T · req 0 → ITEM 0, P 1/1, W F · ack 0 #5 → DONE 5", 0, 1},
    {"K3", "보내기 3, ClearAll", "begin → COUNT 3, W T · req 2 → — · exp → COUNT 3, W T · req 0 → ITEM 0, P 1/3, W I", 0, 3},
    {"K4", "보내기 3, ClearAll", "begin → COUNT 3, W T · ack 3 → FAIL Unsupported", -1, 3},
    {"K5", "보내기 3, ClearAll", "begin → COUNT 3, W T · ack 4 → FAIL NoSpace", -1, 3},
    {"K6", "보내기 3, ClearAll", "begin → COUNT 3, W T · ack 5 → FAIL BadItem", -1, 3},
    {"K7", "보내기 3, ClearAll", "begin → COUNT 3, W T · ack 14 → FAIL VehicleDenied", -1, 3},
    {"K8", "보내기 3, ClearAll", "begin → COUNT 3, W T · ack 0 → ign 0 · ack 1 → ign 1 · ack 2 → ign 2 · ack 6 → ign 6 · ack 13 → ign 13 · ack 15 → ign 15 · count 3 → — · item 0 → — · req 0 → ITEM 0, P 1/3, W I", 0, 3},
    {"K9", "보내기 3, ClearAll", "begin → COUNT 3, W T · exp ×5 → COUNT 3, W T · exp → FAIL NoAnswer", -1, 3},
    {"K10", "보내기 3, ClearAll", "begin → COUNT 3, W T · req 0 → ITEM 0, P 1/3, W I · req 0 → ITEM 0, W I · req 1 → ITEM 1, P 2/3, W I · req 0 → ITEM 0, W I · req 3 → — · req -1 → — · ack 13 → ign 13 · ack 0 → ign 0 · req 2 → ITEM 2, P 3/3, W F", 2, 3},
    {"K12", "보내기 3, ClearAll", "begin → COUNT 3, W T · req 0 → ITEM 0, P 1/3, W I · exp → FAIL Stalled", 0, 3},
    {"K13", "보내기 3, ClearAll", "begin → COUNT 3, W T · req 0 → ITEM 0, P 1/3, W I · req 1 → ITEM 1, P 2/3, W I · req 2 → ITEM 2, P 3/3, W F · ack 13 → ign 13 · req 2 → ITEM 2, W F · req 1 → ITEM 1, W I · exp → UNKNOWN", 1, 3},
    {"K14", "보내기 3, ClearAll", "begin → COUNT 3, W T · req 0 → ITEM 0, P 1/3, W I · req 1 → ITEM 1, P 2/3, W I · req 2 → ITEM 2, P 3/3, W F · ack 1 → UNKNOWN", 2, 3},
    {"K15", "보내기 3, ClearAll", "begin → COUNT 3, W T · req 0 → ITEM 0, P 1/3, W I · req 1 → ITEM 1, P 2/3, W I · req 2 → ITEM 2, P 3/3, W F · ack 15 → UNKNOWN", 2, 3},
    {"K16", "보내기 3, ClearAll", "begin → COUNT 3, W T · req 0 → ITEM 0, P 1/3, W I · req 1 → ITEM 1, P 2/3, W I · req 2 → ITEM 2, P 3/3, W F · ack 8 → FAIL BadItem", 2, 3},
    {"K17", "보내기 3, ClearAll", "begin → COUNT 3, W T · req 0 → ITEM 0, P 1/3, W I · req 1 → ITEM 1, P 2/3, W I · req 2 → ITEM 2, P 3/3, W F · ack 14 → FAIL VehicleDenied", 2, 3},
    {"K18", "받기", "begin → LIST, W T · count 0 #5 → ACK 0, DONE 5", -1, 0},
    {"K19", "받기", "begin → LIST, W T · count 2 #9 → REQ 0, W T · item 1 → — · count 2 #9 → — · item 0 → P 1/2, REQ 1, W T · item 0 → — · item 1 → P 2/2, ACK 0, DONE 9", 1, 2},
    {"K20", "받기", "begin → LIST, W T · ack 14 → ign 14 · ack 0 → ign 0 · ack 1 → ign 1 · ack 15 → ign 15 · req 0 → — · item 0 → — · exp → LIST, W T · count 1 → REQ 0, W T · item 0 → P 1/1, ACK 0, DONE 0", 0, 1},
    {"K21", "받기", "begin → LIST, W T · ack 14 → ign 14 · exp ×5 → LIST, W T · exp → FAIL VehicleDenied", -1, 0},
    {"K22", "받기", "begin → LIST, W T · exp ×5 → LIST, W T · exp → FAIL NoAnswer", -1, 0},
    {"K23", "받기", "begin → LIST, W T · ack 3 → FAIL Unsupported", -1, 0},
    {"K24", "받기", "begin → LIST, W T · ack 4 → FAIL NoSpace", -1, 0},
    {"K25", "받기", "begin → LIST, W T · ack 5 → FAIL BadItem", -1, 0},
    {"K26", "받기", "begin → LIST, W T · count 2 → REQ 0, W T · ack 0 → ign 0 · ack 13 → ign 13 · ack 15 → ign 15 · ack 1 → FAIL VehicleError", 0, 0},
    {"K27", "받기", "begin → LIST, W T · count 2 → REQ 0, W T · ack 14 → FAIL VehicleDenied", 0, 0},
    {"K28", "받기", "begin → LIST, W T · ack 14 → ign 14 · exp ×2 → LIST, W T · count 2 → REQ 0, W T · exp ×2 → REQ 0, W T · item 0 → P 1/2, REQ 1, W T · exp ×5 → REQ 1, W T · exp → FAIL NoAnswer", 1, 1},
    {"K29", "지우기", "begin → CLEAR, W T · ack 13 → ign 13 · ack 15 → ign 15 · req 0 → — · count 1 → — · item 0 → — · cancel → — · ack 0 #3 → DONE 3", -1, 0},
    {"K30", "지우기", "begin → CLEAR, W T · ack 1 → FAIL VehicleError", -1, 0},
    {"K31", "지우기", "begin → CLEAR, W T · exp ×5 → CLEAR, W T · exp → FAIL NoAnswer", -1, 0},
    {"K32", "보내기 3, ClearAll", "begin → COUNT 3, W T · cancel → CLEAR, W T · cancel → — · ack 13 → ign 13 · ack 8 → ign 8 · req 1 → — · ack 0 → CANCELLED", -1, 3},
    {"K33", "보내기 3, ClearAll", "begin → COUNT 3, W T · req 0 → ITEM 0, P 1/3, W I · cancel → CLEAR, W T · ack 1 → CANCELLED", 0, 3},
    {"K34", "보내기 3, ClearAll", "begin → COUNT 3, W T · exp ×3 → COUNT 3, W T · cancel → CLEAR, W T · exp ×5 → CLEAR, W T · exp → CANCELLED", -1, 3},
    {"K35", "보내기 3, ClearAll", "begin → COUNT 3, W T · req 0 → ITEM 0, P 1/3, W I · req 1 → ITEM 1, P 2/3, W I · req 2 → ITEM 2, P 3/3, W F · cancel → CLEAR, W T · ack 15 → ign 15 · ack 0 → CANCELLED", 2, 3},
    {"K36", "보내기 3, Ack", "begin → COUNT 3, W T · cancel → ACK 15, CANCELLED", -1, 3},
    {"K37", "보내기 3, Ack", "begin → COUNT 3, W T · req 0 → ITEM 0, P 1/3, W I · cancel → ACK 15, CANCELLED", 0, 3},
    {"K38", "보내기 3, Ack", "begin → COUNT 3, W T · req 0 → ITEM 0, P 1/3, W I · req 1 → ITEM 1, P 2/3, W I · req 2 → ITEM 2, P 3/3, W F · cancel → ACK 15, CANCELLED", 2, 3},
    {"K39", "받기", "begin → LIST, W T · cancel → ACK 15, CANCELLED", -1, 0},
    {"K40", "받기", "begin → LIST, W T · count 2 → REQ 0, W T · item 0 → P 1/2, REQ 1, W T · cancel → ACK 15, CANCELLED", 1, 1},
    // 표에 없는 규칙: COUNT가 오면 되풀이 셈이 0부터라 LIST를 세 번 되풀이한 뒤에도 같은 REQ를 5번까지 보내요(§5.5 P19·P28).
    {"P19-retries", "받기", "begin → LIST, W T · exp ×3 → LIST, W T · count 2 → REQ 0, W T · exp ×5 → REQ 0, W T · exp → FAIL NoAnswer", 0, 0},
    {"K41", "보내기 3, ClearAll", "req 0 → — · ack 3 → — · exp → — · cancel → — · begin → COUNT 3, W T · begin → — · req 0 → ITEM 0, P 1/3, W I · req 1 → ITEM 1, P 2/3, W I · req 2 → ITEM 2, P 3/3, W F · ack 0 #1 → DONE 1 · req 2 → — · ack 0 → — · exp → — · cancel → — · count 1 → — · item 0 → — · begin → —", 2, 3},
};
// K11: 둘째 항목을 보낸 뒤 ACK 값마다의 끝이에요.
const std::pair<int, const char*> kItemAcks[] = {
    {1, "FAIL VehicleError"}, {2, "FAIL Unsupported"}, {3, "FAIL Unsupported"}, {4, "FAIL NoSpace"}, {5, "FAIL BadItem"},
    {8, "FAIL BadItem"}, {12, "FAIL BadItem"}, {14, "FAIL VehicleDenied"}, {15, "FAIL VehicleCancelled"}, {16, "FAIL VehicleError"},
};
}
class MissionProtocolTest : public QObject {
    Q_OBJECT
private slots:
    void test_T9_states_data() { addRows(kStates); }
    /** T9: 전송 기계의 상태 표 — 사건마다 나온 걸음이 그 차례 그대로, 그것뿐이고 끝의 lastSeq·항목 수가 맞아요(P1~P40, §7.9.1). */
    void test_T9_states()
    {
        QFETCH(int, index);
        const StateCase& c = kStates[index];
        MissionProtocol machine = machineOf(QString::fromUtf8(c.start));
        const QString wrong = runSequence(machine, QString::fromUtf8(c.sequence));
        QVERIFY2(wrong.isEmpty(), qPrintable(wrong));
        QCOMPARE(machine.lastSeq(), c.lastSeq);
        QCOMPARE(int(machine.items().size()), c.items);
    }
    /** T9: 항목을 보내는 중의 ACK 값마다 오류 — 1·16 이상 기체 오류, 2·3 지원 안 함, 4 저장 한도, 5~12 항목 거부, 14 다른 지상국, 15 기체 취소(P11, §7.9.1 K11). */
    void test_T9_item_acks()
    {
        for (const auto& [result, want] : kItemAcks) {
            MissionProtocol machine = machineOf(QStringLiteral("보내기 3, ClearAll"));
            const QString wrong = runSequence(machine, QStringLiteral(
                "begin → COUNT 3, W T · req 0 → ITEM 0, P 1/3, W I · req 1 → ITEM 1, P 2/3, W I"));
            QVERIFY2(wrong.isEmpty(), qPrintable(wrong));
            QCOMPARE(stepsText(machine.ack(result, 0)), QString::fromLatin1(want));
            QCOMPARE(machine.lastSeq(), 1);
            QCOMPARE(int(machine.items().size()), 3);
        }
    }
};
QTEST_GUILESS_MAIN(MissionProtocolTest)
#include "test_T9_mission_protocol.moc"
