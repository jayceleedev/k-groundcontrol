// [0.8.0 T20] specs/features/0.8.0-addon-code.md
// [0.8.0 T20] specs/features/0.8.0-addon-code.md
#include "AddonLook.h"
#include <QtTest>
using namespace kgc::addon;
using S = PluginState;
using U = Unusable;
namespace {
PluginFacts facts(PluginState state, Unusable reason = U::None, const QString& needApi = {}, int sinceLoad = 0, bool hasPanel = true)
{
    PluginFacts f;
    f.state = state;
    f.reason = reason;
    f.needApi = needApi;
    f.problemsSinceLoad = sinceLoad;
    f.hasPanel = hasPanel;
    return f;
}
// 단추 열둘을 표의 꼴(1 = 참)로 써요.
QString buttonBits(const RowButtons& b)
{
    QString bits;
    for (bool on : {b.canMoveUp, b.canMoveDown, b.showSwitch, b.canSwitch, b.showCheckUpdate, b.canCheckUpdate, b.showUpdate,
                    b.canUpdate, b.canRemove, b.showRollback, b.canRollback, b.canCopyProblems})
        bits += on ? '1' : '0';
    return bits;
}
}
class AddonLookTest : public QObject {
    Q_OBJECT
private slots:
    void test_T20_entry_look_data();
    void test_T20_entry_look();
    void test_T20_row_look_data();
    void test_T20_row_look();
    void test_T20_row_buttons_data();
    void test_T20_row_buttons();
    void test_T20_reason_text_data();
    void test_T20_reason_text();
    void test_T20_compatibility_text_data();
    void test_T20_compatibility_text();
    void test_T20_problem_line_data();
    void test_T20_problem_line();
    void test_T20_plugin_toast_text_data();
    void test_T20_plugin_toast_text();
    void test_T20_copy_source_data();
    void test_T20_copy_source();
};

void AddonLookTest::test_T20_entry_look_data()
{
    QTest::addColumn<PluginFacts>("facts");
    QTest::addColumn<QString>("statusText");
    QTest::addColumn<QString>("statusKind");
    QTest::addColumn<bool>("enabled");
    QTest::addColumn<bool>("hasItem");
    QTest::newRow("V1") << facts(S::Ready) << "" << "" << true << true;
    QTest::newRow("V2") << facts(S::Running) << "" << "" << true << true;
    QTest::newRow("V3") << facts(S::Ready, U::None, {}, 0, false) << "" << "" << true << false;
    QTest::newRow("V4") << facts(S::Running, U::None, {}, 2) << QStringLiteral(u"오류") << "error" << true << true;
    QTest::newRow("V5") << facts(S::Ready, U::None, {}, 1, false) << QStringLiteral(u"오류") << "error" << true << false;
    QTest::newRow("V6") << facts(S::Stopped) << QStringLiteral(u"멈춤") << "error" << true << true;
    QTest::newRow("V7") << facts(S::Stopped, U::None, {}, 3, false) << QStringLiteral(u"멈춤") << "error" << true << false;
    QTest::newRow("V8") << facts(S::Off) << QStringLiteral(u"꺼짐") << "dim" << false << false;
    QTest::newRow("V9") << facts(S::Off, U::None, {}, 4) << QStringLiteral(u"꺼짐") << "dim" << false << false;
    QTest::newRow("V10") << facts(S::Incompatible, U::None, "2.0") << QStringLiteral(u"API 2.0 필요") << "dim" << false << false;
    QTest::newRow("V11") << facts(S::Incompatible, U::None, "1.10") << QStringLiteral(u"API 1.10 필요") << "dim" << false << false;
    QTest::newRow("V12") << facts(S::NotLoaded) << QStringLiteral(u"불러오기 안 됨") << "dim" << false << false;
    QTest::newRow("V13") << facts(S::Updating) << QStringLiteral(u"업데이트 중") << "dim" << false << false;
    QTest::newRow("V14") << facts(S::RollingBack) << QStringLiteral(u"되돌리는 중") << "dim" << false << false;
    QTest::newRow("V15") << facts(S::Removing) << QStringLiteral(u"지우는 중") << "dim" << false << false;
    QTest::newRow("V16") << facts(S::Invalid, U::BadManifest, "2.0") << QStringLiteral(u"plugin.json 오류") << "dim" << false << false;
    QTest::newRow("V17") << facts(S::Invalid, U::MissingFile, "2.0") << QStringLiteral(u"파일 없음") << "dim" << false << false;
    QTest::newRow("V18") << facts(S::Invalid, U::FolderMismatch, "2.0") << QStringLiteral(u"폴더 이름과 id 다름") << "dim" << false << false;
    QTest::newRow("V19") << facts(S::Invalid, U::NativeCode, "2.0") << QStringLiteral(u"네이티브 코드") << "dim" << false << false;
    QTest::newRow("V20") << facts(S::Invalid, U::Link, "2.0") << QStringLiteral(u"링크 포함") << "dim" << false << false;
    QTest::newRow("V21") << facts(S::Invalid, U::Incompatible, "2.0") << QStringLiteral(u"API 2.0 필요") << "dim" << false << false;
}

