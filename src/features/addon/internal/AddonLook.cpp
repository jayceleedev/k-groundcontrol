// [0.8.0 8.3 T20] specs/features/0.8.0-addon-code.md
// [0.8.0 8.3 T20] specs/features/0.8.0-addon-code.md
#include "AddonLook.h"
#include <QCoreApplication>
#include <QStringList>
#include <utility>
namespace kgc::addon {
namespace {
// 글은 부를 때마다 번역해요: 언어를 바꾸면 다음 그리기에 새 글이 나와야 해서 저장하지 않아요.
QString addonText(const char* source) { return QCoreApplication::translate("Addon", source); }

// 이 플러그인이 설치 작업(업데이트·되돌리기·지우기) 중인지예요. 그동안은 다른 단추가 모두 쉬어요.
bool installWorking(PluginState state)
{
    return state == PluginState::Updating || state == PluginState::RollingBack || state == PluginState::Removing;
}

// 작업 중 상태의 글이에요. 작업 중이 아니면 빈 글이에요.
QString workingText(PluginState state)
{
    switch (state) {
    case PluginState::Updating: return addonText(QT_TRANSLATE_NOOP("Addon", "업데이트 중"));
    case PluginState::RollingBack: return addonText(QT_TRANSLATE_NOOP("Addon", "되돌리는 중"));
    case PluginState::Removing: return addonText(QT_TRANSLATE_NOOP("Addon", "지우는 중"));
    default: return {};
    }
}

QString apiNeededText(const QString& needApi) { return addonText(QT_TRANSLATE_NOOP("Addon", "API %1 필요")).arg(needApi); }
QString offText() { return addonText(QT_TRANSLATE_NOOP("Addon", "꺼짐")); }
QString notLoadedText() { return addonText(QT_TRANSLATE_NOOP("Addon", "불러오기 안 됨")); }
QString stoppedText() { return addonText(QT_TRANSLATE_NOOP("Addon", "멈춤")); }

// 흐린 항목의 모양이에요. 흐린 것은 누를 수 없고 패널 자리도 만들지 않아요.
EntryLook dimEntry(const QString& text) { return {text, QStringLiteral("dim"), false, false}; }

// 업데이트 확인 결과 글이에요. 찾은 새 버전은 칩과 단추가 알려 주므로 글이 없어요.
QString updateResultText(UpdateState check)
{
    switch (check) {
    case UpdateState::UpToDate: return addonText(QT_TRANSLATE_NOOP("Addon", "최신"));
    case UpdateState::Failed: return addonText(QT_TRANSLATE_NOOP("Addon", "확인 실패"));
    case UpdateState::DifferentId: return addonText(QT_TRANSLATE_NOOP("Addon", "확인 실패: id 불일치"));
    default: return {};
    }
}

// 줄 칩의 글과 수준이에요. 위에서부터 먼저 맞는 규칙 하나가 정해요.
std::pair<QString, QString> chipOf(const PluginFacts& facts)
{
    if (installWorking(facts.state)) return {workingText(facts.state), QStringLiteral("info")};
    switch (facts.state) {
    case PluginState::Invalid: return {reasonText(facts.reason, facts.needApi), QStringLiteral("warn")};
    case PluginState::Incompatible: return {apiNeededText(facts.needApi), QStringLiteral("warn")};
    case PluginState::Off: return {offText(), QStringLiteral("idle")};
    case PluginState::NotLoaded: return {notLoadedText(), QStringLiteral("idle")};
    case PluginState::Stopped: return {stoppedText(), QStringLiteral("danger")};
    default: break;
    }
    if (facts.problemsSinceLoad > 0)
        return {addonText(QT_TRANSLATE_NOOP("Addon", "오류 %1")).arg(facts.problemsSinceLoad), QStringLiteral("danger")};
    if (facts.check == UpdateState::Available)
        return {addonText(QT_TRANSLATE_NOOP("Addon", "%1 있음")).arg(facts.availableVersion), QStringLiteral("info")};
    return {addonText(QT_TRANSLATE_NOOP("Addon", "정상")), QStringLiteral("ok")};
}

// 흐린 설치·업데이트·되돌리기·지우기 위에 띄우는 까닭이에요. 잠금을 못 잡은 실행은 시동보다 그 글이 먼저예요.
QString blockedHintOf(const RowContext& context)
{
    if (!context.pluginsEnabled) {
        if (context.pluginsLocked) return addonText(QT_TRANSLATE_NOOP("Addon", "다른 K-GroundControl에서 플러그인 사용 중"));
        return addonText(QT_TRANSLATE_NOOP("Addon", "플러그인 없이 시작됨"));
    }
    if (context.armed) return addonText(QT_TRANSLATE_NOOP("Addon", "시동 중 사용 불가"));
    return {};
}
}

EntryLook entryLook(const PluginFacts& facts)
{
    switch (facts.state) {
    case PluginState::Invalid: return dimEntry(reasonText(facts.reason, facts.needApi));
    case PluginState::Incompatible: return dimEntry(apiNeededText(facts.needApi));
    case PluginState::Off: return dimEntry(offText());
    case PluginState::NotLoaded: return dimEntry(notLoadedText());
    case PluginState::Updating:
    case PluginState::RollingBack:
    case PluginState::Removing: return dimEntry(workingText(facts.state));
    case PluginState::Stopped: return {stoppedText(), QStringLiteral("error"), true, facts.hasPanel};
    default: break;
    }
    if (facts.problemsSinceLoad > 0)
        return {addonText(QT_TRANSLATE_NOOP("Addon", "오류")), QStringLiteral("error"), true, facts.hasPanel};
    return {QString(), QString(), true, facts.hasPanel};
}

RowLook rowLook(const PluginFacts& facts)
{
    RowLook look;
    const auto [text, level] = chipOf(facts);
    look.chipText = text;
    look.chipLevel = level;
    look.dim = facts.state == PluginState::Invalid || facts.state == PluginState::Incompatible
               || facts.state == PluginState::Off || installWorking(facts.state);
    look.updateText = updateResultText(facts.check);
    return look;
}

RowButtons rowButtons(const PluginFacts& facts, const RowContext& context)
{
    const bool working = installWorking(facts.state);
    // 설치·업데이트·되돌리기·지우기는 플러그인 코드를 다시 불러오거나 파일을 바꾸므로 모두 같은 조건을 봐요.
    const bool canChange = context.pluginsEnabled && !context.armed && !context.jobRunning && !working;
    RowButtons buttons;
    buttons.canMoveUp = context.index > 0;
    buttons.canMoveDown = context.index < context.count - 1;
    buttons.showSwitch = facts.state != PluginState::Invalid && facts.state != PluginState::Incompatible;
    buttons.canSwitch = buttons.showSwitch && !working;
    buttons.showCheckUpdate = facts.fromGithub && facts.check != UpdateState::Available;
    buttons.canCheckUpdate = buttons.showCheckUpdate && !context.jobRunning && !working && facts.check != UpdateState::Checking;
    buttons.showUpdate = facts.fromGithub && facts.check == UpdateState::Available;
    buttons.canUpdate = buttons.showUpdate && canChange;
    buttons.canRemove = canChange;
    buttons.showRollback = facts.previousKept;
    buttons.canRollback = buttons.showRollback && canChange;
    buttons.canCopyProblems = facts.problemsKept > 0;
    buttons.blockedHint = blockedHintOf(context);
    return buttons;
}

QString reasonText(Unusable reason, const QString& needApi)
{
    switch (reason) {
    case Unusable::None: return {};
    case Unusable::BadManifest: return addonText(QT_TRANSLATE_NOOP("Addon", "plugin.json 오류"));
    case Unusable::MissingFile: return addonText(QT_TRANSLATE_NOOP("Addon", "파일 없음"));
    case Unusable::FolderMismatch: return addonText(QT_TRANSLATE_NOOP("Addon", "폴더 이름과 id 다름"));
    case Unusable::NativeCode: return addonText(QT_TRANSLATE_NOOP("Addon", "네이티브 코드"));
    case Unusable::Link: return addonText(QT_TRANSLATE_NOOP("Addon", "링크 포함"));
    case Unusable::Incompatible: return apiNeededText(needApi);
    }
    return {};
}

QString apiText(ApiVersion version) { return QStringLiteral("%1.%2").arg(version.major).arg(version.minor); }

QString compatibilityText(const QString& needApi, ApiVersion app)
{
    const auto plugin = parseApiVersion(needApi);
    if (!plugin) return {};
    // %1은 plugin.json의 글 그대로 둬요: 사용자가 파일에서 본 글과 같아야 찾기 쉬워요.
    const QString text = apiCompatible(*plugin, app)
                             ? addonText(QT_TRANSLATE_NOOP("Addon", "필요한 API %1 · 이 앱 %2 → 호환"))
                             : addonText(QT_TRANSLATE_NOOP("Addon", "필요한 API %1 · 이 앱 %2 → 호환 안 됨"));
    return text.arg(needApi, apiText(app));
}

QString problemLine(const QDateTime& time, const QString& place, const QString& text, int count, const QString& version,
                    const QString& currentVersion, const QDate& today)
{
    // 오늘 생긴 문제는 시각만으로 충분하고, 다른 날의 것은 날짜가 있어야 언제 것인지 알아요.
    const QDateTime local = time.toLocalTime();
    const QString when = local.date() == today ? local.toString(QStringLiteral("HH:mm:ss"))
                                               : local.toString(QStringLiteral("yyyy-MM-dd HH:mm:ss"));
    QStringList parts{when};
    if (!place.isEmpty()) parts << place;
    parts << text;
    QString line = parts.join(QStringLiteral("  "));
    if (count > 1) line += QStringLiteral(u"  ×%1").arg(count);
    // 다른 버전 때 생긴 문제는 지금 버전의 문제가 아닐 수 있으니 그 버전을 붙여요.
    if (!version.isEmpty() && version != currentVersion) line += QStringLiteral("  (v%1)").arg(version);
    return line;
}

QString pluginToastText(const QString& name, const QString& text)
{
    // 한 번에 채워요: 차례로 채우면 이름에 든 %1이 글을 먹어요("Probe %1" + "hello" → "Probe hello: %2"). 줄이거나 다듬지 않아요(토스트가 자름).
    return addonText(QT_TRANSLATE_NOOP("Addon", "%1: %2")).arg(name, text);
}
}
