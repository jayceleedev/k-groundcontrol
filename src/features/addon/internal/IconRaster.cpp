// [0.8.0 4.16 5.9] specs/features/0.8.0-addon-code.md
// [0.8.0 4.16] specs/features/0.8.0-addon-code.md
#include "IconRaster.h"
#include "Constants.h"
#include <kgc/app/scheduler/Timeout.h>
#include <QDateTime>
#include <QDeadlineTimer>
#include <QFileInfo>
#include <QMutexLocker>
#include <QPainter>
#include <QPointer>
#include <QSet>
#include <QSvgRenderer>
#include <QThread>
#include <functional>
namespace kgc::addon {
namespace {
// 한 이름의 마지막 결과예요. 같은 (경로, 크기, 고친 시각)이면 다시 그리지 않고 이것을 써요.
struct IconResult {
    QString path;
    qint64 size = -1;
    QDateTime modified;
    QString key;   // 빈 글 = 거부
};

// 아직 끝나지 않은 그리기 하나예요. slot은 일꾼만 쓰고, GUI는 wait가 참일 때만 읽어요.
struct IconJob {
    QString name;
    QFileInfo info;
    QThread* thread = nullptr;
    std::shared_ptr<QImage> slot;
};

// 일꾼 스레드에서 SVG 하나를 정사각 그림으로 그려요. 실패하면 slot은 빈 그림 그대로예요.
// beforeStart는 띄우기 전에 불러요: 작은 그림은 곧바로 끝나므로 finished 연결은 띄우기 전에 걸어야 놓치지 않아요.
QThread* startIconWorker(const QString& path, const std::shared_ptr<QImage>& slot, const std::function<void(QThread*)>& beforeStart = {})
{
    auto* thread = QThread::create([path, slot] {
        QSvgRenderer renderer(path);
        if (!renderer.isValid()) return;
        QImage image(kIconPixels, kIconPixels, QImage::Format_ARGB32_Premultiplied);
        image.fill(Qt::transparent);
        renderer.setAspectRatioMode(Qt::KeepAspectRatio);
        QPainter painter(&image);
        renderer.render(&painter);
        painter.end();
        *slot = image;
    });
    // 마감을 넘겨 버려 둔 일꾼도 끝나면 스스로 지워져요(돌고 있는 QThread를 지우면 Qt가 멈춰요).
    QObject::connect(thread, &QThread::finished, thread, &QObject::deleteLater);
    if (beforeStart) beforeStart(thread);
    thread->start();
    return thread;
}

// 그림 열쇠 "<name>/<n>"의 주소예요. 이름은 퍼센트로 적어 공급자가 풀어요.
QUrl addonImageUrl(const QString& name, const QString& key)
{
    const QString number = key.section(QLatin1Char('/'), -1);
    return QUrl(QStringLiteral("image://addonIcon/") + QString::fromLatin1(QUrl::toPercentEncoding(name)) + QLatin1Char('/') + number);
}
}

struct IconRaster::Private {
    std::shared_ptr<IconImages> images = std::make_shared<IconImages>();
    QHash<QString, IconResult> results;   // 이름 → 마지막 결과
    QHash<QString, IconResult> markers;   // "<이름>\n<경로>" → 표식 그림의 마지막 결과
    QSet<QString> pending;                // 일꾼이 그리는 중인 표식
    QHash<QString, QList<QPointer<QThread>>> abandoned;   // 이름 → 마감을 넘겨 버려 둔 일꾼
    int next = 0;                         // 새 그림마다 늘어 Qt의 그림 캐시가 옛 그림을 내지 않게 해요

    // 그 플러그인에 아직 도는 버린 일꾼이 있어요: 플러그인 하나가 끝나지 않는 그리기를 끝없이 띄우지 못하게 해요.
    bool busyAbandoned(const QString& name)
    {
        QList<QPointer<QThread>>& threads = abandoned[name];
        threads.removeIf([](const QPointer<QThread>& thread) { return !thread || !thread->isRunning(); });
        return !threads.isEmpty();
    }

    void storeMarker(const QString& slot, IconResult result, const QString& name, const QImage& image)
    {
        QMutexLocker lock(&images->mutex);
        images->images.remove(markers.value(slot).key);
        if (!image.isNull()) {
            result.key = name + QLatin1Char('/') + QString::number(++next);
            images->images.insert(result.key, image);
        }
        markers.insert(slot, result);
    }

