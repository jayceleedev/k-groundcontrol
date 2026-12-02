// [0.7.0 7.11.3 T11] specs/features/0.7.0-mission-code.md
#include "test_T4_mission_rows.h"
#include "MissionReadiness.h"
using kgc::mission::MissionError;
using kgc::mission::TransferInput;
using kgc::mission::readBlock;
using kgc::mission::writeBlock;
namespace {
// 바탕(링크·종류 참, 나머지 거짓)에서 바꾼 칸과 두 판정이에요.
struct BlockCase { const char* name; TransferInput input; std::optional<MissionError> write; std::optional<MissionError> read; };
//                                        linkOk classKnown busy armed inMissionMode denied
const BlockCase kBlocks[] = {
    {"X1", {false, false, true, true, true, true}, MissionError::NoLink, MissionError::NoLink},
    {"X2", {true, false, true, true, true, true}, MissionError::ClassUnknown, MissionError::ClassUnknown},
    {"X3", {true, true, true, true, true, true}, MissionError::Busy, MissionError::Busy},
    {"X4 X5", {true, true, false, true, true, true}, MissionError::InMission, MissionError::PolicyDenied},
    {"X4", {true, true, false, true, true, false}, MissionError::InMission, std::nullopt},
    {"X4 armed", {true, true, false, true, false, false}, std::nullopt, std::nullopt},
    {"X4 mode", {true, true, false, false, true, false}, std::nullopt, std::nullopt},
    {"X5", {true, true, false, false, false, true}, MissionError::PolicyDenied, MissionError::PolicyDenied},
    {"base", {true, true, false, false, false, false}, std::nullopt, std::nullopt},
};
}
class MissionReadinessTest : public QObject {
    Q_OBJECT
private slots:
    void test_T11_transfer_blocks_data() { addRows(kBlocks); }
    /** T11: 보내기·지우기와 받기를 막는 까닭은 링크 → 종류 → 바쁨 → (보내기만) 시동 걸린 미션 모드 → 정책 차례로 처음 맞는 것이에요(X1~X5, §7.11.3). */
    void test_T11_transfer_blocks()
    {
        QFETCH(int, index);
        const BlockCase& c = kBlocks[index];
        QCOMPARE(writeBlock(c.input), c.write);
        QCOMPARE(readBlock(c.input), c.read);
    }
};
QTEST_GUILESS_MAIN(MissionReadinessTest)
#include "test_T11_mission_readiness.moc"
