// [0.8.0 2.5.1] specs/features/0.8.0-addon-code.md
// [0.7.0 6.6 6.14] specs/features/0.7.0-mission-code.md
// [0.7.0 6.1 6.4 6.5] specs/features/0.7.0-mission.md
#pragma once
#include "SavedPlans.h"
#include <kgc/mission/MissionEditor.h>
#include <kgc/vehicle/firmware/MissionRules.h>
#include <kgc/ui/Navigator.h>
#include <QAbstractItemModel>
#include <QGeoCoordinate>
#include <QList>
#include <QPointer>
#include <QQmlEngine>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <QVariantList>
#include <cstdint>
namespace kgc::mission {
class MissionRowModel;
/** 전역 초안을 미션 탭·편집 띠·상단바 메뉴·지도 레이어의 표시값으로 옮기고 편집기의 고치는 함수를 불러요.
 * 입력: 전역 편집기(초안·줄 셈·종류·경고·관계·되돌리기·끌기의 신호), 탐색(패널 닫기·우 탭 열기), 유도 한계 설정 둘이에요.
 * 출력: 이름·별표·거리 글·끝 고르기·경고·종류·입력란 값과 줄 목록 모델, 키·보기·토스트 요청 신호예요.
 *       판정은 편집기가 맡고, 화면 글은 읽을 때마다 그때 언어로 만들어요(번역 문맥 "Mission").
 * 실패: 파일 열기·저장 실패는 toast로 알려요. 편집기가 거부한 고침은 아무것도 바꾸지 않아요.
 */
class MissionEditController : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON
    Q_PROPERTY(bool editing READ editing NOTIFY editingChanged)
    Q_PROPERTY(QAbstractItemModel* rows READ rows CONSTANT)
    Q_PROPERTY(QStringList firmwareNames READ firmwareNames CONSTANT)
    Q_PROPERTY(double altitudeFrom READ altitudeFrom CONSTANT)
    Q_PROPERTY(double altitudeTo READ altitudeTo CONSTANT)
    Q_PROPERTY(int holdTo READ holdTo CONSTANT)
    Q_PROPERTY(QUrl plansFolder READ plansFolder CONSTANT)
    Q_PROPERTY(double doubleTapPx READ doubleTapPx CONSTANT)
    Q_PROPERTY(int selectedId READ selectedId NOTIFY selectedChanged)
    Q_PROPERTY(bool canUndo READ canUndo NOTIFY historyChanged)
    Q_PROPERTY(bool canRedo READ canRedo NOTIFY historyChanged)
    Q_PROPERTY(QString title READ title NOTIFY draftChanged)
    Q_PROPERTY(bool starred READ starred NOTIFY draftChanged)
    Q_PROPERTY(bool empty READ empty NOTIFY draftChanged)
    Q_PROPERTY(bool hasWaypoint READ hasWaypoint NOTIFY draftChanged)
    Q_PROPERTY(QString statsText READ statsText NOTIFY draftChanged)
    Q_PROPERTY(QUrl saveUrl READ saveUrl NOTIFY draftChanged)
    Q_PROPERTY(bool hasFile READ hasFile NOTIFY draftChanged)
    Q_PROPERTY(QVariantList endChoices READ endChoices NOTIFY endChanged)
    Q_PROPERTY(int endIndex READ endIndex NOTIFY endChanged)
    Q_PROPERTY(QString warningText READ warningText NOTIFY warningChanged)
    Q_PROPERTY(bool kindChoosable READ kindChoosable NOTIFY kindChanged)
    Q_PROPERTY(int firmwareIndex READ firmwareIndex NOTIFY kindChanged)
    Q_PROPERTY(QStringList classNames READ classNames NOTIFY kindChanged)
    Q_PROPERTY(int classIndex READ classIndex NOTIFY kindChanged)
    Q_PROPERTY(int selectedIndex READ selectedIndex NOTIFY fieldsChanged)
    Q_PROPERTY(int fieldKind READ fieldKind NOTIFY fieldsChanged)
    Q_PROPERTY(QString fieldTitle READ fieldTitle NOTIFY fieldsChanged)
    Q_PROPERTY(bool altitudeShown READ altitudeShown NOTIFY fieldsChanged)
    Q_PROPERTY(double altitude READ altitude NOTIFY fieldsChanged)
    Q_PROPERTY(QString altitudeWarning READ altitudeWarning NOTIFY fieldsChanged)
    Q_PROPERTY(bool holdShown READ holdShown NOTIFY fieldsChanged)
    Q_PROPERTY(int hold READ hold NOTIFY fieldsChanged)
    Q_PROPERTY(bool canApplyAltitude READ canApplyAltitude NOTIFY fieldsChanged)
    Q_PROPERTY(QString detailText READ detailText NOTIFY fieldsChanged)
    Q_PROPERTY(QVariantList savedPlans READ savedPlans NOTIFY savedPlansChanged)
public:
    /** 입력: 전역 편집기(부모)와 탐색이에요. 출력: 편집기가 소유하고 그 신호를 듣는 컨트롤러예요. 실패: 두 번 만들면 프로그래밍 오류예요. */
    MissionEditController(MissionEditor& editor, kgc::ui::Navigator& navigator);
    /** 입력: QML 엔진과 스크립트 엔진이에요. 출력: 앱 엔진이면 C++가 소유하는 그 객체, 다른 엔진(플러그인 엔진)이면 nullptr이에요. 실패: 앱 엔진인데 등록 전이거나 다른 스레드의 엔진이면 프로그래밍 오류예요. */
    static MissionEditController* create(QQmlEngine* engine, QJSEngine* scriptEngine);
    /** 입력: 없어요. 출력: 앱에 하나인 컨트롤러예요(MissionOverlay·MissionController가 써요). 실패: 아직 없으면 nullptr이에요. */
    static MissionEditController* instance();
    /** 입력: 없어요. 출력: 묶인 전역 편집기예요. 실패: 없어요. */
    MissionEditor& editor() const;

