// [0.8.0 3.5 4.2 4.10] specs/features/0.8.0-addon-code.md
// [0.8.0 4.2] specs/features/0.8.0-addon-code.md
#pragma once
#include <kgc/app/net/QmlNetwork.h>
#include <QObject>
#include <QString>
#include <functional>
#include <memory>
class QQmlEngine;
class QQuickItem;
namespace kgc::addon {
class Watchdog;
enum class Part { Panel, Background, Layer };
// 엔진 하나를 세우는 데 필요한 것이에요. 경로는 모두 정규 경로예요.
struct EngineSetup {
    QString id;                     // 폴더 이름 = plugin.json id
    QString folder;                 // canonical
    QString panel;                  // plugin.json의 상대 경로, 없으면 빈 글
    QString background;
    QString mapLayer;               // 지도 도형 부분(뿌리 MapShapes), 없으면 빈 글
    QString qtQmlDir;               // canonical QLibraryInfo::QmlImportsPath
    QString storageDir;             // <plugin-records>/<id>/storage
    std::function<void(const QString& kind, const QString& file, int line, const QString& text)> report;   // GUI 스레드
    std::function<void(const kgc::app::net::QmlRequest& request)> requests;                               // 아무 스레드
};
// 플러그인 하나의 QQmlEngine이에요: 세우기(E1~E7), 부분 만들기·지우기, WorkerScript 확인, 멈춤·붙잡기를 맡아요.
class AddonEngine : public QObject {
    Q_OBJECT
public:
    AddonEngine(EngineSetup setup, Watchdog& watchdog, QObject* parent);
    ~AddonEngine() override;
    QQmlEngine* engine() const;
    QObject* createPart(Part part, QQuickItem* parentItem = nullptr);   // nullptr: 문제를 적었음
    QObject* part(Part part) const;
    void releasePart(Part part);
    bool hasWorker() const;
    bool workerFinished() const;
    void stop();
    void park();
    bool parked() const;
signals:
    void destroying(QQmlEngine* engine);   // stop·park 끝의 엔진 지우기 바로 앞(직접 연결)
private:
    struct Private;
    std::unique_ptr<Private> d_;
};
}
