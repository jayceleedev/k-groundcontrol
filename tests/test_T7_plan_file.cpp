// [0.7.0 7.7.2 7.7.3 7.7.4 T7] specs/features/0.7.0-mission-code.md
#include "test_T4_mission_rows.h"
#include "MissionEdits.h"
#include "MissionPlaces.h"
#include "MissionRows.h"
#include "PlanFile.h"
#include <QJsonArray>
#include <QJsonDocument>
using kgc::mission::PlaceInput;
using kgc::mission::PlanContent;
using kgc::mission::markOwnPlaces;
using kgc::mission::missionRows;
using kgc::mission::parsePlan;
using kgc::mission::rowPlaces;
using kgc::mission::writePlan;
namespace {
const QByteArray kA = R"({"fileType":"Plan","version":1,"groundStation":"QGroundControl","toolNote":{"a":1},
 "geoFence":{"version":2,"circles":[{"circle":{"center":[47.397,8.5455],"radius":400},"inclusion":true,"version":1}],"polygons":[]},
 "rallyPoints":{"version":3,"points":[{"coordinate":[47.398,8.546,20],"frame":3}]},
 "mission":{"version":2,"firmwareType":12,"vehicleType":13,"cruiseSpeed":12,"hoverSpeed":6,"globalPlanAltitudeMode":1,
  "plannedHomePosition":[47.397,8.5455,480],"extra":"keep",
  "items":[
   {"type":"SimpleItem","doJumpId":1,"command":22,"frame":3,"autoContinue":true,"params":[0,0,0,null,47.3996979,8.5455,30],"AltitudeMode":1,"Altitude":30,"AMSLAltAboveTerrain":null},
   {"type":"SimpleItem","doJumpId":2,"command":16,"frame":3,"autoContinue":true,"params":[5,0,0,null,47.3985,8.5465,40],"AltitudeMode":1,"Altitude":40,"AMSLAltAboveTerrain":520.25,"note":"x"},
   {"type":"ComplexItem","complexItemType":"survey","version":5,"angle":90,"entryLocation":0,"flyAlternateTransects":false,"splitConcavePolygons":false,"polygon":[[47.3979,8.5457],[47.3979,8.5462],[47.3974,8.5462]],
    "TransectStyleComplexItem":{"version":2,"CameraShots":6,"Items":[{"type":"SimpleItem","doJumpId":3,"command":16,"frame":3,"autoContinue":true,"params":[0,0,0,null,47.3977,8.5463,50]},{"type":"SimpleItem","doJumpId":4,"command":206,"frame":2,"autoContinue":true,"params":[25,0,1,0,0,0,0]}]}},
   {"type":"SimpleItem","doJumpId":5,"command":2000,"frame":2,"autoContinue":true,"params":[0,2,1,0,null,null,null]},
   {"type":"SimpleItem","doJumpId":6,"command":206,"frame":2,"autoContinue":true,"params":[25,0,1,0,0,0,0]},
   {"type":"SimpleItem","doJumpId":7,"command":177,"frame":2,"autoContinue":true,"params":[2,3,0,0,0,0,0]},
   {"type":"SimpleItem","doJumpId":8,"command":16,"frame":0,"autoContinue":false,"params":[0,0,0,null,47.3990,8.5470,500.5],"AltitudeMode":3,"Altitude":40,"AMSLAltAboveTerrain":500.5},
   {"type":"SimpleItem","doJumpId":9,"command":16,"frame":6,"autoContinue":true,"coordinate":[47.3995,8.5475,45],"params":[0,0,0,null]},
   {"type":"SimpleItem","doJumpId":10,"command":205,"frame":2,"autoContinue":true,"coordinate":[0,0,2],"param1":0,"param2":0,"param3":0,"param4":0},
   {"type":"SimpleItem","doJumpId":11,"command":177,"frame":2,"autoContinue":true,"params":[8,-1,0,0,0,0,0]},
   {"type":"SimpleItem","doJumpId":12,"command":20,"frame":2,"autoContinue":true,"params":[0,0,0,0,0,0,0]}]}})";
