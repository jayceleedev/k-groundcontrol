// [0.8.0 2.5.3] specs/features/0.8.0-addon-code.md
// [0.0.2 T2–T9 T16 T20] specs/features/0.0.2-theme.md
#include <kgc/ui/ThemeSwitcher.h>
#include <kgc/ui/ThemeChoice.h>
#include <kgc/ui/Settings.h>
#include <kgc/ui/ModuleId.h>
#include <kgc/app/log/Log.h>
#include "Events.h"
#include <QDir>
#include <QMetaProperty>
#include <QGuiApplication>
#include <QStyleHints>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQmlProperty>
#include <algorithm>
namespace kgc::ui {
ThemeSwitcher::ThemeSwitcher(QQmlEngine& engine) : QObject(&engine), engine_(engine)
{
    const QDir directory(":/qt/qml/Kgc/Ui/themes");
    for (const auto& file : directory.entryList({"*.qml"}, QDir::Files)) {
        if (file == "ThemeBase.qml") continue;
        auto id = file.chopped(4);
        id[0] = id[0].toLower();
        const QUrl source("qrc:/qt/qml/Kgc/Ui/themes/" + file);
        QQmlComponent component(&engine_, source);
        auto* object = component.create();
        Q_ASSERT_X(object, "ThemeSwitcher", qPrintable(component.errorString()));
        QVariantMap entry{{"id", id}};
        for (const auto* name : {"order", "titleKey", "dark", "glass"}) entry[name] = object->property(name);
        themes_.append(entry);
        sources_[id] = source;
        delete object;
    }
    std::sort(themes_.begin(), themes_.end(), [](const QVariant& a, const QVariant& b) {
        const auto left = a.toMap(), right = b.toMap();
        return left["order"] == right["order"] ? left["id"].toString() < right["id"].toString()
            : left["order"].toInt() < right["order"].toInt();
    });
    settings::onThemeChanged(this, [this](const QString&) { emit selectedChanged(); apply(); });
    connect(qGuiApp->styleHints(), &QStyleHints::colorSchemeChanged, this, [this] { apply(); });
    apply();
}
QString ThemeSwitcher::themeId() const { return themeId_; }
QVariantList ThemeSwitcher::themes() const { return themes_; }
int ThemeSwitcher::currentIndex() const
{
    for (qsizetype index = 0; index < themes_.size(); ++index)
        if (themes_[index].toMap()["id"].toString() == themeId_) return static_cast<int>(index);
    return -1;
}
QString ThemeSwitcher::selected() const { return settings::theme(); }
void ThemeSwitcher::choose(const QString& id) { settings::setTheme(id); }
void ThemeSwitcher::apply()
{
    const auto choice = resolveTheme(settings::theme(), qGuiApp->styleHints()->colorScheme(), sources_.keys());
    if (choice.reason == ThemeReason::Unknown && !warnedSelections_.contains(settings::theme())) {
        warnedSelections_.insert(settings::theme());
        KGC_LOG_WARN(kCategory, UiEvent::ThemeUnknown, "Theme unknown: %1, following system", settings::theme());
    }
    if (choice.id == themeId_) return;
    QQmlComponent component(&engine_, sources_.value(choice.id));
    auto* next = component.create();
    Q_ASSERT_X(next, "ThemeSwitcher", qPrintable(component.errorString()));
    next->setParent(this);
    auto* theme = engine_.singletonInstance<QObject*>("Kgc.Ui", "Theme");
    Q_ASSERT(theme);
    // QObject::setProperty는 다른 엔진(플러그인 엔진)이 Kgc.Ui를 불러온 뒤에는 QML 형 검사에서 거절돼요(Qt 6.12에서 재 봤어요).
    // QQmlProperty::write는 그 객체의 엔진으로 형을 보므로 엔진이 여럿이어도 테마를 바꿔요.
    const bool changed = QQmlProperty::write(theme, QStringLiteral("current"), QVariant::fromValue(next));
    Q_ASSERT(changed);
    if (current_) current_->deleteLater();
    current_ = next;
    themeId_ = choice.id;
    // 붙은 다른 엔진(플러그인 엔진)에는 같은 테마의 새 객체를 엔진마다 따로 만들어 바꿔요.
    forgetDeadEngines();
    for (const auto& attached : std::as_const(engines_))
        if (attached) placeTheme(*attached);
    emit themeIdChanged();
    KGC_LOG_INFO(kCategory, UiEvent::ThemeApplied, "Theme applied: %1, reason: %2", themeId_,
        choice.reason == ThemeReason::Setting ? "setting" : "system");
}
void ThemeSwitcher::attachEngine(QQmlEngine& engine)
{
    forgetDeadEngines();
    if (currentOf_.contains(&engine)) return;
    engines_.append(&engine);
    currentOf_.insert(&engine, nullptr);
    placeTheme(engine);
    if (!scaleConnection_) {
        // 앱 엔진 Theme의 uiScale 알림 하나에 이어 붙은 엔진 모두를 맞춰요(Shell.qml의 Binding이 앱 값의 주인이에요).
        auto* theme = engine_.singletonInstance<QObject*>("Kgc.Ui", "Theme");
        Q_ASSERT(theme);
        const auto property = theme->metaObject()->property(theme->metaObject()->indexOfProperty("uiScale"));
        const auto slot = metaObject()->method(metaObject()->indexOfSlot("syncScale()"));
        scaleConnection_ = connect(theme, property.notifySignal(), this, slot);
    }
    syncScale();
}
void ThemeSwitcher::detachEngine(QQmlEngine& engine)
{
    currentOf_.remove(&engine);
    engines_.removeIf([&engine](const QPointer<QQmlEngine>& attached) { return !attached || attached == &engine; });
    if (engines_.isEmpty() && scaleConnection_) disconnect(scaleConnection_);
}
// 그 엔진에 지금 테마 객체를 새로 만들어 Theme.current에 넣고 앞 객체는 나중에 지워요.
void ThemeSwitcher::placeTheme(QQmlEngine& engine)
{
    QQmlComponent component(&engine, sources_.value(themeId_));
    auto* next = component.create();
    Q_ASSERT_X(next, "ThemeSwitcher", qPrintable(component.errorString()));
    auto* theme = engine.singletonInstance<QObject*>("Kgc.Ui", "Theme");
    Q_ASSERT(theme);
    // 그 엔진의 Theme이 부모라 엔진과 함께 지워져요.
    next->setParent(theme);
    const bool changed = QQmlProperty::write(theme, QStringLiteral("current"), QVariant::fromValue(next));
    Q_ASSERT(changed);
    if (auto* previous = currentOf_.value(&engine)) previous->deleteLater();
    currentOf_.insert(&engine, next);
}
// 붙인 채 지워진 엔진의 기록을 버려요(같은 주소에 새 엔진이 생겨도 붙은 것으로 보지 않게).
void ThemeSwitcher::forgetDeadEngines()
{
    engines_.removeIf([](const QPointer<QQmlEngine>& attached) { return !attached; });
    for (auto it = currentOf_.begin(); it != currentOf_.end();) {
        const bool alive = std::any_of(engines_.cbegin(), engines_.cend(),
            [&it](const QPointer<QQmlEngine>& attached) { return attached.data() == it.key(); });
        it = alive ? std::next(it) : currentOf_.erase(it);
    }
}
void ThemeSwitcher::syncScale()
{
    const auto scale = engine_.singletonInstance<QObject*>("Kgc.Ui", "Theme")->property("uiScale");
    for (const auto& attached : std::as_const(engines_)) {
        if (!attached) continue;
        if (auto* theme = attached->singletonInstance<QObject*>("Kgc.Ui", "Theme")) QQmlProperty::write(theme, QStringLiteral("uiScale"), scale);
    }
}
}
