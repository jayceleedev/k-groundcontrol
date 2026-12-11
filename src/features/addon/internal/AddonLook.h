// [0.8.0 6.5 T15] specs/features/0.8.0-addon-code.md
// [0.8.0 8.3 T20] specs/features/0.8.0-addon-code.md
#pragma once
#include "FolderScan.h"
#include "ProblemLog.h"
#include "SourceRecord.h"
#include "Versions.h"
#include <QDate>
#include <QDateTime>
#include <QString>
#include <QVariantMap>
#include <optional>
namespace kgc::addon {
// PluginCatalog가 정하는 상태예요. 차례는 기능 스펙 §6의 상태 표(작업 중 → 사유 → 꺼짐 → --no-plugins → 멈춤 → 도는 중 → 준비)를 따라요.
enum class PluginState { Invalid, Incompatible, Off, Ready, Running, Stopped, NotLoaded, Updating, RollingBack, Removing };
// "업데이트 확인"이 도는 중이거나 마지막으로 끝난 결과예요. 0.8.0·0.8.1에는 늘 None이에요.
enum class UpdateState { None, Checking, Available, UpToDate, Failed, DifferentId };
// 화면 글과 모양을 정하는 데 필요한 플러그인 사실을 한데 모아요.
struct PluginFacts {
    PluginState state = PluginState::Ready;
    Unusable reason = Unusable::None;       // Invalid일 때 FolderScan의 이유
    QString needApi;                        // plugin.json apiVersion 그대로("2.0"), plugin.json이 없으면 ""
    int problemsSinceLoad = 0;              // ProblemLog::sinceLoad
    int problemsKept = 0;                   // ProblemLog::list 수
    bool hasPanel = false;                  // plugin.json panel
    bool fromGithub = false;                // 0.8.2부터 채워요, 그 전엔 늘 거짓
    UpdateState check = UpdateState::None;  // 0.8.2부터 채워요
    QString availableVersion;               // Available일 때 새 버전(0.8.2부터)
    bool previousKept = false;              // 0.8.2부터 채워요
};
struct EntryLook { QString statusText; QString statusKind; bool enabled = true; bool hasItem = true; };   // RuntimePanelEntry의 넷
struct RowLook { QString chipText; QString chipLevel; bool dim = false; QString updateText; };          // chipLevel: StatusDot 수준
// pluginsLocked: 같은 데이터 폴더의 다른 앱이 기록 폴더 잠금을 쥐어 플러그인을 불러오지 않음(그때 pluginsEnabled도 거짓)
struct RowContext { int index = 0; int count = 1; bool pluginsEnabled = true; bool pluginsLocked = false; bool armed = false; bool jobRunning = false; };
// 칸은 모두 0.8.0부터 셈해요. 업데이트·지우기·되돌리기 단추를 그리는 QML 줄은 0.8.2에 와요.
struct RowButtons {
    bool canMoveUp = false; bool canMoveDown = false;
    bool showSwitch = false; bool canSwitch = false;          // 켜기/끄기 스위치
    bool showCheckUpdate = false; bool canCheckUpdate = false;
    bool showUpdate = false; bool canUpdate = false;
    bool canRemove = false;
    bool showRollback = false; bool canRollback = false;
    bool canCopyProblems = false;                              // 문제 복사·지우기
    QString blockedHint;                                       // 흐린 설치·업데이트·되돌리기·지우기의 풍선
};
EntryLook entryLook(const PluginFacts& facts);
RowLook rowLook(const PluginFacts& facts);
RowButtons rowButtons(const PluginFacts& facts, const RowContext& context);
QString reasonText(Unusable reason, const QString& needApi);
QString apiText(ApiVersion version);                                  // "1.0"
QString compatibilityText(const QString& needApi, ApiVersion app);    // needApi가 판으로 읽히지 않으면 ""
// problemPlace(file, line)은 ProblemLog.h의 것을 써요: 같은 이름을 두 .cpp에 정의하면 링크 오류가 나요.
QString problemLine(const QDateTime& time, const QString& place, const QString& text, int count, const QString& version,
                    const QString& currentVersion, const QDate& today);
QString pluginToastText(const QString& name, const QString& text);    // addon.pluginToast("%1: %2")를 한 번에 채움
// GitHub 출처의 화면용 사실이에요(source.json·previous.json에서, 또는 확인 창의 받은 저장소에서).
struct SourceView { QString url; QString owner; QString repo; bool release = true; QString ref; QString commit; QDateTime installedAt; };
// source.json·previous.json의 기록을 화면용 사실로 옮겨요(없으면 없음). 출처 글을 만드는 네 곳이 함께 써요.
std::optional<SourceView> sourceViewOf(const std::optional<SourceRecord>& record);
QString sourceText(const std::optional<SourceView>& source);           // 줄·확인 창의 출처 글(없으면 "폴더에 직접 넣음")
QString sourceLine(const std::optional<SourceView>& source);           // 자세히의 출처 값
QString previousLine(const QString& version, const QDateTime& installedAt);   // 자세히의 이전 버전 값
// "문제 복사" 글의 Source 값이에요(영어, 번역 안 함): 손으로 넣은 것은 "folder",
// GitHub 출처는 addon.sourceLine의 영어 꼴 "<주소에서 https:// 뺀 것> · release|branch <ref> · commit <앞 7자> · installed <지역 yyyy-MM-dd HH:mm>".
QString copySourceText(const std::optional<SourceView>& source);
// 확인 창(⑥⑦⑧, 쓸 수 없는 보관 버전)의 사실이에요. 글은 previewTexts가 부를 때마다 지금 언어로 만들어요.
struct PreviewFacts {
    QString kind;                       // "install" "update" "rollback"(쓸 수 없는 보관 버전만)
    QString name; QString version; QString fromVersion; QString author; QString sourceText;
    QString needs; QString app; bool compatible = false; bool refIgnored = false; QString sourceChangesTag;
};
QVariantMap previewTexts(const PreviewFacts& facts);  // title name author source compat verdict verdictOk note confirm dismiss
}
