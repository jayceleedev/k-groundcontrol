// [0.7.0 4.9 T7] specs/features/0.7.0-mission-code.md
// [0.7.0 7.7.5 7.7.6 T7] specs/features/0.7.0-mission-code.md
#include "test_T4_mission_rows.h"
#include "MissionEdits.h"
#include "MissionPlaces.h"
#include "MissionRows.h"
#include "PlanFile.h"
#include "SavedPlans.h"
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>
#include <QTemporaryDir>
using kgc::mission::PlaceInput;
using kgc::mission::PlanContent;
using kgc::mission::markOwnPlaces;
using kgc::mission::missionRows;
using kgc::mission::parsePlan;
using kgc::mission::rowPlaces;
using kgc::mission::savedPlans;
using kgc::mission::writePlan;
namespace {
QJsonObject objectOf(const QByteArray& bytes) { return QJsonDocument::fromJson(bytes).object(); }
QJsonObject missionOf(const QByteArray& bytes) { return objectOf(bytes).value("mission").toObject(); }
QByteArray written(const Entries& entries, std::uint8_t autopilot, VehicleClass vehicleClass, const PlanPlace& home,
                   int firmwareType, int vehicleType, const QJsonObject& root = {})
{
    const MissionRules& rules = rulesFor(autopilot);
    const auto rows = missionRows(entries, rules.takeoffCommand(vehicleClass));
    const PlanContent content{entries, rowPlaces(entries, rows, PlaceInput{rules, vehicleClass, home, home, kNaN}), home,
                              firmwareType, vehicleType, root};
    return writePlan(content);
}
// 이름은 파일 이름(확장자 포함)이고, 고친 때를 정해 만들어요.
void touch(const QString& folder, const QString& name, const QDateTime& time)
{
    QFile file(QDir(folder).filePath(name));
    QVERIFY(file.open(QIODevice::WriteOnly));
    file.write("{}");
    // 쓴 바이트가 닫을 때 나가면 고친 때가 다시 바뀌므로 먼저 내보내요.
    QVERIFY(file.flush());
    QVERIFY(file.setFileTime(time, QFileDevice::FileModificationTime));
}
QStringList names(const QList<kgc::mission::SavedPlan>& plans)
{
    QStringList found;
    for (const auto& plan : plans) {
        const QFileInfo file(plan.path);
        found << (file.isAbsolute() && file.completeBaseName() == plan.name ? plan.name : QStringLiteral("?"));
    }
    return found;
}
}
class PlanWritesTest : public QObject {
    Q_OBJECT
private slots:
    /** T7: H를 모르는 새 미션은 홈 [0,0,0]과 자동 자리의 null로 쓰고, 다시 읽으면 둘 다 자동이에요(§7.7.5). */
    void test_T7_unknown_home()
    {
        const Entries entries = kgc::mission::newEntries(rulesFor(kPx4), kFw, PlanPlace{});
        const QByteArray bytes = written(entries, kPx4, kFw, PlanPlace{}, 12, 1);
        const QJsonObject mission = missionOf(bytes);
        QCOMPARE(mission.value("plannedHomePosition").toArray(), QJsonArray({0, 0, 0}));
        const QJsonArray items = mission.value("items").toArray();
        QCOMPARE(items.at(0).toObject(), objectOf(R"({"AMSLAltAboveTerrain":null,"Altitude":50,"AltitudeMode":1,"autoContinue":true,"command":22,"doJumpId":1,"frame":3,"params":[15,0,0,null,null,null,50],"type":"SimpleItem"})"));
        QCOMPARE(items.at(1).toObject(), objectOf(R"({"AMSLAltAboveTerrain":null,"Altitude":0,"AltitudeMode":1,"autoContinue":true,"command":21,"doJumpId":2,"frame":3,"params":[0,0,0,null,null,null,0],"type":"SimpleItem"})"));
        auto read = parsePlan(bytes);
        QVERIFY(read);
        QVERIFY(!read->home.known());
        markOwnPlaces(read->entries, read->home);
        QVERIFY(!read->entries.at(0).ownPlace && !read->entries.at(1).ownPlace);
    }
    /** T7: 빈 목록도 QGC 기본값(속도 15·5, 고도 모드 0, 빈 펜스·랠리 판 2)으로 써요(§7.7.5). */
    void test_T7_empty_plan()
    {
        const QByteArray bytes = written({}, kAp, kOther, PlanPlace{}, 3, 0);
        const QJsonObject root = objectOf(bytes);
        const QJsonObject mission = root.value("mission").toObject();
        QCOMPARE(mission.value("items").toArray(), QJsonArray());
        QCOMPARE(mission.value("plannedHomePosition").toArray(), QJsonArray({0, 0, 0}));
        QCOMPARE(mission.value("cruiseSpeed").toDouble(), 15.0);
        QCOMPARE(mission.value("hoverSpeed").toDouble(), 5.0);
        QCOMPARE(mission.value("globalPlanAltitudeMode").toInt(-1), 0);
        QCOMPARE(mission.value("firmwareType").toInt(), 3);
        QCOMPARE(mission.value("vehicleType").toInt(-1), 0);
        QCOMPARE(mission.value("version").toInt(), 2);
        QCOMPARE(root.value("geoFence").toObject(), objectOf(R"({"circles":[],"polygons":[],"version":2})"));
        QCOMPARE(root.value("rallyPoints").toObject(), objectOf(R"({"points":[],"version":2})"));
        QCOMPARE(root.value("fileType").toString(), QStringLiteral("Plan"));
        QCOMPARE(root.value("version").toInt(), 1);
        QCOMPARE(root.value("groundStation").toString(), QStringLiteral("K-GroundControl"));
    }
    /** T7: 끝 착륙을 RTL로 바꾸면 고도 세 키를 지우고 다른 키는 남기며, 홈 고도 null은 0으로 써요(§7.7.5). */
    void test_T7_changed_end()
    {
        const QByteArray file = R"({"fileType":"Plan","version":1,"mission":{"firmwareType":3,"plannedHomePosition":[35.1587,129.1604,null],"items":[
            {"type":"SimpleItem","command":21,"frame":3,"autoContinue":true,"params":[0,0,0,null,35.16,129.16,0],"AltitudeMode":1,"Altitude":0,"AMSLAltAboveTerrain":null,"note":1}]}})";
        auto read = parsePlan(file);
        QVERIFY(read);
        markOwnPlaces(read->entries, read->home);
        QVERIFY(kgc::mission::setEndCommand(read->entries, missionRows(read->entries, 22), 20, kMc, read->home));
        const QJsonObject mission = missionOf(written(read->entries, kAp, kMc, read->home, 3, 2, read->root));
        QCOMPARE(mission.value("items").toArray().at(0).toObject(),
                 objectOf(R"({"autoContinue":true,"command":20,"doJumpId":1,"frame":2,"note":1,"params":[0,0,0,0,0,0,0],"type":"SimpleItem"})"));
        QCOMPARE(mission.value("plannedHomePosition").toArray(), QJsonArray({35.1587, 129.1604, 0}));
    }
    /** T7: 기체에서 온 줄(json 없음)은 틀 0·10이면 고도와 모드 2·4를, 틀 2·고도 NaN·DO 줄이면 고도 키 없이 써요(§7.7.5). */
    void test_T7_vehicle_rows()
    {
        Entries entries = entriesOf("16f0:80 16f10:20 16f2:50 178 16n");
        Item& doRow = entries[3].item;
        doRow = {178, 2, 1, 5, -1, 0, 0, 0, 0};
        const QJsonArray items = missionOf(written(entries, kAp, kMc, kHome, 3, 2)).value("items").toArray();
        const auto keys = [&items](int index) { return items.at(index).toObject(); };
        QCOMPARE(keys(0).value("Altitude").toDouble(), 80.0);
        QCOMPARE(keys(0).value("AltitudeMode").toInt(), 2);
        QVERIFY(keys(0).contains("AMSLAltAboveTerrain") && keys(0).value("AMSLAltAboveTerrain").isNull());
        QCOMPARE(keys(1).value("Altitude").toDouble(), 20.0);
        QCOMPARE(keys(1).value("AltitudeMode").toInt(), 4);
        for (const int index : {2, 3, 4})
            for (const char* key : {"Altitude", "AltitudeMode", "AMSLAltAboveTerrain"}) QVERIFY(!keys(index).contains(key));
        QCOMPARE(keys(2).value("params").toArray(), QJsonArray({0, 0, 0, 0, kNLat, kNLon, 50}));
        QCOMPARE(keys(3).value("params").toArray(), QJsonArray({1, 5, -1, 0, 0, 0, 0}));
        QVERIFY(keys(4).value("params").toArray().at(6).isNull());
    }
    /** T7: 표에 없는 규칙(plan.md 쓰기): 읽은 줄의 틀만 바뀌어도 고도 세 키를 새로 쓰고, 명령·틀·일곱째 칸이 그대로면 읽은 키를 건드리지 않아요. */
    void test_T7_frame_only_change()
    {
        const QByteArray file = R"({"fileType":"Plan","version":1,"mission":{"firmwareType":3,"plannedHomePosition":[35.1587,129.1604,3],"items":[
            {"type":"SimpleItem","command":16,"frame":3,"autoContinue":true,"params":[0,0,0,null,35.16,129.16,50],"AltitudeMode":7,"Altitude":49,"AMSLAltAboveTerrain":3}]}})";
        auto read = parsePlan(file);
        QVERIFY(read);
        const QJsonObject kept = missionOf(written(read->entries, kAp, kMc, read->home, 3, 2, read->root)).value("items").toArray().at(0).toObject();
        QCOMPARE(kept.value("AltitudeMode").toInt(), 7);
        QCOMPARE(kept.value("Altitude").toDouble(), 49.0);
        QCOMPARE(kept.value("AMSLAltAboveTerrain").toDouble(), 3.0);
        read->entries[0].item.frame = 0;
        const QJsonObject changed = missionOf(written(read->entries, kAp, kMc, read->home, 3, 2, read->root)).value("items").toArray().at(0).toObject();
        QCOMPARE(changed.value("AltitudeMode").toInt(), 2);
        QCOMPARE(changed.value("Altitude").toDouble(), 50.0);
        QVERIFY(changed.contains("AMSLAltAboveTerrain") && changed.value("AMSLAltAboveTerrain").isNull());
    }
    /** T7: 표에 없는 규칙(plan.md "ArduPilot의 첫 줄 이륙 자리는 기체가 쓰지 않으므로 H를 쓴다"): 자기 자리가 있는 첫 줄 이륙도 H로 써요. */
    void test_T7_ardupilot_takeoff_writes_home()
    {
        const Entries entries = entriesOf("22@35.16,129.17:30 16 20");
        QVERIFY(entries.at(0).ownPlace);
        const QJsonArray params = missionOf(written(entries, kAp, kMc, kHome, 3, 2)).value("items").toArray().at(0).toObject()
            .value("params").toArray();
        QCOMPARE(params.at(4).toDouble(), kHome.latDeg);
        QCOMPARE(params.at(5).toDouble(), kHome.lonDeg);
    }
    /** T7: 표에 없는 규칙(§4.9): 저장된 미션의 경로는 상대 폴더로 불러도 절대 경로예요. */
    void test_T7_saved_plans_absolute()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        QVERIFY(QDir(dir.path()).mkdir("missions"));
        touch(QDir(dir.path()).filePath("missions"), "a.plan", QDateTime::currentDateTime().addSecs(-60));
        const QString before = QDir::currentPath();
        QVERIFY(QDir::setCurrent(dir.path()));
        const auto plans = savedPlans(QStringLiteral("missions"), 8);
        QVERIFY(QDir::setCurrent(before));
        QCOMPARE(plans.size(), 1);
        QVERIFY(QFileInfo(plans.first().path).isAbsolute());
        QCOMPARE(QFileInfo(plans.first().path).canonicalFilePath(), QFileInfo(QDir(dir.path()).filePath("missions/a.plan")).canonicalFilePath());
    }
    /** T7: 저장된 미션은 missions의 *.plan(대소문자 안 가림)을 고친 때가 새것부터, 같으면 이름순으로 limit개까지이고 폴더는 보지 않아요(§7.7.6). */
    void test_T7_saved_plans()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QDateTime now = QDateTime::currentDateTime().addSecs(-3600);
        for (int i = 0; i < 10; ++i) touch(dir.path(), QStringLiteral("p%1.plan").arg(i), now.addSecs(-60 * i));
        touch(dir.path(), "a.b.plan", now.addSecs(-30));
        touch(dir.path(), "q.PLAN", now.addSecs(-45));
        touch(dir.path(), "x.txt", now);
        QVERIFY(QDir(dir.path()).mkdir("d.plan"));
        QCOMPARE(names(savedPlans(dir.path(), 8)), QStringList({"p0", "a.b", "q", "p1", "p2", "p3", "p4", "p5"}));
        QTemporaryDir tied;
        for (const char* name : {"c.plan", "a.plan", "b.plan"}) touch(tied.path(), name, now);
        QCOMPARE(names(savedPlans(tied.path(), 2)), QStringList({"a", "b"}));
        QVERIFY(savedPlans(QDir(dir.path()).filePath("missing"), 8).isEmpty());
    }
};
QTEST_GUILESS_MAIN(PlanWritesTest)
#include "test_T7_plan_file_writes.moc"