    /** 입력: 없어요. 출력: 편집이 켜졌으면 참이에요. 실패: 없어요. */
    bool editing() const;
    /** 입력: 없어요. 출력: 줄 목록 모델(MissionRowModel)이에요. 실패: 없어요. */
    QAbstractItemModel* rows() const;
    /** 입력: 없어요. 출력: 고를 수 있는 펌웨어 이름(FirmwarePluginFactory::choices 차례)이에요. 실패: 없어요. */
    QStringList firmwareNames() const;
    /** 입력: 없어요. 출력: 고도 입력의 아래 끝 1 m예요. 실패: 없어요. */
    double altitudeFrom() const;
    /** 입력: 없어요. 출력: 고도 입력의 위 끝 5000 m예요. 실패: 없어요. */
    double altitudeTo() const;
    /** 입력: 없어요. 출력: 대기 시간 입력의 위 끝 65535 s예요. 실패: 없어요. */
    int holdTo() const;
    /** 입력: 없어요. 출력: 데이터 폴더 missions의 주소(파일 창의 처음 폴더)예요. 실패: 없어요. */
    QUrl plansFolder() const;
    /** 입력: 없어요. 출력: 둘째 누름을 무시하는 거리 10 px예요. 실패: 없어요. */
    double doubleTapPx() const;
    /** 입력: 없어요. 출력: 고른 줄 id나 kTopRow·kBottomRow, 없으면 0이에요. 실패: 없어요. */
    int selectedId() const;
    /** 입력: 없어요. 출력: 되돌릴 단계가 있으면 참이에요. 실패: 없어요. */
    bool canUndo() const;
    /** 입력: 없어요. 출력: 다시 할 단계가 있으면 참이에요. 실패: 없어요. */
    bool canRedo() const;
    /** 입력: 없어요. 출력: "미션: <이름>"(별표는 붙이지 않아요)이에요. 실패: 없어요. */
    QString title() const;
    /** 입력: 없어요. 출력: 이름 뒤에 별표를 붙일지예요. 실패: 없어요. */
    bool starred() const;
    /** 입력: 없어요. 출력: 초안에 줄이 없으면 참이에요. 실패: 없어요. */
    bool empty() const;
    /** 입력: 없어요. 출력: 웨이포인트 줄이 있으면 참이에요. 실패: 없어요. */
    bool hasWaypoint() const;
    /** 입력: 없어요. 출력: "%1 · 약 %2분"이에요. 실패: 거리가 0이면 빈 글이에요. */
    QString statsText() const;
    /** 입력: 없어요. 출력: 열거나 저장한 파일, 없으면 missions 폴더의 "<이름>.plan" 주소예요. 실패: 없어요. */
    QUrl saveUrl() const;
    /** 입력: 없어요. 출력: 초안에 파일이 있으면 참이에요. 실패: 없어요. */
    bool hasFile() const;
    /** 입력: 없어요. 출력: {command, title} 목록(그 종류가 내지 않는 지금 끝 → 그 종류의 끝 → 끝 줄 없이 0)이에요. 실패: 없어요. */
    QVariantList endChoices() const;
    /** 입력: 없어요. 출력: 지금 끝 줄의 명령(없으면 0)의 endChoices 자리예요. 실패: 없어요. */
    int endIndex() const;
    /** 입력: 없어요. 출력: 탭의 경고 줄 글이에요. 실패: 경고가 없으면 빈 글이에요. */
    QString warningText() const;
    /** 입력: 없어요. 출력: 종류를 아는 기체가 없어 종류를 고를 수 있으면 참이에요. 실패: 없어요. */
    bool kindChoosable() const;
    /** 입력: 없어요. 출력: 지금 펌웨어의 firmwareNames 자리예요. 실패: 없으면 −1이에요. */
    int firmwareIndex() const;
    /** 입력: 없어요. 출력: "멀티콥터"·"비행기"·"VTOL"·"기타"예요. 실패: 없어요. */
    QStringList classNames() const;
    /** 입력: 없어요. 출력: 지금 종류의 classNames 자리예요. 실패: 모르는 종류는 −1이에요. */
    int classIndex() const;
    /** 입력: 없어요. 출력: 고른 줄의 rows 자리예요. 실패: 없으면 −1이에요. */
    int selectedIndex() const;
    /** 입력: 없어요. 출력: 고른 줄의 RowKind 값, 위 가짜 줄 −2, 아래 가짜 줄 −3이에요. 실패: 없으면 −1이에요. */
    int fieldKind() const;
    /** 입력: 없어요. 출력: "2 웨이포인트"처럼 번호와 이름, 가짜 줄은 이름뿐이에요. 실패: 없으면 빈 글이에요. */
    QString fieldTitle() const;
    /** 입력: 없어요. 출력: 고른 줄이 프레임 3의 이륙·웨이포인트면 참이에요. 실패: 없어요. */
    bool altitudeShown() const;
    /** 입력: 없어요. 출력: 고도 칸의 값(m)이에요. 실패: 고도 칸이 없으면 NaN이에요. */
    double altitude() const;
    /** 입력: 없어요. 출력: 고른 줄의 고도가 유도 한계나 1~5000 m 밖이면 그 글이에요. 실패: 아니면 빈 글이에요. */
    QString altitudeWarning() const;
    /** 입력: 없어요. 출력: 고른 줄이 웨이포인트이고 그 종류가 대기 시간을 지키면 참이에요. 실패: 없어요. */
    bool holdShown() const;
    /** 입력: 없어요. 출력: 대기 시간 칸의 값(초)이에요. 실패: 칸이 없으면 0이에요. */
    int hold() const;
    /** 입력: 없어요. 출력: 고도 칸이 있고 param7이 고른 줄의 고도와 다른 웨이포인트가 있으면 참이에요. 실패: 없어요. */
    bool canApplyAltitude() const;
    /** 입력: 없어요. 출력: 읽기 전용 줄의 값, 패턴 줄은 "패턴 항목 보내기 불가"예요. 실패: 그 밖은 빈 글이에요. */
    QString detailText() const;
    /** 입력: 없어요. 출력: refreshSaved가 읽은 {name, url} 목록이에요. 실패: 없어요. */
    QVariantList savedPlans() const;

