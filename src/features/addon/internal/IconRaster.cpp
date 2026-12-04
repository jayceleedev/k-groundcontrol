// [0.8.0 4.16] specs/features/0.8.0-addon-code.md
#include "IconRaster.h"
#include "Constants.h"
#include <QDateTime>
#include <QDeadlineTimer>
#include <QFileInfo>
#include <QMutexLocker>
#include <QPainter>
#include <QSvgRenderer>
#include <QThread>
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
QThread* startIconWorker(const QString& path, const std::shared_ptr<QImage>& slot)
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
    thread->start();
    return thread;
}
}

struct IconRaster::Private {
    std::shared_ptr<IconImages> images = std::make_shared<IconImages>();
    QHash<QString, IconResult> results;   // 이름 → 마지막 결과
    int next = 0;                         // 새 그림마다 늘어 Qt의 그림 캐시가 옛 그림을 내지 않게 해요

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
        const QImage image = finished ? *job.slot : QImage();
        d_->store(job.name, {job.info.filePath(), job.info.size(), job.info.lastModified(), {}}, image);
        if (image.isNull()) emit refused(job.name, job.info.filePath());
    }
}

QUrl IconRaster::iconUrl(const QString& name) const
{
    const QString key = d_->results.value(name).key;
    if (key.isEmpty()) return QUrl(QStringLiteral("qrc:/kgc/icons/puzzle.svg"));
    const QString number = key.section(QLatin1Char('/'), -1);
    return QUrl(QStringLiteral("image://addonIcon/") + QString::fromLatin1(QUrl::toPercentEncoding(name)) + QLatin1Char('/') + number);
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
