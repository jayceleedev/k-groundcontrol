// [0.8.0 T23] specs/features/0.8.0-addon-code.md
#include "ParamValue.h"
#include <kgc/comm/mavlink/Mavlink.h>
#include <kgc/params/Errors.h>
#include <QtTest>
#include <limits>
#include <optional>
using kgc::params::ParamError;
using kgc::params::SingleWriteFacts;
using kgc::params::singleWriteRefusal;
Q_DECLARE_METATYPE(std::optional<ParamError>)
class ParamSingleTest : public QObject {
    Q_OBJECT
private slots:
    void test_T23_single_write_refusal_data()
    {
        const double nan = std::numeric_limits<double>::quiet_NaN();
        const double inf = std::numeric_limits<double>::infinity();
        const std::optional<ParamError> write = std::nullopt;
        QTest::addColumn<bool>("panelJob");
        QTest::addColumn<bool>("singleRunning");
        QTest::addColumn<bool>("known");
        QTest::addColumn<bool>("pending");
        QTest::addColumn<bool>("readOnly");
        QTest::addColumn<int>("type");
        QTest::addColumn<double>("value");
        QTest::addColumn<std::optional<ParamError>>("expected");
        const int real32 = MAV_PARAM_TYPE_REAL32, real64 = MAV_PARAM_TYPE_REAL64, int8 = MAV_PARAM_TYPE_INT8;
        const int uint8 = MAV_PARAM_TYPE_UINT8, int32 = MAV_PARAM_TYPE_INT32, uint16 = MAV_PARAM_TYPE_UINT16;
        QTest::newRow("W1") << false << false << true << false << false << real32 << 15.5 << write;
        QTest::newRow("W2") << true << false << true << false << false << real32 << 15.5 << std::optional(ParamError::Busy);
        QTest::newRow("W3") << false << true << true << false << false << real32 << 15.5 << std::optional(ParamError::Busy);
        QTest::newRow("W4") << false << false << true << true << false << real32 << 15.5 << std::optional(ParamError::Busy);
        QTest::newRow("W5") << true << false << false << false << false << real32 << 15.5 << std::optional(ParamError::Busy);
        QTest::newRow("W6") << false << false << false << false << false << real32 << 15.5 << std::optional(ParamError::NotFound);
        QTest::newRow("W7") << false << false << true << false << true << real32 << 15.5 << std::optional(ParamError::ReadOnly);
        QTest::newRow("W8") << false << false << true << false << true << real32 << nan << std::optional(ParamError::ReadOnly);
        QTest::newRow("W9") << false << false << true << false << false << real32 << nan << std::optional(ParamError::NotANumber);
        QTest::newRow("W10") << false << false << true << false << false << real64 << inf << std::optional(ParamError::NotANumber);
        QTest::newRow("W11") << false << false << true << false << false << int8 << 1.5 << std::optional(ParamError::NotInteger);
        QTest::newRow("W12") << false << false << true << false << false << int8 << 128.0 << std::optional(ParamError::TypeLimit);
        QTest::newRow("W13") << false << false << true << false << false << int8 << -128.0 << write;
        QTest::newRow("W14") << false << false << true << false << false << uint8 << -1.0 << std::optional(ParamError::TypeLimit);
        QTest::newRow("W15") << false << false << true << false << false << int32 << 2147483647.0 << write;
        QTest::newRow("W16") << false << false << true << false << false << real32 << 1e39 << std::optional(ParamError::TypeLimit);
        QTest::newRow("W17") << false << false << true << false << false << real64 << 1e39 << write;
        QTest::newRow("W18") << false << false << true << false << false << uint16 << 65535.0 << write;
        QTest::newRow("W19") << false << false << true << false << false << uint16 << 65536.0 << std::optional(ParamError::TypeLimit);
    }
    /** T23: 플러그인의 한 개 쓰기는 이 차례로 거절해요 — 패널 Job·다른 한 개 쓰기·그 이름의 대기값이면 Busy(모르는 이름보다도 앞),
     *  행이 없으면 NotFound, 읽기 전용이면 ReadOnly(NaN보다 앞), NaN·무한대면 NotANumber(REAL64도), 그다음 형 검사(소수 NotInteger,
     *  범위 밖과 REAL32의 float 무한대 TypeLimit)예요. 쓸 수 있으면 nullopt예요(표 §10.23 W1~W19). */
    void test_T23_single_write_refusal()
    {
        QFETCH(bool, panelJob);
        QFETCH(bool, singleRunning);
        QFETCH(bool, known);
        QFETCH(bool, pending);
        QFETCH(bool, readOnly);
        QFETCH(int, type);
        QFETCH(double, value);
        QFETCH(std::optional<ParamError>, expected);
        const SingleWriteFacts facts{panelJob, singleRunning, known, pending, readOnly, static_cast<std::uint8_t>(type)};
        QCOMPARE(singleWriteRefusal(facts, value), expected);
    }
};
QTEST_APPLESS_MAIN(ParamSingleTest)
#include "test_T23_param_single.moc"