/** T20: 좌 항목의 칩 글·종류·누를 수 있음·패널 자리는 상태 차례(사유 → 꺼짐 → 불러오기 안 됨 → 작업 중 → 멈춤 → 이번 문제)로
 *  정해요(V1~V21; 번역기가 없어 한국어 원문). */
void AddonLookTest::test_T20_entry_look()
{
    QFETCH(PluginFacts, facts);
    QFETCH(QString, statusText);
    QFETCH(QString, statusKind);
    QFETCH(bool, enabled);
    QFETCH(bool, hasItem);
    const EntryLook look = entryLook(facts);
    QCOMPARE(look.statusText, statusText);
    QCOMPARE(look.statusKind, statusKind);
    QCOMPARE(look.enabled, enabled);
    QCOMPARE(look.hasItem, hasItem);
}

void AddonLookTest::test_T20_row_look_data()
{
    QTest::addColumn<PluginFacts>("facts");
    QTest::addColumn<QString>("chipText");
    QTest::addColumn<QString>("chipLevel");
    QTest::addColumn<bool>("dim");
    QTest::addColumn<QString>("updateText");
    // 업데이트 확인 결과(0.8.2)를 더한 사실이에요.
    const auto checked = [](PluginFacts f, UpdateState check, const char* available = "") {
        f.check = check;
        f.availableVersion = QString::fromLatin1(available);
        return f;
    };
    QTest::newRow("V22") << facts(S::Ready) << QStringLiteral(u"정상") << "ok" << false << "";
    QTest::newRow("V23") << facts(S::Running, U::None, {}, 2) << QStringLiteral(u"오류 2") << "danger" << false << "";
    QTest::newRow("V24") << facts(S::Stopped, U::None, {}, 5) << QStringLiteral(u"멈춤") << "danger" << false << "";
    QTest::newRow("V25") << facts(S::Off) << QStringLiteral(u"꺼짐") << "idle" << true << "";
    QTest::newRow("V26") << facts(S::NotLoaded) << QStringLiteral(u"불러오기 안 됨") << "idle" << false << "";
    QTest::newRow("V27") << facts(S::Incompatible, U::None, "2.0") << QStringLiteral(u"API 2.0 필요") << "warn" << true << "";
    QTest::newRow("V28") << facts(S::Updating) << QStringLiteral(u"업데이트 중") << "info" << true << "";
    QTest::newRow("V29") << facts(S::RollingBack) << QStringLiteral(u"되돌리는 중") << "info" << true << "";
    QTest::newRow("V30") << facts(S::Removing) << QStringLiteral(u"지우는 중") << "info" << true << "";
    QTest::newRow("V31") << checked(facts(S::Ready), UpdateState::Available, "2.1.0") << QStringLiteral(u"2.1.0 있음") << "info" << false
                         << "";
    QTest::newRow("V32") << checked(facts(S::Running, U::None, {}, 1), UpdateState::Available, "2.1.0") << QStringLiteral(u"오류 1")
                         << "danger" << false << "";
    QTest::newRow("V33") << checked(facts(S::Ready), UpdateState::UpToDate) << QStringLiteral(u"정상") << "ok" << false
                         << QStringLiteral(u"최신");
    QTest::newRow("V34") << checked(facts(S::Ready), UpdateState::Failed) << QStringLiteral(u"정상") << "ok" << false
                         << QStringLiteral(u"확인 실패");
    QTest::newRow("V35") << checked(facts(S::Ready), UpdateState::DifferentId) << QStringLiteral(u"정상") << "ok" << false
                         << QStringLiteral(u"확인 실패: id 불일치");
    QTest::newRow("V36") << checked(facts(S::Ready), UpdateState::Checking) << QStringLiteral(u"정상") << "ok" << false << "";
    QTest::newRow("V37") << checked(facts(S::Incompatible, U::None, "2.0"), UpdateState::Available, "3.1.0")
                         << QStringLiteral(u"API 2.0 필요") << "warn" << true << "";
    QTest::newRow("V38") << facts(S::Invalid, U::BadManifest) << QStringLiteral(u"plugin.json 오류") << "warn" << true << "";
    QTest::newRow("V39") << facts(S::Invalid, U::MissingFile) << QStringLiteral(u"파일 없음") << "warn" << true << "";
    QTest::newRow("V40") << facts(S::Invalid, U::FolderMismatch) << QStringLiteral(u"폴더 이름과 id 다름") << "warn" << true << "";
    QTest::newRow("V41") << facts(S::Invalid, U::NativeCode) << QStringLiteral(u"네이티브 코드") << "warn" << true << "";
    QTest::newRow("V42") << facts(S::Invalid, U::Link) << QStringLiteral(u"링크 포함") << "warn" << true << "";
}