const QByteArray kAWritten = R"({"fileType":"Plan","geoFence":{"circles":[{"circle":{"center":[47.397,8.5455],"radius":400},"inclusion":true,"version":1}],"polygons":[],"version":2},"groundStation":"K-GroundControl","mission":{"items":[
{"AMSLAltAboveTerrain":null,"Altitude":30,"AltitudeMode":1,"autoContinue":true,"command":22,"doJumpId":1,"frame":3,"params":[0,0,0,null,47.3996979,8.5455,30],"type":"SimpleItem"},
{"AMSLAltAboveTerrain":520.25,"Altitude":40,"AltitudeMode":1,"autoContinue":true,"command":16,"doJumpId":2,"frame":3,"note":"x","params":[5,0,0,null,47.3985,8.5465,40],"type":"SimpleItem"},
{"TransectStyleComplexItem":{"CameraShots":6,"Items":[{"autoContinue":true,"command":16,"doJumpId":3,"frame":3,"params":[0,0,0,null,47.3977,8.5463,50],"type":"SimpleItem"},{"autoContinue":true,"command":206,"doJumpId":4,"frame":2,"params":[25,0,1,0,0,0,0],"type":"SimpleItem"}],"version":2},"angle":90,"complexItemType":"survey","entryLocation":0,"flyAlternateTransects":false,"polygon":[[47.3979,8.5457],[47.3979,8.5462],[47.3974,8.5462]],"splitConcavePolygons":false,"type":"ComplexItem","version":5},
{"autoContinue":true,"command":2000,"doJumpId":4,"frame":2,"params":[0,2,1,0,null,null,null],"type":"SimpleItem"},
{"autoContinue":true,"command":206,"doJumpId":5,"frame":2,"params":[25,0,1,0,0,0,0],"type":"SimpleItem"},
{"autoContinue":true,"command":177,"doJumpId":6,"frame":2,"params":[2,3,0,0,0,0,0],"type":"SimpleItem"},
{"AMSLAltAboveTerrain":500.5,"Altitude":40,"AltitudeMode":3,"autoContinue":false,"command":16,"doJumpId":7,"frame":0,"params":[0,0,0,null,47.399,8.547,500.5],"type":"SimpleItem"},
{"autoContinue":true,"command":16,"doJumpId":8,"frame":3,"params":[0,0,0,null,47.3995,8.5475,45],"type":"SimpleItem"},
{"autoContinue":true,"command":205,"doJumpId":9,"frame":2,"params":[0,0,0,0,0,0,2],"type":"SimpleItem"},
{"autoContinue":true,"command":177,"doJumpId":10,"frame":2,"params":[7,-1,0,0,0,0,0],"type":"SimpleItem"},
{"autoContinue":true,"command":20,"doJumpId":11,"frame":2,"params":[0,0,0,0,0,0,0],"type":"SimpleItem"}],
 "cruiseSpeed":12,"extra":"keep","firmwareType":12,"globalPlanAltitudeMode":1,"hoverSpeed":6,"plannedHomePosition":[47.397,8.5455,480],"vehicleType":13,"version":2},"rallyPoints":{"points":[{"coordinate":[47.398,8.546,20],"frame":3}],"version":3},"toolNote":{"a":1},"version":1})";
