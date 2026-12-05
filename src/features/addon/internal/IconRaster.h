// [0.8.0 4.16 5.9] specs/features/0.8.0-addon-code.md
// [0.8.0 4.16] specs/features/0.8.0-addon-code.md
#pragma once
#include <QHash>
#include <QImage>
#include <QList>
#include <QMutex>
#include <QObject>
#include <QQuickImageProvider>
#include <QString>
#include <QUrl>
#include <memory>
#include <utility>
namespace kgc::addon {
// 그린 아이콘 그림이에요. 그림 공급자와 함께 쥐어요(앱 엔진이 AddonService보다 늦게 지워져요).
struct IconImages {
    mutable QMutex mutex;
    QHash<QString, QImage> images;   // 열쇠 "<name>/<n>"
};
// 플러그인 SVG를 일꾼 스레드에서 48×48 그림으로 그려요. 앱 UI 스레드는 플러그인 SVG를 직접 그리지 않아요.
class IconRaster : public QObject {
    Q_OBJECT
public:
    explicit IconRaster(QObject* parent);
    ~IconRaster() override;
    void renderIcons(const QList<std::pair<QString, QString>>& nameAndSvg);   // GUI 스레드, 폴더 읽기 끝; (이름, 절대 경로 또는 빈 글)
    QUrl iconUrl(const QString& name) const;          // 그린 그림 image://addonIcon/<name>/<n>, 없거나 거부면 qrc:/kgc/icons/puzzle.svg
    QUrl markerUrl(const QString& name, const QString& svgPath);   // 그렸으면 그 주소, 아니면 일꾼을 띄우고(처음일 때) 빈 주소
    std::shared_ptr<const IconImages> images() const;
signals:
    void refused(const QString& name, const QString& file);   // GUI 스레드; file은 renderIcons·markerUrl이 받은 경로예요
    void markerReady(const QString& name);                    // 새 표식 그림이 생김(그 플러그인의 도형을 다시 읽어요)
private:
    struct Private;
    std::unique_ptr<Private> d_;
};
// 앱 엔진에만 다는 그림 공급자 "addonIcon"이에요(registerUi).
class AddonIconProvider : public QQuickImageProvider {
public:
    explicit AddonIconProvider(std::shared_ptr<const IconImages> images);   // QQuickImageProvider(Image)
    QImage requestImage(const QString& id, QSize* size, const QSize& requestedSize) override;   // 없으면 빈 그림
private:
    std::shared_ptr<const IconImages> images_;
};
}