/** T20: 앱 설정 줄의 칩 글·수준과 흐림은 작업 중 → 사유 → 호환 안 됨 → 꺼짐 → 불러오기 안 됨 → 멈춤 → 문제 수 → 새 버전 있음 →
 *  정상 차례로 정하고, 업데이트 확인 글은 최신·확인 실패·id 불일치일 때만 있어요(확인 중과 새 버전 있음은 빈 글; V22~V42). */
void AddonLookTest::test_T20_row_look()
{
    QFETCH(PluginFacts, facts);
    QFETCH(QString, chipText);
    QFETCH(QString, chipLevel);
    QFETCH(bool, dim);
    QFETCH(QString, updateText);
    const RowLook look = rowLook(facts);
    QCOMPARE(look.chipText, chipText);
    QCOMPARE(look.chipLevel, chipLevel);
    QCOMPARE(look.dim, dim);
    QCOMPARE(look.updateText, updateText);
}

void AddonLookTest::test_T20_row_buttons_data()
{
    QTest::addColumn<PluginFacts>("facts");
    QTest::addColumn<RowContext>("context");
    QTest::addColumn<QString>("bits");
    QTest::addColumn<QString>("hint");
    // 표의 한 줄(state fromGithub check previousKept problemsKept index/count pluginsEnabled armed jobRunning)을 입력으로 옮겨요.
    struct Row {
        PluginState state; bool fromGithub; UpdateState check; bool previousKept; int kept; int index; int count;
        bool enabled; bool armed; bool job; bool locked = false;
    };
    const auto add = [](const char* id, const Row& r, const char* bits, const QString& hint) {
        PluginFacts f = facts(r.state);
        f.fromGithub = r.fromGithub;
        f.check = r.check;
        f.previousKept = r.previousKept;
        f.problemsKept = r.kept;
        if (r.check == UpdateState::Available) f.availableVersion = QStringLiteral("2.1.0");
        RowContext c;
        c.index = r.index;
        c.count = r.count;
        c.pluginsEnabled = r.enabled;
        c.pluginsLocked = r.locked;
        c.armed = r.armed;
        c.jobRunning = r.job;
        QTest::newRow(id) << f << c << QString::fromLatin1(bits) << hint;
    };
    using C = UpdateState;
    const QString armed = QStringLiteral(u"시동 중 사용 불가");
    const QString noPlugins = QStringLiteral(u"플러그인 없이 시작됨");
    const QString locked = QStringLiteral(u"다른 K-GroundControl에서 플러그인 사용 중");
    add("V43", {S::Ready, false, C::None, false, 0, 0, 3, true, false, false}, "011100001000", "");
    add("V44", {S::Ready, false, C::None, false, 0, 2, 3, true, false, false}, "101100001000", "");
    add("V45", {S::Ready, false, C::None, false, 0, 0, 1, true, false, false}, "001100001000", "");
    add("V46", {S::Ready, true, C::None, true, 3, 1, 3, true, false, false}, "111111001111", "");
    add("V47", {S::Ready, true, C::None, true, 0, 1, 3, true, true, false}, "111111000100", armed);
    add("V48", {S::Ready, true, C::None, true, 0, 1, 3, false, false, false}, "111111000100", noPlugins);
    add("V49", {S::Ready, true, C::None, true, 0, 1, 3, false, true, false}, "111111000100", noPlugins);
    add("V50", {S::Ready, true, C::None, true, 0, 1, 3, true, false, true}, "111110000100", "");
    add("V51", {S::Ready, true, C::Available, false, 0, 1, 3, true, false, false}, "111100111000", "");
    add("V52", {S::Ready, true, C::Available, false, 0, 1, 3, true, true, false}, "111100100000", armed);
    add("V53", {S::Incompatible, true, C::None, false, 0, 1, 3, true, false, false}, "110011001000", "");
    add("V54", {S::Invalid, false, C::None, false, 0, 1, 3, true, false, false}, "110000001000", "");
    add("V55", {S::Off, false, C::None, false, 0, 1, 3, true, false, false}, "111100001000", "");
    add("V56", {S::NotLoaded, false, C::None, false, 0, 1, 3, false, false, false}, "111100000000", noPlugins);
    add("V57", {S::Updating, true, C::None, true, 0, 1, 3, true, false, true}, "111010000100", "");
    add("V58", {S::Stopped, false, C::None, false, 1, 1, 3, true, false, false}, "111100001001", "");
    add("V59", {S::Ready, true, C::Checking, false, 0, 1, 3, true, false, false}, "111110001000", "");
    add("V60", {S::Off, true, C::None, false, 0, 1, 3, true, false, true}, "111110000000", "");
    add("V181", {S::Ready, true, C::None, true, 0, 1, 3, false, false, false, true}, "111111000100", locked);
    add("V182", {S::NotLoaded, true, C::Available, false, 0, 1, 3, false, true, false, true}, "111100100000", locked);
}

