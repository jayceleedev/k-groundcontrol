// [0.7.0 7.13 T13] specs/features/0.7.0-mission-code.md
#include "MissionText.h"
#include <kgc/mission/Errors.h>
#include <kgc/vehicle/command/Errors.h>
#include <QtTest>
namespace {
using kgc::mission::MissionError;
using kgc::vehicle::command::StepError;
// 실패 글 표의 한 줄이에요: 값, 이름, 줄 4의 글, 줄 0의 글.
struct FailureCase { MissionError value; const char* name; const char* row4; const char* row0; };
const FailureCase kFailures[] = {
    {MissionError::NoLink, "NoLink", "기체 연결 없음", "기체 연결 없음"},
    {MissionError::Gone, "Gone", "기체 사라짐", "기체 사라짐"},
    {MissionError::ClassUnknown, "ClassUnknown", "기체 종류 아직 모름", "기체 종류 아직 모름"},
    {MissionError::Busy, "Busy", "다른 전송이나 명령 진행 중", "다른 전송이나 명령 진행 중"},
    {MissionError::InMission, "InMission", "미션 진행 중", "미션 진행 중"},
    {MissionError::PolicyDenied, "PolicyDenied", "현재 이 명령 전송 불가", "현재 이 명령 전송 불가"},
    {MissionError::NotReady, "NotReady", "현재 불가", "현재 불가"},
    {MissionError::LockedItem, "LockedItem", "4번 패턴 항목 보내기 불가", "패턴 항목 보내기 불가"},
    {MissionError::NoTakeoffPoint, "NoTakeoffPoint", "이륙 위치 모름", "이륙 위치 모름"},
    {MissionError::NoPosition, "NoPosition", "4번 항목에 위치 또는 고도 없음", "?번 항목에 위치 또는 고도 없음"},
    {MissionError::JumpTarget, "JumpTarget", "4번 항목: 점프 대상 없음", "?번 항목: 점프 대상 없음"},
    {MissionError::NoAnswer, "NoAnswer", "기체 응답 없음", "기체 응답 없음"},
    {MissionError::Stalled, "Stalled", "기체의 항목 요청 멈춤", "기체의 항목 요청 멈춤"},
    {MissionError::VehicleDenied, "VehicleDenied", "기체가 다른 지상국과 작업 중", "기체가 다른 지상국과 작업 중"},
    {MissionError::NoSpace, "NoSpace", "기체 저장 한도 초과", "기체 저장 한도 초과"},
    {MissionError::Unsupported, "Unsupported", "4번은 기체가 지원하지 않는 항목", "기체가 지원하지 않는 항목 있음"},
    {MissionError::BadItem, "BadItem", "기체가 4번 항목 거부", "기체가 항목 거부"},
    {MissionError::VehicleError, "VehicleError", "기체 오류", "기체 오류"},
    {MissionError::VehicleCancelled, "VehicleCancelled", "기체가 취소", "기체가 취소"},
    {MissionError::DifferentAfterSend, "DifferentAfterSend", "기체에 다른 미션이 저장됨", "기체에 다른 미션이 저장됨"},
    {MissionError::SeqNotChanged, "SeqNotChanged", "해당 항목으로 전환 안 됨", "해당 항목으로 전환 안 됨"},
    {MissionError::FileOpen, "FileOpen", "파일 없음 또는 접근 불가", "파일 없음 또는 접근 불가"},
    {MissionError::FileNotPlan, "FileNotPlan", "미션 파일이 아님", "미션 파일이 아님"},
    {MissionError::FileVersion, "FileVersion", "더 새 버전의 파일", "더 새 버전의 파일"},
    {MissionError::FileItem, "FileItem", "4번 항목 읽기 불가", "?번 항목 읽기 불가"},
    {MissionError::FileJump, "FileJump", "4번 항목: 점프 대상 없음", "?번 항목: 점프 대상 없음"},
    {MissionError::FileWrite, "FileWrite", "폴더 없음, 저장 공간 부족 또는 쓰기 금지", "폴더 없음, 저장 공간 부족 또는 쓰기 금지"},
};
// 단계 오류 표의 한 줄이에요(기능 스펙 §7.3): 값, 이름, 글.
struct StepCase { StepError value; const char* name; const char* text; };
const StepCase kSteps[] = {
    {StepError::NoLink, "NoLink", "기체 연결 없음"},
    {StepError::NoAck, "NoAck", "기체 응답 없음"},
    {StepError::Denied, "Denied", "기체가 거부"},
    {StepError::Unsupported, "Unsupported", "기체가 지원하지 않는 명령"},
    {StepError::TemporarilyRejected, "TemporarilyRejected", "기체가 현재 수락 불가"},
    {StepError::Failed, "Failed", "기체에서 실행 안 됨"},
    {StepError::ModeNotChanged, "ModeNotChanged", "기체 모드 변경 안 됨"},
    {StepError::ArmNotChanged, "ArmNotChanged", "기체 시동 상태 변경 안 됨"},
    {StepError::Preempted, "Preempted", "시동 끄기 또는 비상 정지로 중단"},
    {StepError::Gone, "Gone", "기체 사라짐"},
};
// 다른 모듈의 코드예요(kgc::fly의 번호 114).
const kgc::app::errors::ErrorCode kOtherModule{kgc::app::errors::ModuleId{114}, 1};
template <typename Row, std::size_t Count>
void addRows(const Row (&rows)[Count])
{
    QTest::addColumn<int>("index");
    for (std::size_t i = 0; i < Count; ++i) QTest::newRow(rows[i].name) << int(i);
}
}
class MissionTextErrorsTest : public QObject {
    Q_OBJECT
private slots:
    void test_T13_failure_text_data() { addRows(kFailures); }
    /** T13: 미션 오류 글은 줄 번호를 넣고, 줄을 모르면 번호 없는 글이나 "?"이며 errorText는 줄 0의 글이에요(§7.13 failureText·errorText). */
    void test_T13_failure_text()
    {
        QFETCH(int, index);
        const FailureCase& c = kFailures[index];
        const auto code = kgc::mission::make(c.value);
        QCOMPARE(kgc::mission::failureText(code, 4), QString::fromUtf8(c.row4));
        QCOMPARE(kgc::mission::failureText(code, 0), QString::fromUtf8(c.row0));
        QCOMPARE(kgc::mission::errorText(code), QString::fromUtf8(c.row0));
        QVERIFY(!kgc::mission::errorText(code).isEmpty());
        QCOMPARE(kgc::mission::missionErrorName(code), QString::fromLatin1(c.name));
    }
    void test_T13_step_text_data() { addRows(kSteps); }
    /** T13: 단계 오류는 vehicle/command의 글(기능 스펙 §7.3)과 열거 이름을 그대로 써요(§7.13 failureText·missionErrorName). */
    void test_T13_step_text()
    {
        QFETCH(int, index);
        const StepCase& c = kSteps[index];
        const auto code = kgc::vehicle::command::make(c.value);
        QCOMPARE(kgc::mission::failureText(code, 4), QString::fromUtf8(c.text));
        QCOMPARE(kgc::mission::failureText(code, 0), QString::fromUtf8(c.text));
        QCOMPARE(kgc::mission::errorText(code), QString::fromUtf8(c.text));
        QCOMPARE(kgc::mission::missionErrorName(code), QString::fromLatin1(c.name));
    }
    /** T13: 다른 모듈의 코드는 글도 이름도 빈 글이에요(§7.13). */
    void test_T13_other_module()
    {
        QCOMPARE(kgc::mission::failureText(kOtherModule, 4), QString());
        QCOMPARE(kgc::mission::errorText(kOtherModule), QString());
        QCOMPARE(kgc::mission::missionErrorName(kOtherModule), QString());
    }
};
QTEST_GUILESS_MAIN(MissionTextErrorsTest)
#include "test_T13_mission_text_errors.moc"