    /** 새 미션을 만들고 편집을 켜요(상단바 메뉴 "새 미션").
     * 입력: 없어요. 출력: 이륙 50 m와 기본 끝 줄의 새 초안이에요. 실패: 끄는 중이면 편집기가 거부해요.
     * 흐름:
     *   1. MissionEditor::newMission — 한 단계로 새 문서를 만들어요.
     *   2. enter — 편집을 켜고 미션 탭과 키를 가져와요.
     */
    Q_INVOKABLE void newMission();
    /** 편집을 켜요(메뉴 "편집", 탭 "편집", 파일 열기 뒤).
     * 입력: 없어요. 출력: 편집이 켜지고 패널이 닫히고 미션 탭이 열려요. 실패: 없어요.
     * 흐름:
     *   1. MissionEditor::setEditing(true) — 편집을 켜요.
     *   2. Navigator::open("") — 열린 좌 메뉴 패널을 닫아요.
     *   3. Navigator::openTab("mission") — 우 사이드바가 미션 탭을 보여요.
     *   4. takeKeys — 제어 단추가 있는 지도 부품이 키를 받게 해요.
     */
    Q_INVOKABLE void enter();
    /** 편집을 꺼요(띠·탭의 "완료", Esc). 입력: 없어요. 출력: 끌던 것은 놓은 것으로 남아요. 실패: 없어요.
     * 흐름:
     *   1. MissionEditor::setEditing(false) — 끌기를 남기고 편집을 꺼요.
     */
    Q_INVOKABLE void leave();
    /** .plan 파일을 열어 초안으로 해요(파일 열기 창, 저장된 미션).
     * 입력: 파일 주소 url이에요. 출력: 열었으면 참이고 편집이 켜지고 보기를 옮겨요.
     * 실패: 못 열면 "미션 파일 열기 실패. <이유>" 토스트이고 거짓이에요.
     * 흐름:
     *   1. MissionEditor::openFile — 파일을 읽어 한 단계로 초안을 바꿔요.
     *   2. 실패면 toast(x4 + 이유, 항목 번호는 failedItem)를 내고 끝나요.
     *   3. enter — 편집을 켜요.
     *   4. viewWanted — 지도가 초안 쪽으로 보기를 옮기게 해요.
     */
    Q_INVOKABLE bool openPlan(const QUrl& url);
    /** 초안을 연 파일에 저장해요(메뉴 "저장").
     * 입력: 없어요. 출력: 저장했으면 "파일 저장 완료" 토스트이고 참이에요.
     * 실패: 파일이 없으면 거짓이고, 쓰지 못하면 "미션 파일 저장 실패. <이유>" 토스트이고 거짓이에요.
     * 흐름:
     *   1. MissionEditor::saveFile — 문서의 파일에 통째로 써요.
     *   2. 성공이면 toast(x6), 실패면 toast(x5 + 이유)예요.
     */
    Q_INVOKABLE bool save();
    /** 초안을 고른 이름으로 저장해요(저장 창). 입력: 파일 주소 url이에요(".plan"이 없으면 붙여요). 출력·실패: save와 같아요.
     * 흐름:
     *   1. 이름이 ".plan"으로 끝나지 않으면(대소문자는 보지 않아요) 붙여요.
     *   2. MissionEditor::saveFile — 그 파일에 써요. 토스트는 save와 같아요.
     */
    Q_INVOKABLE bool saveAs(const QUrl& url);
    /** 메뉴의 저장된 미션을 다시 읽어요(상단바 메뉴를 열 때). 입력: 없어요. 출력: 바뀌었으면 savedPlansChanged예요. 실패: 폴더가 없으면 빈 목록이에요.
     * 흐름:
     *   1. savedPlans(Paths::missions(), kSavedPlanLimit) — missions 폴더의 .plan을 최근 것부터 읽어요.
     *   2. 앞에 읽은 목록과 다르면 savedPlansChanged를 내요.
     */
    Q_INVOKABLE void refreshSaved();
    /** 펌웨어만 바꿔 종류를 골라요(탭의 펌웨어 내림 목록). 입력: firmwareNames 자리 index예요. 출력: 한 단계로 초안의 종류가 바뀌어요. 실패: 범위 밖이면 아무것도 안 해요.
     * 흐름:
     *   1. 지금 kind()에서 autopilot만 바꿔요.
     *   2. MissionEditor::chooseKind — 한 단계로 종류를 바꾸고 이륙·끝 줄을 그 종류에 맞춰요.
     */
    Q_INVOKABLE void chooseFirmware(int index);
    /** 기체 종류만 바꿔 종류를 골라요(탭의 종류 내림 목록). 입력: classNames 자리 index예요. 출력: 한 단계로 초안의 종류가 바뀌어요. 실패: 범위 밖이면 아무것도 안 해요.
     * 흐름:
     *   1. 지금 kind()에서 기체 종류만 바꿔요.
     *   2. MissionEditor::chooseKind — 한 단계로 종류를 바꾸고 이륙·끝 줄을 그 종류에 맞춰요.
     */
    Q_INVOKABLE void chooseClass(int index);
    /** 줄이나 가짜 줄을 골라요(목록의 줄, 지도 표식). 입력: 줄 id예요. 출력: MissionEditor::select와 같아요. 실패: 없어요.
     * 흐름:
     *   1. MissionEditor::select — 있는 줄·가짜 줄이면 고르고, 아니면 고른 것이 없어져요.
     */
    Q_INVOKABLE void select(int id);
    /** 지도 빈 곳 누름으로 웨이포인트를 넣어요. 입력: 땅 점 coordinate예요. 출력: 넣었으면 참이에요. 실패: 편집기가 거부하면 거짓이에요.
     * 흐름:
     *   1. MissionEditor::insertWaypoint — 고른 줄 뒤에 물려받은 고도의 점을 넣고 골라요.
     */
    Q_INVOKABLE bool addAt(const QGeoCoordinate& coordinate);
    /** + 손잡이 누름으로 구간 둘째 줄 앞에 점을 넣어요. 입력: 둘째 줄 id와 땅 점이에요. 출력: 넣었으면 참이에요. 실패: 편집기가 거부하면 거짓이에요.
     * 흐름:
     *   1. MissionEditor::insertBefore — 그 줄 앞에 점을 넣고 골라요.
     */
    Q_INVOKABLE bool insertBefore(int id, const QGeoCoordinate& coordinate);
    /** 줄을 지워요(줄 단추, Delete). 입력: 줄 id예요. 출력: MissionEditor::remove와 같아요. 실패: 편집기가 거부하면 아무것도 안 해요.
     * 흐름:
     *   1. MissionEditor::remove — 한 단계로 줄을 빼고, 그 줄로 가던 점프는 대상이 없어지고, 같은 자리의 줄을 골라요.
     */
    Q_INVOKABLE void remove(int id);
    /** 줄을 한 칸 옮겨요(위·아래 단추). 입력: 줄 id와 방향 by(-1·+1)예요. 출력: MissionEditor::move와 같아요. 실패: 갈 데가 없으면 아무것도 안 해요.
     * 흐름:
     *   1. MissionEditor::move — 이륙과 끝 사이에서 이웃 줄과 맞바꿔요(한 단계).
     */
    Q_INVOKABLE void move(int id, int by);
    /** 맨 위에 이륙을 넣어요("이륙 추가"). 입력: 없어요. 출력: MissionEditor::addTakeoff와 같아요. 실패: 편집기가 거부하면 아무것도 안 해요.
     * 흐름:
     *   1. MissionEditor::addTakeoff — 그 종류의 이륙 50 m를 맨 앞에 넣고 골라요(한 단계).
     */
    Q_INVOKABLE void addTakeoff();
    /** 끝을 골라요(끝 내림 목록). 입력: endChoices 자리 index예요. 출력: MissionEditor::setEnd(그 명령)예요. 실패: 범위 밖이면 아무것도 안 해요.
     * 흐름:
     *   1. endChoices의 그 자리에서 명령을 읽어요(0 = 끝 줄 없이).
     *   2. MissionEditor::setEnd — 한 단계로 끝 줄을 넣거나 바꾸거나 빼요.
     */
    Q_INVOKABLE void chooseEnd(int index);
    /** 줄의 고도를 바꿔요(고도 칸). 입력: 줄 id와 m예요. 출력: MissionEditor::setAltitude와 같아요. 실패: 편집기가 거부하면 아무것도 안 해요.
     * 흐름:
     *   1. MissionEditor::setAltitude — 0.1 m로 맞춘 값이 1~5000 m 안이고 지금 값과 다르면 한 단계로 바꿔요.
     */
    Q_INVOKABLE void setAltitude(int id, double meters);
    /** 웨이포인트의 대기 시간을 바꿔요(대기 칸). 입력: 줄 id와 초예요. 출력: MissionEditor::setHold와 같아요. 실패: 편집기가 거부하면 아무것도 안 해요.
     * 흐름:
     *   1. MissionEditor::setHold — 0~65535 초이고 지금 값과 다르면 한 단계로 param1을 바꿔요.
     */
    Q_INVOKABLE void setHold(int id, int seconds);
    /** 고른 줄의 고도를 모든 웨이포인트에 적용해요("모든 웨이포인트에 이 고도 적용"). 입력: 없어요. 출력: MissionEditor::applyAltitude(selectedId)예요.
     * 실패: 바뀌는 줄이 없으면 아무것도 안 해요.
     * 흐름:
     *   1. MissionEditor::applyAltitude — 고른 줄의 param7을 웨이포인트 줄마다 setEntryAltitude로 써요(한 단계).
     */
    Q_INVOKABLE void applyAltitude();
    /** 한 단계 되돌려요(띠, Ctrl+Z). 입력: 없어요. 출력: MissionEditor::undo와 같아요. 실패: 없어요.
     * 흐름:
     *   1. MissionEditor::undo — 앞 단계의 초안으로 돌아가요. 고른 id가 없어졌으면 고른 것이 없어져요.
     */
    Q_INVOKABLE void undo();
    /** 되돌린 단계를 다시 해요(띠, Ctrl+Shift+Z·Ctrl+Y). 입력: 없어요. 출력: MissionEditor::redo와 같아요. 실패: 없어요.
     * 흐름:
     *   1. MissionEditor::redo — 되돌린 단계의 초안으로 다시 가요.
     */
    Q_INVOKABLE void redo();
    /** 표식이나 H를 끌기 시작해요(지도에서 누른 채 움직이면 불러요). 입력: 줄 id나 kHomeRow예요. 출력: 시작했으면 참이에요. 실패: 편집기가 거부하면 거짓이에요.
     * 흐름:
     *   1. MissionEditor::beginDrag — 시작 때 초안을 쥐고 그 줄을 골라요.
     */
    Q_INVOKABLE bool beginDrag(int id);
    /** + 손잡이로 점을 넣고 끌기 시작해요. 입력: 둘째 줄 id와 땅 점이에요. 출력: 새 줄 id예요. 실패: 편집기가 거부하면 0이에요.
     * 흐름:
     *   1. MissionEditor::beginInsertDrag — 단계 없이 그 줄 앞에 점을 넣고 바로 그 점을 끌어요.
     */
    Q_INVOKABLE int beginInsertDrag(int beforeId, const QGeoCoordinate& coordinate);
    /** 끌던 것을 옮겨요. 입력: 끌던 id와 땅 점이에요. 출력: 옮겼으면 참이에요. 실패: 끌던 것이 아니면 거짓이에요.
     * 흐름:
     *   1. MissionEditor::dragTo — 단계 없이 줄의 점이나 계획 홈의 위도·경도를 옮겨요.
     */
    Q_INVOKABLE bool dragTo(int id, const QGeoCoordinate& coordinate);
    /** 끌기를 끝내요. 입력: 남길지 keep(놓음 참, Esc 거짓)이에요. 출력: MissionEditor::endDrag와 같아요. 실패: 없어요.
     * 흐름:
     *   1. MissionEditor::endDrag — 놓으면 움직인 끌기를 한 단계로 남기고, Esc면 시작 때 초안으로 돌려요.
     */
    Q_INVOKABLE void endDrag(bool keep);
    /** 입력: 없어요. 출력: 끌고 있는 id(줄·kHomeRow), 없으면 0이에요. 실패: 없어요. */
    Q_INVOKABLE int dragId() const;
    /** 키를 지도 쪽 missionKeys로 돌려요(띠·탭 단추를 누른 뒤). 입력: 없어요. 출력: 편집 중이면 keysWanted예요. 실패: 편집이 꺼져 있으면 아무것도 안 해요.
     * 흐름:
     *   1. 편집 중이면 keysWanted를 내요. 지도 부품이 missionKeys에 초점을 줘요.
     */
    Q_INVOKABLE void takeKeys();
signals:
    // 아래 아홉은 그 신호에 묶인 프로퍼티들을 다시 읽게 하고, dragChanged는 끌기가 시작되거나 끝났음을 알려요.
    void editingChanged();
    void selectedChanged();
    void historyChanged();
    void draftChanged();
    void endChanged();
    void warningChanged();
    void kindChanged();
    void fieldsChanged();
    void savedPlansChanged();
    void dragChanged();
    /** 입력: 없어요. 출력: 제어 단추가 있는 지도 부품의 missionKeys가 초점을 가져가게 해요. 실패: 없어요. */
    void keysWanted();
    /** 입력: 없어요. 출력: 지도 부품이 초안이 보이게 보기를 옮기게 해요(viewFit). 실패: 없어요. */
    void viewWanted();
    /** 입력: 보일 글 text예요. 출력: 미션 토스트를 띄우게 해요. 실패: 없어요. */
    void toast(const QString& text);
private:
    std::uint16_t endCommandNow() const;   // 지금 끝 줄의 명령이고, 끝 줄이 없으면 0이에요
    QList<std::uint16_t> endCommandsNow() const;
    void refreshEnd();
    bool refreshStats();
    bool saveTo(const QString& path);
    int selectedRow() const;            // 고른 초안 줄의 자리이고, 없으면 −1이에요
    inline static QPointer<MissionEditController> instance_;   // 지워지면 저절로 비어요(FlyController와 같은 방식)
    MissionEditor& editor_;
    kgc::ui::Navigator& navigator_;
    MissionRowModel* rows_;
    QList<std::uint16_t> endSeen_;      // endChanged를 낸 끝 목록의 명령들이에요
    int endIndexSeen_ = -1;
    kgc::vehicle::firmware::EndWithoutItem endNoneSeen_ = kgc::vehicle::firmware::EndWithoutItem::Unknown;
    QString statsSeen_;
    QList<SavedPlan> saved_;
};
}