const QByteArray kAEditedItems = R"([
{"AMSLAltAboveTerrain":null,"Altitude":30,"AltitudeMode":1,"autoContinue":true,"command":22,"doJumpId":1,"frame":3,"params":[0,0,0,null,47.3996979,8.5455,30],"type":"SimpleItem"},
{"AMSLAltAboveTerrain":null,"Altitude":55.5,"AltitudeMode":1,"autoContinue":true,"command":16,"doJumpId":2,"frame":3,"note":"x","params":[5,0,0,null,47.3985,8.5465,55.5],"type":"SimpleItem"},
{"autoContinue":true,"command":2000,"doJumpId":3,"frame":2,"params":[0,2,1,0,null,null,null],"type":"SimpleItem"},
{"autoContinue":true,"command":206,"doJumpId":4,"frame":2,"params":[25,0,1,0,0,0,0],"type":"SimpleItem"},
{"autoContinue":true,"command":177,"doJumpId":5,"frame":2,"params":[2,3,0,0,0,0,0],"type":"SimpleItem"},
{"AMSLAltAboveTerrain":500.5,"Altitude":40,"AltitudeMode":3,"autoContinue":false,"command":16,"doJumpId":6,"frame":0,"params":[0,0,0,null,47.399,8.547,500.5],"type":"SimpleItem"},
{"autoContinue":true,"command":16,"doJumpId":7,"frame":3,"params":[0,0,0,null,47.3995,8.5475,45],"type":"SimpleItem"},
{"autoContinue":true,"command":205,"doJumpId":8,"frame":2,"params":[0,0,0,0,0,0,2],"type":"SimpleItem"},
{"autoContinue":true,"command":177,"doJumpId":9,"frame":2,"params":[6,-1,0,0,0,0,0],"type":"SimpleItem"},
{"AMSLAltAboveTerrain":null,"Altitude":0,"AltitudeMode":1,"autoContinue":true,"command":21,"doJumpId":10,"frame":3,"params":[0,0,0,null,47.3995,8.5475,0],"type":"SimpleItem"}])";
const QByteArray kBWritten = R"({"fileType":"Plan","geoFence":{"circles":[],"polygons":[],"version":2},"groundStation":"K-GroundControl","mission":{"items":[
{"AMSLAltAboveTerrain":null,"Altitude":50,"AltitudeMode":1,"autoContinue":true,"command":22,"doJumpId":1,"frame":3,"params":[0,0,0,null,35.1587,129.1604,50],"type":"SimpleItem"},
{"AMSLAltAboveTerrain":null,"Altitude":50,"AltitudeMode":1,"autoContinue":true,"command":16,"doJumpId":2,"frame":3,"params":[0,0,0,null,35.1591658,129.1611946,50],"type":"SimpleItem"},
{"AMSLAltAboveTerrain":null,"Altitude":30.5,"AltitudeMode":1,"autoContinue":true,"command":16,"doJumpId":3,"frame":3,"params":[5,0,0,null,35.165,129.1604,30.5],"type":"SimpleItem"},
{"autoContinue":true,"command":20,"doJumpId":4,"frame":2,"params":[0,0,0,0,0,0,0],"type":"SimpleItem"}],
 "cruiseSpeed":15,"firmwareType":3,"globalPlanAltitudeMode":0,"hoverSpeed":5,"plannedHomePosition":[35.1587,129.1604,3],"vehicleType":2,"version":2},"rallyPoints":{"points":[],"version":2},"version":1})";
const QByteArray kC = R"({"fileType":"Plan","version":1,"groundStation":"K-GroundControl",
 "geoFence":{"circles":[],"polygons":[],"version":2},
 "rallyPoints":{"points":[],"version":2},
 "mission":{"version":2,"firmwareType":12,"vehicleType":2,"cruiseSpeed":15,"hoverSpeed":5,
  "globalPlanAltitudeMode":0,"plannedHomePosition":[35.1587,129.1604,3],
  "items":[
   {"type":"SimpleItem","doJumpId":1,"command":22,"frame":3,"autoContinue":true,
    "params":[0,0,0,null,35.1587,129.1604,30],"AltitudeMode":1,"Altitude":30,"AMSLAltAboveTerrain":null},
   {"type":"SimpleItem","doJumpId":2,"command":16,"frame":0,"autoContinue":true,
    "params":[5,0,0,null,35.1591658,129.1611946,60],"AltitudeMode":2,"Altitude":60,"AMSLAltAboveTerrain":null},
   {"type":"SimpleItem","doJumpId":3,"command":178,"frame":2,"autoContinue":true,"params":[1,5,-1,0,0,0,0]},
   {"type":"SimpleItem","doJumpId":4,"command":177,"frame":2,"autoContinue":true,"params":[2,1,0,0,0,0,0]},
   {"type":"SimpleItem","doJumpId":5,"command":20,"frame":2,"autoContinue":true,"params":[0,0,0,0,0,0,0]}]}})";