/** T20: 줄 단추 — ▲▼는 자리만, 스위치는 사유 없는 줄에(그 플러그인이 작업 중이면 흐림), 업데이트 확인은 GitHub 출처이고 새 버전이
 *  없을 때(확인 중·작업 중 흐림), 업데이트는 새 버전이 있을 때, 지우기·업데이트·되돌리기는 플러그인을 쓰는 실행이고 시동·작업이
 *  없을 때, 되돌리기는 보관 버전이 있을 때, 문제 복사는 남은 문제가 있을 때예요. 흐린 단추의 풍선은 잠금을 못 잡은 실행 →
 *  --no-plugins → 시동 차례예요(V43~V60, V181·V182). */
void AddonLookTest::test_T20_row_buttons()
{
    QFETCH(PluginFacts, facts);
    QFETCH(RowContext, context);
    QFETCH(QString, bits);
    QFETCH(QString, hint);
    const RowButtons buttons = rowButtons(facts, context);
    QCOMPARE(buttonBits(buttons), bits);
    QCOMPARE(buttons.blockedHint, hint);
}

void AddonLookTest::test_T20_reason_text_data()
{
    QTest::addColumn<Unusable>("reason");
    QTest::addColumn<QString>("text");
    QTest::newRow("V61") << U::None << "";
    QTest::newRow("V62") << U::BadManifest << QStringLiteral(u"plugin.json 오류");
    QTest::newRow("V63") << U::MissingFile << QStringLiteral(u"파일 없음");
    QTest::newRow("V64") << U::FolderMismatch << QStringLiteral(u"폴더 이름과 id 다름");
    QTest::newRow("V65") << U::NativeCode << QStringLiteral(u"네이티브 코드");
    QTest::newRow("V66") << U::Link << QStringLiteral(u"링크 포함");
    QTest::newRow("V67") << U::Incompatible << QStringLiteral(u"API 2.0 필요");
}

/** T20: reasonText는 못 쓰는 까닭마다 칩 글을 주고, 호환 안 됨은 필요한 API를 채워요(V61~V67, needApi "2.0"). */
void AddonLookTest::test_T20_reason_text()
{
    QFETCH(Unusable, reason);
    QFETCH(QString, text);
    QCOMPARE(reasonText(reason, QStringLiteral("2.0")), text);
}

