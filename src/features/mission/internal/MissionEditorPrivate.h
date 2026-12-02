// [0.7.0 4.10 4.11 4.12 4.13] specs/features/0.7.0-mission-code.md
#pragma once
#include <kgc/mission/MissionEditor.h>
#include <kgc/mission/MissionService.h>
#include "DraftHistory.h"
#include "MissionPlaces.h"
#include <kgc/vehicle/firmware/FirmwarePlugin.h>
#include <QList>
#include <QMetaObject>
#include <QPointer>
#include <functional>
#include <limits>
#include <map>
#include <memory>
#include <optional>
namespace kgc::mission {
// 편집기의 속이에요. MissionEditor.cpp는 읽는 값과 다시 셈(§4.12), MissionEditorVehicle.cpp는 묶기와 따라가기(§4.13),
// MissionEditorEdits.cpp는 고치기·끌기·되돌리기(§4.11), MissionEditorFiles.cpp는 파일과 종류(§4.14)예요.
struct MissionEditor::Private {
    // H가 planHome의 어느 갈래에서 왔는지예요(§4.5 ①~⑥). 기체의 H(①·②)와 시동 중의 위치(③)를 가리려고 들어요.
    enum class HomeSource { VehicleSpot, VehicleHome, FlyingSpot, Planned, BesideFirst, None };
    // 끌기 하나예요. start는 시작 때 초안이고 되돌리기 단계와 같은 대접을 받아요(§4.11 끌기).
    struct Drag { int id = 0; MissionDraft start; int startSelected = kNoRow; bool moved = false; bool inserted = false; };
    // 바꾸기 전에 쥐어 두고, 바뀐 것만 신호로 알리려고 견주는 값이에요.
    struct Seen { int selected = kNoRow; MissionKind kind; RowWarning warning; HomeChoice home; PlanPlace takeoffHome; QList<RowPlace> places; };

    Private(MissionEditor& self, kgc::vehicle::registry::VehicleRegistry& registry);
    // 아래는 MissionEditor.cpp에 있어요
    const kgc::vehicle::firmware::MissionRules& rulesOf(std::uint8_t autopilot) const;
    std::optional<double> landingValue() const;
    Seen seen() const;
    bool placesMoved(const Seen& before) const;
    void announce(const Seen& before, bool steps);
    bool recompute();
    void followTakeoffHome(bool armed, double yawDeg);
    bool giveLandingPoints(const MissionKind& kind);
    void keepSelection();
    // 아래는 MissionEditorVehicle.cpp에 있어요
    void queueRebind();
    void rebind();
    void leave();
    void connectService();
    void reconcile();
    void listToDraft(bool pushed);
    bool markPlaces(QList<MissionEntry>& entries, const MissionKind& kind, const PlanPlace& reference) const;
    bool markAgain();
    bool comparedAutomatic() const;
    void vehicleMoved();
    void headingMoved();
    void serviceKindChanged();
    void sentRows(const QList<MissionReadBack>& rows);
    void checkDrag();
    void touch();
    // 아래는 MissionEditorEdits.cpp에 있어요
    bool edit(const std::function<bool(MissionDraft& next, int& chosen)>& change);
    void step(const std::optional<MissionDraft>& restored);
    void finishDrag(bool keep);
    int insertAt(int index, double latDeg, double lonDeg, MissionDraft& next) const;

    MissionEditor& q;
    kgc::vehicle::registry::VehicleRegistry& vehicles;
    // autopilot 값마다 하나인 플러그인이에요. 지우지 않아서 rules()의 참조가 늘 유효해요.
    mutable std::map<std::uint8_t, std::unique_ptr<kgc::vehicle::firmware::FirmwarePlugin>> plugins;
    MissionDraft draft;
    MissionRows rows;
    QList<RowPlace> places;
    RowWarning warning;
    HomeChoice home;
    HomeSource source = HomeSource::None;
    bool homeKnown = false;                 // §4.12 4에서 H를 알았는지예요(③인 동안은 앞 셈의 값이 남아요)
    kgc::vehicle::firmware::VehicleClass lastClass = kgc::vehicle::firmware::VehicleClass::Multicopter;   // 지난 셈의 종류예요
    PlanPlace takeoffHome;
    double headingDeg = std::numeric_limits<double>::quiet_NaN();
    bool homeSeen = false;                  // 이 기체의 H를 ①·②로 한 번 봤으면 참이에요
    DraftHistory history;
    bool clean = true;                      // 코드 스펙의 clean_이고, 사용자가 손대지 않았으면 참이에요
    bool listNews = false;                  // 코드 스펙의 listNews_이고, 기체 목록의 내용이 새것이면 참이에요
    DraftRelation relation = DraftRelation::NoVehicle;
    bool star = false;                      // 이 기체에서 별표의 마지막 값이에요(관계가 모름인 동안 보여요. 다시 묶으면 거짓이에요)
    bool starShown = false;                 // relationChanged로 마지막에 알린 starred()예요(다시 묶기가 star를 비워도 견주려고 따로 들어요)
    int selected = kNoRow;
    bool editing = false;
    Drag drag;
    QPointer<MissionService> service;
    bool bound = false;                     // 서비스에 묶여 있으면 참이에요(서비스가 먼저 지워져도 떠남을 알려고 따로 들어요)
    std::optional<MissionKind> vehicleKind; // 묶은 기체에서 마지막으로 안 종류예요
    QList<QMetaObject::Connection> links;
    bool rebindQueued = false;
    int failedItem = 0;
    bool markPending = false;               // 둘째 자리 표시를 기다리면 참이에요(§4.13 5)
    int markDocument = 0;                   // 그 자리 표시를 할 문서예요
};
}
