// [0.8.3 8] specs/features/0.8.3-addon-search.md
// [0.8.0 6.8 7.9] specs/features/0.8.0-addon-code.md
// [0.8.0 4.10 5.9] specs/features/0.8.0-addon-code.md
// [0.8.0 4.1 5.12] specs/features/0.8.0-addon-code.md
// [0.8.0 T35d] specs/features/0.8.0-addon.md
// [0.8.0 6.1 8.4] specs/features/0.8.0-addon-code.md
// [0.8.0 5.3] specs/features/0.8.0-addon-code.md
// [0.8.0 3.1 4.5 4.15 4.17] specs/features/0.8.0-addon-code.md
// [0.8.0 4.1 4.8 4.12 4.13 6.1] specs/features/0.8.0-addon-code.md
#pragma once
#include "AddonHost.h"
#include "AddonLook.h"
#include "FolderScan.h"
#include "ModeGate.h"
#include "ParamGate.h"
#include "PluginCatalog.h"
#include "PluginCommands.h"
#include "PluginOrder.h"
#include "RecordFile.h"
#include <kgc/app/net/QmlNetwork.h>
#include <kgc/vehicle/registry/VehicleRegistry.h>
#include <QDir>
#include <QFileInfo>
#include <QHash>
#include <QList>
#include <QLockFile>
#include <QMetaObject>
#include <QPointer>
#include <QQuickWindow>
#include <QSet>
#include <QString>
#include <QUrl>
#include <functional>
#include <memory>
namespace kgc::addon {
class AddonEngine;
class ConsoleTap;
class WindowGuard;
// AddonHost.cpp(시작·다시 읽기·순서·기록)와 AddonHostParts.cpp(엔진·부분·패널·멈춤)가 함께 쓰는 상태예요.
struct AddonHost::Private {
    explicit Private(const AddonDeps& value) : deps(value) {}
    AddonDeps deps;
    std::unique_ptr<QLockFile> lock;          // 기록 폴더 잠금(소멸자까지 쥐어요)
    QString recordsDir;                       // 빈 글: 기록은 메모리에만(못 만듦 또는 잠금을 못 잡음)
    QString pluginsDir;                       // 빈 글: 플러그인이 없는 것과 같아요
    QString qtQmlDir;                         // 정규 경로
    bool enabled = false;                     // --no-plugins가 아니고 잠금을 잡음
    bool locked = false;                      // --no-plugins 없이 시작했는데 잠금을 못 잡음
    bool partsStarted = false;                // 첫 맥박이 지났어요
    bool shutDown = false;
    PluginCatalog* catalog = nullptr;
    ProblemLog* problems = nullptr;
    SettingsStore* settings = nullptr;
    MessageHub* messages = nullptr;
    IconRaster* icons = nullptr;
    ModeGate* modes = nullptr;                // 보내기 게이트 셋(§5.4~§5.7)은 플러그인을 켜지 않아도 있어요(부를 엔진이 없을 뿐이에요)
    PluginCommands* commands = nullptr;
    ParamGate* params = nullptr;
    Installer* installer = nullptr;           // 설치·업데이트·되돌리기·지우기와 시작 때 교체 기록 되살리기(§7.9)
    PluginIndex* index = nullptr;             // 등록된 플러그인 목록(찾기를 열 때만 받아요)
    Watchdog* watchdog = nullptr;             // 플러그인을 켰을 때만
    WindowGuard* windowGuard = nullptr;       // 플러그인을 켰을 때만(부모 = AddonHost), shutdown이 엔진을 모두 멈춘 뒤 지워요
    // 플러그인을 켰을 때만 있어요. LogSink의 탭도 함께 쥐어, 탭을 뗀 뒤 다른 스레드가 늦게 불러도 살아 있어요.
    std::shared_ptr<ConsoleTap> consoleTap;
    QList<QMetaObject::Connection> processGuards;   // 프로세스 값 지킴의 연결(§4.17), shutdown 처음에 끊어요
    QSet<QString> fontsLogged;                // 같은 글꼴 줄은 그 실행에서 한 번만
    OrderRecord order;
    RecordVersion orderFound = RecordVersion::Readable;
    bool orderWarned = false;                 // newer·unreadable 로그는 처음 볼 때 한 번
    QHash<QString, AddonEngine*> engines;     // 이름 → 엔진(부모 = AddonHost)
    QHash<QString, QPointer<QQuickWindow>> windows;   // 열린 패널 창(셸의 자식 창이 될 수 있어 QPointer로만 쥐어요)
    QList<AddonEngine*> parked;               // WorkerScript로 붙잡은 엔진
    QSet<QString> stopped;                    // 감시·WorkerScript로 멈춘 것(다음 다시 읽기·켜기까지)
    QHash<QString, Found> scanned;            // 마지막 폴더 읽기(목록에 넣기 전에도 아이콘 거부·문제가 판을 알게)
    // 플러그인 네트워크 요청은 아무 스레드에서 와요. 다른 스레드는 이 shared_ptr만 복사하고 함수는 GUI에서만 불러요.
    std::shared_ptr<std::function<void(const kgc::app::net::QmlRequest& request)>> requestSink =
        std::make_shared<std::function<void(const kgc::app::net::QmlRequest& request)>>();
    // console.warn·error도 아무 스레드에서 와요. 같은 길로 GUI 스레드에서 문제로 남겨요.
    std::shared_ptr<std::function<void(const QString& id, const QString& file, int line, const QString& text)>> consoleSink =
        std::make_shared<std::function<void(const QString& id, const QString& file, int line, const QString& text)>>();
    // AddonHost가 지워지면 거짓이에요: 앱 끝에 남긴(일꾼이 도는) 엔진의 늦은 경고가 지운 기록에 닿지 않게 해요.
    std::shared_ptr<bool> alive = std::make_shared<bool>(true);