void AddonLookTest::test_T20_compatibility_text_data()
{
    QTest::addColumn<QString>("needApi");
    QTest::addColumn<int>("major");
    QTest::addColumn<int>("minor");
    QTest::addColumn<QString>("text");
    const auto yes = [](const char* need, const char* app) { return QStringLiteral(u"필요한 API %1 · 이 앱 %2 → 호환").arg(need, app); };
    const auto no = [](const char* need, const char* app) { return QStringLiteral(u"필요한 API %1 · 이 앱 %2 → 호환 안 됨").arg(need, app); };
    QTest::newRow("V68") << "1.0" << 1 << 0 << yes("1.0", "1.0");
    QTest::newRow("V69") << "1.0" << 1 << 1 << yes("1.0", "1.1");
    QTest::newRow("V70") << "1.1" << 1 << 1 << yes("1.1", "1.1");
    QTest::newRow("V71") << "1.2" << 1 << 1 << no("1.2", "1.1");
    QTest::newRow("V72") << "2.0" << 1 << 1 << no("2.0", "1.1");
    QTest::newRow("V73") << "0.9" << 1 << 1 << no("0.9", "1.1");
    QTest::newRow("V74") << "1.10" << 1 << 9 << no("1.10", "1.9");
    QTest::newRow("V75") << "1.9" << 1 << 10 << yes("1.9", "1.10");
    QTest::newRow("V76") << "" << 1 << 0 << "";
    QTest::newRow("V77") << "1.x" << 1 << 0 << "";
    QTest::newRow("V78") << "01.0" << 1 << 0 << "";
}

/** T20: 자세히의 호환성 줄은 plugin.json apiVersion을 글 그대로, 앱 API를 "주.부"로 보이고 판정을 붙이며,
 *  apiVersion이 판으로 읽히지 않으면 줄이 없어요(V68~V78). */
void AddonLookTest::test_T20_compatibility_text()
{
    QFETCH(QString, needApi);
    QFETCH(int, major);
    QFETCH(int, minor);
    QFETCH(QString, text);
    QCOMPARE(compatibilityText(needApi, {major, minor}), text);
}

void AddonLookTest::test_T20_problem_line_data()
{
    QTest::addColumn<QString>("time");
    QTest::addColumn<QString>("file");
    QTest::addColumn<int>("line");
    QTest::addColumn<QString>("text");
    QTest::addColumn<int>("count");
    QTest::addColumn<QString>("version");
    QTest::addColumn<QString>("today");
    QTest::addColumn<QString>("result");
    QTest::newRow("V79") << "2026-12-03T14:05:11" << "main.qml" << 42 << "TypeError: Cannot read property 'speed' of undefined" << 1
                         << "1.1.0" << "2026-12-03" << "14:05:11  main.qml:42  TypeError: Cannot read property 'speed' of undefined";
    QTest::newRow("V80") << "2026-12-03T14:05:11" << "Pattern.qml" << 17 << "Unable to assign [undefined] to double" << 3
                         << "1.1.0" << "2026-12-03" << QStringLiteral(u"14:05:11  Pattern.qml:17  Unable to assign [undefined] to double  ×3");
    QTest::newRow("V81") << "2026-12-01T09:00:02" << "main.qml" << 0 << "Not responding: stopped after 3148 ms" << 1 << "1.0.0"
                         << "2026-12-03" << "2026-12-01 09:00:02  main.qml  Not responding: stopped after 3148 ms  (v1.0.0)";
    QTest::newRow("V82") << "2026-12-03T23:59:59" << "" << 0 << "Request refused: http://example.com/a" << 2 << "1.1.0"
                         << "2026-12-04" << QStringLiteral(u"2026-12-03 23:59:59  Request refused: http://example.com/a  ×2");
    QTest::newRow("place Panel%2") << "2026-12-03T14:05:11" << "Panel%2.qml" << 5 << "TypeError: Cannot read property 'speed' of null"
                                   << 1 << "1.1.0" << "2026-12-03" << "14:05:11  Panel%2.qml:5  TypeError: Cannot read property 'speed' of null";
    QTest::newRow("place a%1b") << "2026-12-03T14:05:11" << "a%1b.qml" << 12 << "Unable to assign [undefined] to double" << 1
                                << "1.1.0" << "2026-12-03" << "14:05:11  a%1b.qml:12  Unable to assign [undefined] to double";
}

