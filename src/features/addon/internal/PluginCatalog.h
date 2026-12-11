// [0.8.0 6.8 7.10] specs/features/0.8.0-addon-code.md
// [0.8.0 6.8 7.7] specs/features/0.8.0-addon-code.md
// [0.8.0 6.8] specs/features/0.8.0-addon-code.md
#pragma once
#include "AddonLook.h"
#include "FolderScan.h"
#include "SourceRecord.h"
#include <QList>
#include <QObject>
#include <QPointer>
#include <QQmlEngine>
#include <QString>
namespace kgc::addon {
// 기록 폴더의 출처·보관 판이에요(readInstallFacts). rescan의 셋째 인자예요.
struct InstallFacts {
    std::optional<SourceRecord> source;            // source.json(읽히고 sourceApplies일 때만)
    std::optional<SourceRecord> previous;          // previous.json(읽히고 previous/ 폴더가 있을 때만)
    QString previousApi;                           // previous/plugin.json의 apiVersion, 못 읽으면 ""
};
// 플러그인 폴더 하나의 기록과 그 상태예요(열쇠 found.folderName).
struct PluginRecord {
    Found found;                                   // 열쇠 found.folderName
    PluginState state = PluginState::Ready;        // 기능 스펙 §6의 차례로 정해요
    bool panelOpen = false;                        // 표시: 패널 열림
    QPointer<QQmlEngine> engine;                   // 그 플러그인의 엔진, 없으면 null
    UpdateState check = UpdateState::None;         // 이번 실행의 업데이트 확인
    QString availableVersion;                      // Available일 때 새 판
    InstallFacts install;                          // 출처·보관 판(reset·rescan 때 readInstallFacts)
};
// 좌 항목·앱 설정 목록·AddonHost가 함께 보는 플러그인 목록이에요(GUI 스레드).
class PluginCatalog : public QObject {
    Q_OBJECT
public:
    explicit PluginCatalog(QObject* parent);
    QList<PluginRecord> records() const;                       // listed(order, present) 차례
    PluginRecord* find(const QString& name);                   // 없으면 nullptr
    void reset(QList<PluginRecord> records);                   // 시작·다시 읽기의 폴더 읽기 뒤 통째로
    void rescan(const QString& name, Found found, InstallFacts install = {});   // 하나 다시 읽기·켜기·설치·업데이트·되돌리기
    void setState(const QString& name, PluginState state);
    void remove(const QString& name);                          // 그 기록을 뺌: reloadOne이 그 폴더를 찾지 못함, 지우기가 끝까지 감
    void setCheck(const QString& name, UpdateState check, const QString& availableVersion);   // 업데이트 확인
signals:
    void changed(const QString& name);
    void wasReset();
private:
    QList<PluginRecord> records_;
};
}
