// [0.8.0 2.5.4] specs/features/0.8.0-addon-code.md
#include <kgc/ui/RuntimePanelRegistry.h>
#include <kgc/ui/PanelProvider.h>
#include <kgc/ui/Errors.h>
#include <QHash>
#include <QImage>
#include <QMutex>
#include <QMutexLocker>
#include <QPointer>
#include <QQmlEngine>
#include <QQuickImageProvider>
#include <QQuickWindow>
#include <algorithm>
namespace kgc::ui {
namespace {
// 등록부와 앱 엔진의 그림 공급자가 함께 쥐는 멈춘 그림 저장소예요. 그림 공급자는 다른 스레드에서 읽을 수 있어 잠가요.
struct StillStore {
    QMutex mutex;
    QHash<QString, QImage> images;
};
// 앱 엔진에만 다는 그림 공급자예요. 주소의 "<id>/<n>"에서 끝의 n을 떼고 그 id의 그림을 줘요.
class StillProvider : public QQuickImageProvider {
public:
    explicit StillProvider(std::shared_ptr<StillStore> store)
        : QQuickImageProvider(QQuickImageProvider::Image), store_(std::move(store)) {}
    QImage requestImage(const QString& id, QSize* size, const QSize&) override
    {
        const auto key = id.left(id.lastIndexOf(QLatin1Char('/')));
        QMutexLocker lock(&store_->mutex);
        const auto image = store_->images.value(key);
        if (size) *size = image.size();
        return image;
    }
private:
    std::shared_ptr<StillStore> store_;
};
}
struct RuntimePanelRegistry::Private {
    RuntimePage page;
    QList<RuntimePanelEntry> rows;
    QPointer<PanelProvider> provider;
    QHash<QString, QPointer<QQuickWindow>> shown;   // 셸에 내준(보이는) 창
    std::shared_ptr<StillStore> stills = std::make_shared<StillStore>();
    quint64 stillCount = 0;
    qsizetype rowOf(const QString& id) const
    {
        for (qsizetype row = 0; row < rows.size(); ++row)
            if (rows[row].id == id) return row;
        return -1;
    }
    void forget(const QString& id)
    {
        shown.remove(id);
        QMutexLocker lock(&stills->mutex);
        stills->images.remove(id);
    }
};
RuntimePanelRegistry::RuntimePanelRegistry(QQmlEngine* appEngine, QObject* parent)
    : QAbstractListModel(parent), d_(std::make_unique<Private>())
{
    if (appEngine) appEngine->addImageProvider(QStringLiteral("runtimePanel"), new StillProvider(d_->stills));
}
RuntimePanelRegistry::~RuntimePanelRegistry() = default;
QString RuntimePanelRegistry::pageTitleKey() const { return d_->page.titleKey; }
QUrl RuntimePanelRegistry::pageIcon() const { return d_->page.icon; }
QString RuntimePanelRegistry::pageTint() const { return d_->page.tint; }
QUrl RuntimePanelRegistry::headerComponent() const { return d_->page.headerComponent; }
QUrl RuntimePanelRegistry::emptyComponent() const { return d_->page.emptyComponent; }
void RuntimePanelRegistry::setPage(RuntimePage page)
{
    d_->page = std::move(page);
    emit pageChanged();
}
kgc::app::errors::Result<void> RuntimePanelRegistry::add(RuntimePanelEntry entry)
{
    if (d_->rowOf(entry.id) >= 0) return std::unexpected(make(UiError::DuplicateId));
    const auto row = static_cast<int>(d_->rows.size());
    beginInsertRows({}, row, row);
    d_->rows.append(std::move(entry));
    endInsertRows();
    return {};
}
kgc::app::errors::Result<void> RuntimePanelRegistry::update(RuntimePanelEntry entry)
{
    const auto row = d_->rowOf(entry.id);
    if (row < 0) return std::unexpected(make(UiError::UnknownId));
    d_->rows[row] = std::move(entry);
    const auto changed = index(static_cast<int>(row));
    emit dataChanged(changed, changed);
    return {};
}
kgc::app::errors::Result<void> RuntimePanelRegistry::remove(const QString& id)
{
    const auto row = d_->rowOf(id);
    if (row < 0) return std::unexpected(make(UiError::UnknownId));
    beginRemoveRows({}, static_cast<int>(row), static_cast<int>(row));
    d_->rows.removeAt(row);
    endRemoveRows();
    emit removed(id);
    return {};
}
void RuntimePanelRegistry::setOrder(const QStringList& ids)
{
    // 새 차례를 행 번호로 먼저 셈해요: ids의 차례로 앞에, 나머지는 지금 차례로 뒤에.
    QList<qsizetype> order;
    for (const auto& id : ids) {
        const auto row = d_->rowOf(id);
        if (row >= 0 && !order.contains(row)) order.append(row);
    }
    for (qsizetype row = 0; row < d_->rows.size(); ++row)
        if (!order.contains(row)) order.append(row);
    bool same = true;
    for (qsizetype row = 0; row < order.size(); ++row) same = same && order[row] == row;
    if (same) return;
    emit layoutAboutToBeChanged();
    QList<RuntimePanelEntry> rows;
    QList<qsizetype> newRowOf(order.size());
    for (qsizetype row = 0; row < order.size(); ++row) {
        rows.append(d_->rows[order[row]]);
        newRowOf[order[row]] = row;
    }
    d_->rows = std::move(rows);
    // layoutChanged의 약속대로 영구 색인을 새 자리로 옮겨요(QML 위임 모델은 힌트 없는 layoutChanged에 위임을 다시 만들어요).
    const auto persistent = persistentIndexList();
    QModelIndexList moved;
    for (const auto& old : persistent) moved.append(index(static_cast<int>(newRowOf[old.row()])));
    changePersistentIndexList(persistent, moved);
    emit layoutChanged();
}
void RuntimePanelRegistry::setProvider(PanelProvider* provider) { d_->provider = provider; }
QQuickWindow* RuntimePanelRegistry::window(const QString& id)
{
    const auto row = d_->rowOf(id);
    if (!d_->provider || row < 0 || !d_->rows[row].hasItem) return nullptr;
    auto* window = d_->provider->panelWindow(id);
    if (!window) return nullptr;
    QQmlEngine::setObjectOwnership(window, QQmlEngine::CppOwnership);
    d_->shown.insert(id, window);
    return window;
}
void RuntimePanelRegistry::release(const QString& id)
{
    d_->forget(id);
    if (d_->provider) d_->provider->releasePanel(id);
}
QUrl RuntimePanelRegistry::snapshot(const QString& id)
{
    const auto window = d_->shown.value(id);
    if (!window) return {};
    const auto image = window->grabWindow();
    {
        QMutexLocker lock(&d_->stills->mutex);
        d_->stills->images.insert(id, image);
    }
    ++d_->stillCount;
    return QUrl(QStringLiteral("image://runtimePanel/%1/%2").arg(id, QString::number(d_->stillCount)));
}
void RuntimePanelRegistry::detach(const QString& id)
{
    emit detachRequested(id);
    d_->forget(id);
}
void RuntimePanelRegistry::resetItem(const QString& id) { emit itemReset(id); }
int RuntimePanelRegistry::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(d_->rows.size());
}
QVariant RuntimePanelRegistry::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() < 0 || index.row() >= d_->rows.size()) return {};
    const auto& entry = d_->rows[index.row()];
    switch (static_cast<Role>(role)) {
    case Role::Id: return entry.id;
    case Role::Title: return entry.title;
    case Role::Icon: return entry.icon;
    case Role::Tint: return entry.tint;
    case Role::StatusText: return entry.statusText;
    case Role::StatusKind: return entry.statusKind;
    case Role::Enabled: return entry.enabled;
    case Role::HasItem: return entry.hasItem;
    case Role::Subtitle: return entry.subtitle;
    case Role::ProblemText: return entry.problemText;
    case Role::DetailPanel: return entry.detailPanel;
    case Role::DetailArg: return entry.detailArg;
    }
    return {};
}
QHash<int, QByteArray> RuntimePanelRegistry::roleNames() const
{
    return {{static_cast<int>(Role::Id), "id"}, {static_cast<int>(Role::Title), "title"},
            {static_cast<int>(Role::Icon), "icon"}, {static_cast<int>(Role::Tint), "tint"},
            {static_cast<int>(Role::StatusText), "statusText"}, {static_cast<int>(Role::StatusKind), "statusKind"},
            {static_cast<int>(Role::Enabled), "enabled"}, {static_cast<int>(Role::HasItem), "hasItem"},
            {static_cast<int>(Role::Subtitle), "subtitle"}, {static_cast<int>(Role::ProblemText), "problemText"},
            {static_cast<int>(Role::DetailPanel), "detailPanel"}, {static_cast<int>(Role::DetailArg), "detailArg"}};
}
}