QJsonObject objectOf(const QByteArray& bytes) { return QJsonDocument::fromJson(bytes).object(); }
// 줄 하나를 "명령 f틀 [일곱 값] 대상 n"으로 적어요(대상은 점프 줄의 대상 줄 번호, 패턴은 C).
QString rowText(const Entries& entries, const MissionEntry& entry)
{
    if (entry.locked) return QStringLiteral("C");
    QString text = describe(entry.item) + (entry.item.autocontinue ? QString() : QStringLiteral(" stop"));
    if (entry.item.command == 177) text += QStringLiteral(" >%1").arg(kgc::mission::indexOfId(entries, entry.jumpTarget) + 1);
    return text;
}
// 쓰기는 writePlan({entries, rowPlaces(…), home, firmwareType, vehicleType, root})이고 H = 이륙 H = home이에요.
QByteArray written(const PlanContent& read, const Entries& entries, std::uint8_t autopilot, VehicleClass vehicleClass,
                   int firmwareType, int vehicleType)
{
    const MissionRules& rules = rulesFor(autopilot);
    const auto rows = missionRows(entries, rules.takeoffCommand(vehicleClass));
    PlanContent content{entries, rowPlaces(entries, rows, PlaceInput{rules, vehicleClass, read.home, read.home, kNaN}), read.home,
                        firmwareType, vehicleType, read.root};
    return writePlan(content);
}
// 쓴 바이트를 다시 읽어 자리 표시를 하고 다시 쓰면 같은 바이트여야 해요.
QByteArray rewritten(const QByteArray& bytes, std::uint8_t autopilot, VehicleClass vehicleClass)
{
    auto again = parsePlan(bytes);
    if (!again) return {};
    markOwnPlaces(again->entries, again->home);
    return written(*again, again->entries, autopilot, vehicleClass, again->firmwareType, again->vehicleType);
}
}
class PlanFileTest : public QObject {
    Q_OBJECT
private slots:
    /** T7: QGC 꼴(측량·점프·카메라·옛 꼴)을 읽고, 그대로 쓰면 모르는 키·펜스·랠리·고도 세 키가 남고 번호만 다시 매겨져요(§7.7.2). */
    void test_T7_qgc_plan()
    {
        const auto read = parsePlan(kA);
        QVERIFY(read);
        QVERIFY(same(read->home.latDeg, 47.397) && same(read->home.lonDeg, 8.5455) && same(read->home.altAmslM, 480));
        QCOMPARE(read->firmwareType, 12);
        QCOMPARE(read->vehicleType, 13);
        QVERIFY(read->places.isEmpty());
        const QStringList want{"22 f3 [0, 0, 0, nan, 47.3996979, 8.5455, 30]", "16 f3 [5, 0, 0, nan, 47.3985, 8.5465, 40]", "C",
                               "2000 f2 [0, 2, 1, 0, nan, nan, nan]", "206 f2 [25, 0, 1, 0, 0, 0, 0]", "177 f2 [2, 3, 0, 0, 0, 0, 0] >2",
                               "16 f0 [0, 0, 0, nan, 47.399, 8.547, 500.5] stop", "16 f3 [0, 0, 0, nan, 47.3995, 8.5475, 45]",
                               "205 f2 [0, 0, 0, 0, 0, 0, 2]", "177 f2 [8, -1, 0, 0, 0, 0, 0] >7", "20 f2 [0, 0, 0, 0, 0, 0, 0]"};
        const QJsonArray items = objectOf(kA).value("mission").toObject().value("items").toArray();
        QCOMPARE(read->entries.size(), want.size());
        for (qsizetype i = 0; i < want.size(); ++i) {
            QCOMPARE(rowText(read->entries, read->entries.at(i)), want.at(i));
            QCOMPARE(read->entries.at(i).json, items.at(i).toObject());
            QVERIFY(read->entries.at(i).ownPlace);
        }
        QCOMPARE(read->entries.at(2).json.size(), 9);
        Entries entries = read->entries;
        markOwnPlaces(entries, read->home);
        for (const MissionEntry& entry : entries) QVERIFY(entry.ownPlace);
        const auto rows = missionRows(entries, 22);
        using K = RowKind;
        QCOMPARE(rows.kinds, QList<RowKind>({K::Takeoff, K::Waypoint, K::Locked, K::Other, K::Other, K::Other, K::Other, K::Waypoint,
                                             K::Other, K::Other, K::End}));
        QCOMPARE(rows.lo, 1);
        QCOMPARE(rows.hi, 10);
        const QByteArray bytes = written(*read, entries, kPx4, kMc, 12, 13);
        QVERIFY2(objectOf(bytes) == objectOf(kAWritten), bytes.constData());
        QVERIFY(bytes.startsWith('{') && bytes.endsWith('\n'));
        QCOMPARE(rewritten(bytes, kPx4, kMc), bytes);
    }
    /** T7: 고친 줄만 고도 세 키를 다시 쓰고, 패턴을 지우면 번호와 점프 대상 번호가 당겨지며, 자동 착륙은 앞 점의 자리로 써요(§7.7.2 고친 것). */
    void test_T7_qgc_plan_edited()
    {
        const auto read = parsePlan(kA);
        QVERIFY(read);
        Entries entries = read->entries;
        markOwnPlaces(entries, read->home);
        QVERIFY(kgc::mission::setEntryAltitude(entries[1], RowKind::Waypoint, 55.5));
        QVERIFY(kgc::mission::removeEntry(entries, 2));
        QVERIFY(kgc::mission::setEndCommand(entries, missionRows(entries, 22), 21, kMc, read->home));
        const QByteArray bytes = written(*read, entries, kPx4, kMc, 12, 13);
        const QJsonArray items = objectOf(bytes).value("mission").toObject().value("items").toArray();
        QVERIFY2(items == QJsonDocument::fromJson(kAEditedItems).array(), bytes.constData());
    }
    /** T7: 새로 만든 미션을 쓰면 QGC 기본값(속도·고도 모드·빈 펜스·랠리)과 H의 자동 이륙 자리를 넣고, 다시 읽어 쓰면 같은 바이트예요(§7.7.3). */
    void test_T7_new_plan()
    {
        Entries entries = kgc::mission::newEntries(rulesFor(kAp), kMc, kHome);
        MissionEntry first;
        first.id = kgc::mission::nextMissionId();
        first.item = kgc::mission::newItem(16, kMc, 50);
        first.item.param5 = kNLat;
        first.item.param6 = kNLon;
        MissionEntry second;
        second.id = kgc::mission::nextMissionId();
        second.item = kgc::mission::newItem(16, kMc, 30.5);
        second.item.param1 = 5;
        second.item.param5 = 35.165;
        second.item.param6 = 129.1604;
        entries.insert(1, first);
        entries.insert(2, second);
        PlanContent none;
        none.home = kHome;
        const QByteArray bytes = written(none, entries, kAp, kMc, 3, 2);
        QVERIFY2(objectOf(bytes) == objectOf(kBWritten), bytes.constData());
        QCOMPARE(bytes.size(), 2593);
        QVERIFY(bytes.startsWith('{') && bytes.endsWith('\n'));
        auto read = parsePlan(bytes);
        QVERIFY(read);
        QCOMPARE(read->entries.size(), 4);
        QVERIFY(same(read->home.latDeg, 35.1587) && same(read->home.lonDeg, 129.1604) && same(read->home.altAmslM, 3));
        QVERIFY(same(read->entries.at(0).item.param5, 35.1587) && same(read->entries.at(0).item.param6, 129.1604));
        markOwnPlaces(read->entries, read->home);
        QCOMPARE(read->entries.at(0).ownPlace, false);
        QVERIFY(read->entries.at(1).ownPlace && read->entries.at(2).ownPlace && read->entries.at(3).ownPlace);
        QCOMPARE(rewritten(bytes, kAp, kMc), bytes);
    }
    /** T7: 우리가 쓴 꼴의 파일은 열고 그대로 쓰면 같은 객체예요(§7.7.4). */
    void test_T7_unchanged_plan()
    {
        const auto read = parsePlan(kC);
        QVERIFY(read);
        const QStringList want{"22 f3 [0, 0, 0, nan, 35.1587, 129.1604, 30]", "16 f0 [5, 0, 0, nan, 35.1591658, 129.1611946, 60]",
                               "178 f2 [1, 5, -1, 0, 0, 0, 0]", "177 f2 [2, 1, 0, 0, 0, 0, 0] >2", "20 f2 [0, 0, 0, 0, 0, 0, 0]"};
        QCOMPARE(read->entries.size(), want.size());
        for (qsizetype i = 0; i < want.size(); ++i) QCOMPARE(rowText(read->entries, read->entries.at(i)), want.at(i));
        Entries entries = read->entries;
        markOwnPlaces(entries, read->home);
        QList<bool> own;
        for (const MissionEntry& entry : entries) own << entry.ownPlace;
        QCOMPARE(own, QList<bool>({false, true, true, true, true}));
        const QByteArray bytes = written(*read, entries, kPx4, kMc, 12, 2);
        QVERIFY2(objectOf(bytes) == objectOf(kC), bytes.constData());
    }
};
QTEST_GUILESS_MAIN(PlanFileTest)
#include "test_T7_plan_file.moc"