    // 정의를 이 헤더에 둔 작은 도우미예요.
    void refreshState(const QString& name)
    {
        if (const PluginRecord* record = catalog->find(name)) catalog->setState(name, stateFor(record->found));
    }
    // 플러그인 폴더 안의 파일은 폴더 기준 상대 경로로, 밖의 것은 주소 글 그대로 적어요.
    QString placeOf(const QString& name, const QString& url) const
    {
        if (url.isEmpty()) return {};
        const QUrl parsed(url);
        if (!parsed.isLocalFile()) return url;
        const QString folder = QFileInfo(scanned.value(name).folder).canonicalFilePath();
        const QString local = QDir::cleanPath(parsed.toLocalFile());
        if (!folder.isEmpty() && local.startsWith(folder + QLatin1Char('/'))) return local.mid(folder.size() + 1);
        return url;
    }
    // 마지막 폴더 읽기에서 찾은 폴더 이름, 정렬한 차례예요(order.json 합치기·목록 차례의 바탕).
    QStringList present() const
    {
        QStringList names = scanned.keys();
        names.sort();
        return names;
    }
    // 보내기 게이트 셋을 만들고 기체가 나타나고 사라지는 때에 이어요. 거절은 문제 kind send예요. 기체가 사라지면 허브가 먼저 끊고,
    // 그다음 게이트가 남은 보내기를 vehicle gone으로 끝내고, 그다음 Addon이 AddonVehicle을 지워요(§5.12; 연결 차례가 그 차례예요).
    void startGates(AddonHost& host)
    {
        const auto sendProblem = [this](const QString& name, const QString& text) { report(name, QStringLiteral("send"), {}, 0, text); };
        modes = new ModeGate(deps.policy, sendProblem, &host);
        commands = new PluginCommands(deps.policy, *modes, sendProblem, &host);
        params = new ParamGate(deps.policy, sendProblem, &host);
        using kgc::vehicle::registry::Vehicle;
        using kgc::vehicle::registry::VehicleRegistry;
        QObject::connect(&deps.vehicles, &VehicleRegistry::vehicleAdded, &host, [this](Vehicle* vehicle) {
            modes->watch(*vehicle);
            params->watch(*vehicle);
        });
        QObject::connect(&deps.vehicles, &VehicleRegistry::vehicleRemoved, &host, [this](Vehicle* vehicle) {
            commands->forget(*vehicle);
            modes->forget(*vehicle);
            params->forget(*vehicle);
        });
    }
    // 설치 작업 중 상태예요(그 작업이 reloadOne하거나 목록에서 뺄 때까지 남아요).
    static bool workingState(PluginState state)
    {
        return state == PluginState::Updating || state == PluginState::RollingBack || state == PluginState::Removing;
    }
    // AddonHost.cpp
    PluginState stateFor(const Found& found) const;          // 작업 중이면 그 상태, 아니면 freshState
    PluginState freshState(const Found& found) const;        // 폴더 읽기·끄기·엔진으로 정한 상태(§6.8 차례에서 작업 중 다음)
    void report(const QString& name, const QString& kind, const QString& file, int line, const QString& text);
    QList<Found> readFolder();
    void resetCatalog(const QList<Found>& found);
    void startWatchdog(AddonHost& host);                     // 감시 스레드·두 작업과 그 신호 잇기(플러그인을 켰을 때만)
    void shareFolders();                                     // 쓸 수 있는 플러그인의 정규 폴더 → 이름을 console 탭·창 지킴에
    // AddonHostParts.cpp
    AddonEngine* createEngine(AddonHost& host, const QString& name);
    bool startOne(AddonHost& host, const QString& name);
    bool stopWorker(AddonHost& host, const QString& name);   // WorkerScript가 있으면 문제·로그와 붙잡는 멈춤, 참
    void releaseParked(bool exiting);
    void installGuards(AddonHost& host);                     // 생성자 끝의 고리 걸기 ①~④(§3.1)
    void removeGuards();                                     // shutdown 처음의 고리 풀기(§4.8 끝 1; file·qrc 처리기는 남겨요)
    void guardProcessValues(AddonHost& host);                // 이름·판·스타일 힌트·글꼴(§4.17)
    // AddonHostOrder.cpp
    void readOrder();
    bool writeOrderFile();                                    // 거짓 = 쓰기 실패(WARN을 남김), 메모리에만·더 새 기록은 참
    // AddonHostShapes.cpp
    bool startLayer(AddonHost& host, const QString& name, AddonEngine& engine);     // 지도 레이어 부분(뿌리 MapShapes)을 만들고 잇기
    void releaseLayer(AddonHost& host, const QString& name, AddonEngine& engine);   // 그 뿌리를 지우고, 있었으면 shapesChanged
};
}
