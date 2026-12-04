// [0.8.0 2.5.4] specs/features/0.8.0-addon-code.md
#pragma once
#include <kgc/app/errors/Result.h>
#include <QAbstractListModel>
#include <QStringList>
#include <QUrl>
#include <memory>
class QQmlEngine;
class QQuickWindow;
// 메타 객체의 호출 결과에는 완전한 형이 필요하므로 생성 코드에서만 헤더를 읽어요.
Q_MOC_INCLUDE(<QQuickWindow>)
namespace kgc::ui {
class PanelProvider;
/** 좌 메뉴 둘째 쪽 하나(이름·아이콘·색 묶음·머리줄·빈 쪽)를 적어요.
 * 입력: 둘째 쪽을 가진 기능이 setPage로 한 번 넘겨요. titleKey는 번역 문맥 "Menu"의 한국어 원문이에요.
 * 출력: 셸의 전환 칸과 둘째 쪽이 읽어요.
 * 실패: titleKey가 비면 셸이 전환 칸을 숨기고 늘 첫 쪽을 보여요.
 */
struct RuntimePage {
    QString titleKey;          // 번역 문맥 "Menu"
    QUrl icon;
    QString tint;              // "" 또는 Theme 토큰 묶음 이름("addon")
    QUrl headerComponent;      // 쪽 머리줄(펼친 메뉴에서만)
    QUrl emptyComponent;       // 항목이 없을 때
};
/** 둘째 쪽 항목 하나의 모양과 누름을 적어요.
 * 입력: 공급자가 add·update로 넘겨요. 글은 지금 언어로 된 글 그대로예요.
 * 출력: 셸의 좌 메뉴 항목과 가운데 머리줄·오류 카드가 역할로 읽어요.
 * 실패: 없음.
 */
struct RuntimePanelEntry {
    QString id;                // 공급자 앞머리를 붙인 고유 id("addon:<folderName>")
    QString title;             // 지금 언어로 된 글 그대로
    QUrl icon;
    QString tint;              // ""(메뉴 모양) 또는 Theme 토큰 묶음 이름("addon")
    QString statusText;        // 오른쪽의 짧은 글
    QString statusKind;        // "" | "dim"(누를 수 없음) | "error"(빨간 칩)
    bool enabled = true;       // "dim"이면 거짓
    bool hasItem = true;       // 거짓: 누르면 detailPanel/detailArg를 연다
    QString subtitle;          // 가운데 머리줄의 부가 글
    QString problemText;       // 문제 하나의 자리와 글(§8.5), 가운데 오류 카드에 보임
    QString detailPanel;       // Navigator 패널 id("appSettings")
    QString detailArg;         // 그 인자("addons/<folderName>")
};
/** 좌 메뉴 둘째 쪽의 항목 목록이자, 셸과 공급자 사이에서 가운데 패널 창을 주고받는 등록부예요.
 * 입력: 공급자 기능의 setPage·add·update·remove·setOrder·setProvider·detach·resetItem, 셸의 window·release·snapshot이에요.
 * 출력: 항목 모델(역할 id title icon tint statusText statusKind enabled hasItem subtitle problemText detailPanel detailArg),
 *       쪽 프로퍼티, 떼기 요청·다시 열기·지워짐 신호, 앱 엔진의 멈춘 그림 공급자 "runtimePanel"이에요.
 * 실패: 같은 id 더하기는 DuplicateId, 모르는 id 고치기·지우기는 UnknownId예요. 창을 못 받으면 셸이 오류 카드를 보여요.
 */
class RuntimePanelRegistry : public QAbstractListModel {
    Q_OBJECT
    Q_PROPERTY(QString pageTitleKey READ pageTitleKey NOTIFY pageChanged)
    Q_PROPERTY(QUrl pageIcon READ pageIcon NOTIFY pageChanged)
    Q_PROPERTY(QString pageTint READ pageTint NOTIFY pageChanged)
    Q_PROPERTY(QUrl headerComponent READ headerComponent NOTIFY pageChanged)
    Q_PROPERTY(QUrl emptyComponent READ emptyComponent NOTIFY pageChanged)
public:
    enum class Role { Id = Qt::UserRole + 1, Title, Icon, Tint, StatusText, StatusKind, Enabled, HasItem, Subtitle,
                      ProblemText, DetailPanel, DetailArg };
    /** 빈 등록부를 만들고 앱 엔진에 멈춘 그림 공급자 "runtimePanel"을 달아요.
     * 입력: 앱 엔진(시험은 nullptr)과 부모 객체예요.
     * 출력: 항목과 쪽이 없는 등록부예요. 그림 공급자는 앱 엔진에만 달려 플러그인 엔진은 읽지 못해요.
     * 실패: 없음. nullptr 엔진이면 그림 공급자를 달지 않아요.
     */
    explicit RuntimePanelRegistry(QQmlEngine* appEngine, QObject* parent = nullptr);   // appEngine에 그림 공급자 "runtimePanel"을 단다; 시험은 nullptr
    /** 등록부를 지워요. 그림 저장소는 엔진이 든 그림 공급자와 함께 쓰므로 둘 다 사라질 때 지워져요.
     * 입력: 없음.
     * 출력: 없음.
     * 실패: 없음.
     */
    ~RuntimePanelRegistry() override;
    /** 둘째 쪽 이름의 번역 원문을 알려줘요.
     * 입력: 없음.
     * 출력: 문맥 "Menu"의 원문이에요.
     * 실패: 쪽을 등록하지 않았으면 빈 글이에요.
     */
    QString pageTitleKey() const;
    /** 둘째 쪽 아이콘을 알려줘요.
     * 입력: 없음.
     * 출력: 아이콘 주소예요.
     * 실패: 쪽이 없으면 빈 주소예요.
     */
    QUrl pageIcon() const;
    /** 둘째 쪽의 색 묶음 이름을 알려줘요.
     * 입력: 없음.
     * 출력: Theme 토큰 묶음 이름("addon") 또는 빈 글이에요.
     * 실패: 쪽이 없으면 빈 글이에요.
     */
    QString pageTint() const;
    /** 펼친 메뉴에서 둘째 쪽 위에 둘 머리줄 QML 주소를 알려줘요.
     * 입력: 없음.
     * 출력: QML 주소예요.
     * 실패: 쪽이 없으면 빈 주소예요.
     */
    QUrl headerComponent() const;
    /** 항목이 없을 때 둘 빈 쪽 QML 주소를 알려줘요.
     * 입력: 없음.
     * 출력: QML 주소예요.
     * 실패: 쪽이 없으면 빈 주소예요.
     */
    QUrl emptyComponent() const;
    /** 둘째 쪽을 정해요(공급자가 한 번).
     * 입력: 쪽 정보예요.
     * 출력: 없음. pageChanged를 내요.
     * 실패: 없음.
     */
    void setPage(RuntimePage page);
    /** 항목을 끝에 더해요.
     * 입력: 항목이에요.
     * 출력: 성공이면 끝에 붙이고 rowsInserted를 내요.
     * 실패: 같은 id가 있으면 DuplicateId이고 바뀌는 것이 없어요.
     */
    kgc::app::errors::Result<void> add(RuntimePanelEntry entry);      // DuplicateId
    /** 같은 id의 행을 통째로 바꿔요.
     * 입력: 새 항목이에요.
     * 출력: 성공이면 그 행의 dataChanged 하나를 내요.
     * 실패: 없는 id면 UnknownId예요.
     */
    kgc::app::errors::Result<void> update(RuntimePanelEntry entry);   // UnknownId; 그 행의 dataChanged
    /** 항목을 빼요.
     * 입력: 항목 id예요.
     * 출력: 성공이면 rowsRemoved 뒤에 removed(id)를 내요.
     * 실패: 없는 id면 UnknownId예요.
     */
    kgc::app::errors::Result<void> remove(const QString& id);         // UnknownId; 행이 빠진 뒤 removed(id)
    /** 항목 차례를 바꿔요.
     * 입력: 앞에 둘 id 목록(같은 id가 또 나오면 처음 것만, 모르는 id는 무시)이에요.
     * 출력: 나머지는 지금 차례로 뒤에 둬요. 차례가 바뀌었을 때만 layoutAboutToBeChanged·layoutChanged를 한 번 내요.
     * 실패: 없음.
     */
    void setOrder(const QStringList& ids);                            // ids를 그 차례로 앞에, 모르는 id는 무시, 나머지는 제 차례로 뒤에
    /** 패널 창 공급자를 정해요.
     * 입력: 공급자(nullptr이면 없음)예요. 등록부는 공급자를 소유하지 않아요.
     * 출력: 없음.
     * 실패: 없음.
     */
    void setProvider(PanelProvider* provider);
    /** 셸이 가운데 몸통에 붙일 항목의 창을 받아요.
     * 입력: 항목 id예요.
     * 출력: 공급자의 창이에요. CppOwnership을 두고(자바스크립트가 지우지 못하게) 보이는 창으로 기억해요.
     * 실패: 공급자 없음·모르는 id·hasItem 거짓이면 공급자를 부르지 않고 nullptr, 공급자가 못 만들어도 nullptr예요.
     * 흐름:
     * 1. 항목 찾기 — 공급자·id·hasItem을 봐요.
     * 2. PanelProvider::panelWindow — 창을 받아요.
     * 3. QQmlEngine::setObjectOwnership — C++ 소유로 두고 보이는 창으로 기억해요.
     */
    Q_INVOKABLE QQuickWindow* window(const QString& id);   // 셸: 공급자 없음·모르는 id·hasItem 거짓·공급자 실패면 nullptr
    /** 셸이 플러그인 창과 컨테이너를 숨기고 WindowContainer.window = null로 둔 뒤 창을 돌려줘요.
     * 입력: 항목 id예요.
     * 출력: 없음. 기억한 창과 그림을 잊고, 공급자가 있으면 releasePanel(id)를 늘 넘겨요.
     * 실패: 없음. 모르는 id는 공급자가 무시해요.
     */
    Q_INVOKABLE void release(const QString& id);            // 셸: 플러그인 창과 컨테이너를 숨기고 WindowContainer.window = null로 둔 뒤
    /** 보이는 창을 찍어 멈춘 그림 주소를 만들어요(앱 팝업이 몸통을 가리는 동안 셸이 보여요).
     * 입력: 항목 id예요.
     * 출력: image://runtimePanel/<id>/<n> 주소예요. n은 부를 때마다 하나씩 늘어 Image가 다시 읽어요.
     * 실패: 보이는 창이 없으면 빈 주소예요.
     */
    Q_INVOKABLE QUrl snapshot(const QString& id);           // 셸: 보이는 창을 찍어 "image://runtimePanel/<id>/<n>"; 없으면 빈 주소
    /** 공급자가 셸의 release 없이 창을 지우기 전에 셸에게 떼게 해요.
     * 입력: 항목 id예요.
     * 출력: detachRequested(id)를 내고(셸의 처리기가 이 함수 안에서 끝나요) 기억한 창과 그림을 잊어요.
     * 실패: 없음.
     */
    void detach(const QString& id);                         // 공급자: 보이는 창을 지우기 전에; detachRequested(id)가 이 함수가 끝나기 전에 처리됨
    /** 공급자가 원천을 다시 만들었거나 멈췄음을 셸에 알려 다시 window(id)를 부르게 해요.
     * 입력: 항목 id예요.
     * 출력: itemReset(id)를 내요.
     * 실패: 없음.
     */
    void resetItem(const QString& id);                      // 공급자: 원천을 다시 만들었거나 멈췄으면 itemReset(id)
    /** 항목 수를 알려줘요.
     * 입력: 부모 색인(목록이라 늘 빈 색인)이에요.
     * 출력: 행 수예요.
     * 실패: 유효한 부모면 0이에요.
     */
    int rowCount(const QModelIndex& parent = {}) const override;
    /** 한 행의 역할 값을 알려줘요.
     * 입력: 색인과 역할이에요.
     * 출력: 그 항목의 값이에요.
     * 실패: 범위 밖 색인이나 모르는 역할이면 빈 값이에요.
     */
    QVariant data(const QModelIndex& index, int role) const override;
    /** QML이 쓰는 역할 이름을 알려줘요.
     * 입력: 없음.
     * 출력: Qt::UserRole + 1부터 차례인 열두 이름이에요.
     * 실패: 없음.
     */
    QHash<int, QByteArray> roleNames() const override;
signals:
    /** 둘째 쪽 정보가 바뀌었음을 알려요.
     * 입력: 없음.
     * 출력: 없음.
     * 실패: 없음.
     */
    void pageChanged();
    /** 셸에게 지금 그 항목의 창을 떼라고 알려요(같은 스레드의 직접 연결).
     * 입력: 항목 id예요.
     * 출력: 없음.
     * 실패: 없음.
     */
    void detachRequested(const QString& id);
    /** 셸에게 그 항목의 창을 다시 받으라고 알려요.
     * 입력: 항목 id예요.
     * 출력: 없음.
     * 실패: 없음.
     */
    void itemReset(const QString& id);
    /** 항목이 목록에서 빠졌음을 알려요(셸은 그 패널이 열려 있으면 닫아요).
     * 입력: 항목 id예요.
     * 출력: 없음.
     * 실패: 없음.
     */
    void removed(const QString& id);
private:
    struct Private;
    std::unique_ptr<Private> d_;
};
}
