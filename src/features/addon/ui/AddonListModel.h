// [0.8.0 8.4] specs/features/0.8.0-addon-code.md
#pragma once
#include <QAbstractListModel>
#include <QByteArray>
#include <QHash>
#include <QStringList>
namespace kgc::addon {
class AddonHost;
/** 앱 설정 → 플러그인의 줄 목록이에요. 차례는 왼쪽 플러그인 쪽과 같은 listed(order, present)예요.
 * 입력: AddonHost(목록·문제·아이콘·플러그인을 켰는지·잠금)와 지금 언어예요.
 * 출력: 줄마다 id·이름·판·만든 이·아이콘·칩·단추 상태(역할 이름 = RowButtons 칸 이름)예요. 값은 읽을 때 AddonLook 함수로 만들어요.
 * 실패: 없어요. plugin.json이 없는 줄은 폴더 이름으로 보여요.
 */
class AddonListModel : public QAbstractListModel {
    Q_OBJECT
public:
    enum class Role {
        Id = Qt::UserRole + 1, Name, Version, Author, Icon, Dim, SourceText, ChipText, ChipLevel, UpdateText, ProblemCount, On,
        CanMoveUp, CanMoveDown, ShowSwitch, CanSwitch, ShowCheckUpdate, CanCheckUpdate, ShowUpdate, CanUpdate, CanRemove,
        ShowRollback, CanRollback, CanCopyProblems, BlockedHint, HasPanel, State
    };
    /** 목록 모델을 만들어요. 줄은 reset()을 부를 때 목록에서 읽어요.
     * 입력: 호스트와 부모(AddonController)예요.
     * 출력: 빈 모델이에요.
     * 실패: 없어요.
     */
    AddonListModel(AddonHost& host, QObject* parent);
    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;
    /** 줄 수가 바뀌었을 때(스캔, 다시 읽기, 하나가 빠짐) 목록을 통째로 다시 읽어요.
     * 입력: 없음.
     * 출력: 모델 reset이에요.
     * 실패: 없어요.
     */
    void reset();
    /** ▲▼로 한 줄이 delta칸 옮겨진 것을 알려요(beginMoveRows). 목록의 차례가 그 옮김과 다르면 reset해요.
     * 입력: 옮긴 플러그인 폴더 이름과 −1·+1이에요.
     * 출력: 줄 옮김과 모든 줄의 dataChanged(▲▼ 흐림이 맨 위·맨 아래 줄에서 바뀌어요)예요.
     * 실패: 없어요. 옮겨지지 않았으면 아무것도 하지 않아요.
     */
    void moved(const QString& id, int delta);
    /** 한 플러그인의 기록이 바뀐 것을 알려요. 그 이름이 목록에 새로 들어왔거나 빠졌으면 reset해요.
     * 입력: 플러그인 폴더 이름이에요.
     * 출력: 그 줄의 dataChanged, 또는 reset이에요.
     * 실패: 없어요.
     */
    void changed(const QString& id);
    /** 모든 줄의 글을 다시 읽게 해요(언어 바뀜).
     * 입력: 없음.
     * 출력: 모든 줄의 dataChanged예요.
     * 실패: 없어요.
     */
    void refreshAll();
    /** 시동과 설치 작업이 바뀐 것을 알려요: 모든 줄의 단추(누를 수 있음·흐린 까닭)를 다시 읽게 해요.
     * 입력: 아무 기체라도 시동인지(armed)와 설치 작업이 도는지(jobRunning)예요.
     * 출력: 값이 바뀌었으면 모든 줄의 dataChanged예요.
     * 실패: 없어요.
     */
    void setContext(bool armed, bool jobRunning);
private:
    AddonHost& host_;
    QStringList order_;                            // 보이는 차례의 폴더 이름
    bool armed_ = false;
    bool jobRunning_ = false;
};
}
