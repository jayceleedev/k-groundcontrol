// [0.8.0 2.10 10.B] specs/features/0.8.0-addon-code.md
// [0.8.0 B10 10.B] specs/features/0.8.0-addon-code.md
// [0.8.0 B10] specs/features/0.8.0-addon-code.md
// [0.7.0 7.1.3 B4] specs/features/0.7.0-mission-code.md
// [0.5.0 T11] specs/features/0.5.0-map.md
// [0.2.0 T5] specs/features/0.2.0-fcflash.md
#include <kgc/vehicle/safety/ArmedPolicy.h>
#include <QtTest>
using kgc::app::job::OperationKind;
using kgc::vehicle::safety::Decision;
using kgc::vehicle::safety::decide;
class ArmedPolicyTest : public QObject {
    Q_OBJECT
private slots:
    /** T5: BASE §9.2 표의 Deny 행은 시동 중에 전부 거부해요. [0.8.0 B10] 플러그인 설치·업데이트·되돌리기·지우기(AddonInstall)도요. */
    void test_T5_deny_rows()
    {
        for (const auto kind : {OperationKind::SetupPage, OperationKind::FcFlash, OperationKind::EscFlash,
                                OperationKind::ElrsFlash, OperationKind::TrackerFlash, OperationKind::EscConfig,
                                OperationKind::ElrsConfig, OperationKind::AiWrite, OperationKind::ParamBulk,
                                OperationKind::LayoutWrite, OperationKind::MotorTest, OperationKind::AddonInstall})
            QCOMPARE(decide(kind, true), Decision::Deny);
    }
    /** T5: BASE §9.2 표의 경고 행은 시동 중에 길게 눌러 확인이에요. */
    void test_T5_warning_rows()
    {
        for (const auto kind : {OperationKind::ParamSingle, OperationKind::Tuning, OperationKind::Autotune})
            QCOMPARE(decide(kind, true), Decision::AllowWithWarning);
    }
    /** T5: BASE §9.2 표의 나머지 행은 시동 중에도 허용이에요. [0.5.0 T11] 지도 영역 받기(MapDownload)도 여기에 들어요. [0.7.0 B4] 미션 보내기·지우기(MissionWrite)도요.
     *  [0.8.0 B10] 플러그인의 명령·원시 메시지(AddonCommand)도요. */
    void test_T5_allow_rows()
    {
        for (const auto kind : {OperationKind::TrackerConfig, OperationKind::TrackerCalib, OperationKind::TrackerManual,
                                OperationKind::FlyAction, OperationKind::MissionStartStop, OperationKind::Read,
                                OperationKind::MapDownload, OperationKind::MissionWrite, OperationKind::AddonCommand})
            QCOMPARE(decide(kind, true), Decision::Allow);
    }
    /** T5: 시동이 아니면 어떤 작업도 허용이에요. Deny 행으로 판정이 armed를 보는지도 확인해요. */
    void test_T5_not_armed_allows_all()
    {
        for (const auto kind : {OperationKind::SetupPage, OperationKind::FcFlash, OperationKind::EscFlash,
                                OperationKind::ElrsFlash, OperationKind::TrackerFlash, OperationKind::EscConfig,
                                OperationKind::ElrsConfig, OperationKind::AiWrite, OperationKind::ParamBulk,
                                OperationKind::LayoutWrite, OperationKind::MotorTest, OperationKind::ParamSingle,
                                OperationKind::Tuning, OperationKind::Autotune, OperationKind::TrackerConfig,
                                OperationKind::TrackerCalib, OperationKind::TrackerManual, OperationKind::FlyAction,
                                OperationKind::MissionStartStop, OperationKind::Read, OperationKind::MapDownload,
                                OperationKind::MissionWrite, OperationKind::AddonCommand, OperationKind::AddonInstall})
            QCOMPARE(decide(kind, false), Decision::Allow);
        QVERIFY(decide(OperationKind::FcFlash, true) != decide(OperationKind::FcFlash, false));
    }
    /** B10: 작업 종류는 끝에만 더해요(앞 값의 번호가 바뀌지 않게) — MissionWrite 21, AddonCommand 22, AddonInstall 23, ParamSingle 11. */
    void test_B10_kind_numbers()
    {
        QCOMPARE(static_cast<int>(OperationKind::ParamSingle), 11);
        QCOMPARE(static_cast<int>(OperationKind::MissionWrite), 21);
        QCOMPARE(static_cast<int>(OperationKind::AddonCommand), 22);
        QCOMPARE(static_cast<int>(OperationKind::AddonInstall), 23);
    }
};
QTEST_APPLESS_MAIN(ArmedPolicyTest)
#include "test_armed_policy.moc"