    void store(const QString& name, IconResult result, const QImage& image)
    {
        QMutexLocker lock(&images->mutex);
        images->images.remove(results.value(name).key);
        if (!image.isNull()) {
            result.key = name + QLatin1Char('/') + QString::number(++next);
            images->images.insert(result.key, image);
        }
        results.insert(name, result);
    }
};

IconRaster::IconRaster(QObject* parent) : QObject(parent), d_(std::make_unique<Private>()) {}

IconRaster::~IconRaster() = default;

void IconRaster::renderIcons(const QList<std::pair<QString, QString>>& nameAndSvg)
{
    QList<IconJob> jobs;
    for (const auto& [name, path] : nameAndSvg) {
        if (path.isEmpty()) {
            d_->store(name, {}, {});
            continue;
        }
        const QFileInfo info(path);
        const IconResult& before = d_->results.value(name);
        if (before.path == path && before.size == info.size() && before.modified == info.lastModified()) {
            if (before.key.isEmpty()) emit refused(name, path);
            continue;
        }
        if (!info.isFile() || info.size() > kIconMaxBytes) {
            d_->store(name, {path, info.size(), info.lastModified(), {}}, {});
            emit refused(name, path);
            continue;
        }
        auto slot = std::make_shared<QImage>();
        jobs.append({name, info, startIconWorker(path, slot), slot});
    }
    // 모든 일꾼에 마감 하나: GUI가 폴더 읽기 하나에 기다리는 것은 많아야 kIconRenderLimit이에요.
    const QDeadlineTimer deadline(kIconRenderLimit);
    for (const IconJob& job : jobs) {
        const bool finished = job.thread->wait(deadline);
        if (!finished) d_->abandoned[job.name].append(job.thread);
        const QImage image = finished ? *job.slot : QImage();
        d_->store(job.name, {job.info.filePath(), job.info.size(), job.info.lastModified(), {}}, image);
        if (image.isNull()) emit refused(job.name, job.info.filePath());
    }
}

QUrl IconRaster::iconUrl(const QString& name) const
{
    const QString key = d_->results.value(name).key;
    if (key.isEmpty()) return QUrl(QStringLiteral("qrc:/kgc/icons/puzzle.svg"));
    return addonImageUrl(name, key);
}

QUrl IconRaster::markerUrl(const QString& name, const QString& svgPath)
{
    // 표식 그림도 앱 UI 스레드에서 그리지 않아요: 처음이면 일꾼을 띄우고 그동안은 그림 없는 표식(빈 주소)이에요.
    const QString slot = name + QLatin1Char('\n') + svgPath;
    const QFileInfo info(svgPath);
    const auto found = d_->markers.constFind(slot);
    if (found != d_->markers.constEnd() && found->size == info.size() && found->modified == info.lastModified())
        return found->key.isEmpty() ? QUrl() : addonImageUrl(name, found->key);
    if (d_->pending.contains(slot)) return {};
    const IconResult result{svgPath, info.size(), info.lastModified(), {}};
    if (!info.isFile() || info.size() > kIconMaxBytes || d_->busyAbandoned(name)) {
        d_->storeMarker(slot, result, name, {});
        emit refused(name, svgPath);
        return {};
    }
    auto image = std::make_shared<QImage>();
    d_->pending.insert(slot);
    auto* limit = new kgc::app::scheduler::Timeout(QStringLiteral("addonIconLimit"), this);
    // 일꾼이 마감 안에 끝나면(큐로 온 finished) 그림을 두고 알리고, 마감이 먼저면 그 일꾼을 버려 두고 거부해요.
    const auto settle = [this, slot, result, name, image, limit](bool finished, QThread* worker) {
        if (!d_->pending.remove(slot)) return;
        limit->deleteLater();
        if (!finished) d_->abandoned[name].append(worker);
        d_->storeMarker(slot, result, name, finished ? *image : QImage());
        if (finished && !image->isNull()) emit markerReady(name);
        else emit refused(name, result.path);
    };
    QThread* thread = startIconWorker(svgPath, image, [this, settle](QThread* worker) {
        connect(worker, &QThread::finished, this, [settle] { settle(true, nullptr); });
    });
    connect(limit, &kgc::app::scheduler::Timeout::expired, this, [settle, worker = QPointer<QThread>(thread)] { settle(false, worker); });
    limit->start(kIconRenderLimit);
    return {};
}

std::shared_ptr<const IconImages> IconRaster::images() const { return d_->images; }

AddonIconProvider::AddonIconProvider(std::shared_ptr<const IconImages> images)
    : QQuickImageProvider(QQuickImageProvider::Image), images_(std::move(images))
{
}

QImage AddonIconProvider::requestImage(const QString& id, QSize* size, const QSize& requestedSize)
{
    // 주소의 이름은 퍼센트로 적었으므로 풀어서 찾아요.
    const QString key = QUrl::fromPercentEncoding(id.toUtf8());
    QImage image;
    {
        QMutexLocker lock(&images_->mutex);
        image = images_->images.value(key);
    }
    if (size) *size = image.size();
    if (!image.isNull() && requestedSize.width() > 0 && requestedSize.height() > 0 && requestedSize != image.size())
        return image.scaled(requestedSize, Qt::KeepAspectRatio, Qt::SmoothTransformation);
    return image;
}
}