/** T20: 문제 한 줄은 오늘이면 시각만, 다른 날이면 날짜까지 쓰고, 자리(file:line)·글 사이는 빈칸 둘이며, 두 번 이상이면 ×n,
 *  지금 버전과 다른 버전에서 생겼으면 (v…)를 붙여요(V79~V82, 지금 버전 1.1.0, 지역 시각).
 *  파일 이름 안의 %1·%2는 줄 번호로 바뀌지 않고 쓴 그대로 남아요(place 행 둘). */
void AddonLookTest::test_T20_problem_line()
{
    QFETCH(QString, time);
    QFETCH(QString, file);
    QFETCH(int, line);
    QFETCH(QString, text);
    QFETCH(int, count);
    QFETCH(QString, version);
    QFETCH(QString, today);
    QFETCH(QString, result);
    const QString place = problemPlace(file, line);
    QCOMPARE(problemLine(QDateTime::fromString(time, Qt::ISODate), place, text, count, version, QStringLiteral("1.1.0"),
                         QDate::fromString(today, Qt::ISODate)),
             result);
}

void AddonLookTest::test_T20_plugin_toast_text_data()
{
    QTest::addColumn<QString>("name");
    QTest::addColumn<QString>("text");
    QTest::addColumn<QString>("result");
    QTest::newRow("V178") << "Vehicle probe" << "hello" << "Vehicle probe: hello";
    QTest::newRow("V179") << "Probe %1" << "hello" << "Probe %1: hello";
    QTest::newRow("V180") << "Rate" << "%1 %2 done" << "Rate: %1 %2 done";
    QTest::newRow("V183") << " Probe " << " hello " << " Probe :  hello ";
}

/** T20 [0.8.1]: 플러그인 알림 글은 "<이름>: <글>"이고 한 번에 채워요 — 이름이나 글에 든 %1·%2가 서로를 먹지 않고
 *  그대로 남고, 앞뒤 빈칸도 받은 그대로예요(줄이거나 다듬지 않음; V178~V180, V183, 번역기 없이 원문 "%1: %2"). */
void AddonLookTest::test_T20_plugin_toast_text()
{
    QFETCH(QString, name);
    QFETCH(QString, text);
    QFETCH(QString, result);
    QCOMPARE(pluginToastText(name, text), result);
}

void AddonLookTest::test_T20_copy_source_data()
{
    QTest::addColumn<std::optional<SourceView>>("source");
    QTest::addColumn<QString>("line");
    const auto github = [](bool release, const char* ref, const char* at) {
        return std::optional(SourceView{QStringLiteral("https://github.com/o/r"), QStringLiteral("o"), QStringLiteral("r"), release,
            QString::fromLatin1(ref), QStringLiteral("3f2a9c1d0e8b7a6f5e4d3c2b1a0f9e8d7c6b5a49"), QDateTime::fromString(at, Qt::ISODate)});
    };
    QTest::newRow("folder") << std::optional<SourceView>() << QStringLiteral("Source: folder");
    QTest::newRow("release") << github(true, "v1.2.0", "2026-12-03T14:02:00")
                             << QStringLiteral(u"Source: github.com/o/r · release v1.2.0 · commit 3f2a9c1 · installed 2026-12-03 14:02");
    QTest::newRow("branch UTC") << github(false, "main", "2026-12-03T05:02:00Z")
                                << QStringLiteral(u"Source: github.com/o/r · branch main · commit 3f2a9c1 · installed 2026-12-03 14:02");
    QTest::newRow("branch %1") << github(false, "fix-%1", "2026-12-03T14:02:00")
                               << QStringLiteral(u"Source: github.com/o/r · branch fix-%1 · commit 3f2a9c1 · installed 2026-12-03 14:02");
}

/** T20 [0.8.2] (CODE §6.5, T15 E-복사의 출처 줄): 복사 글의 Source 줄은 손으로 넣은 것이 "folder", GitHub 출처가 영어 줄(https:// 뗀 주소·release/branch·커밋 7자·
 *  지역 설치 시각)이고 번역하지 않아요; 가지 이름의 %1은 그대로예요(TZ=Asia/Seoul). */
void AddonLookTest::test_T20_copy_source()
{
    QFETCH(std::optional<SourceView>, source);
    QFETCH(QString, line);
    const QString text = problemsText("kgc-gimbal", {}, {"1.2.0", "1.1", "0.8.2", "1.1", copySourceText(source)});
    QCOMPARE(text.split(u'\n').value(2), line);
}

QTEST_APPLESS_MAIN(AddonLookTest)
#include "test_T20_addon_look.moc"
