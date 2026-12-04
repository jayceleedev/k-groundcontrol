// [0.8.0 3.2 3.3 5.3] specs/features/0.8.0-addon-code.md
#include "MessageSubscription.h"
#include "AddonApi.h"
#include "AddonHost.h"
#include "MessageHub.h"
#include "MessageJs.h"
#include "ProblemLog.h"
#include "Watchdog.h"
#include <QDateTime>
namespace kgc::addon {
namespace {
// 구독 객체가 남기는 문제(kind runtime)예요. 판은 그 플러그인의 plugin.json, 앱 판은 빌드의 것이에요.
void addSubscriptionProblem(const AddonApi& api, const QString& text)
{
    Problem problem;
    problem.time = QDateTime::currentDateTime();
    problem.lastTime = problem.time;
    problem.version = api.version();
    problem.app = QStringLiteral(KGC_VERSION);
    problem.kind = QStringLiteral("runtime");
    problem.text = text;
    api.host().problems().add(api.id(), problem);
}
}

MessageSubscription::MessageSubscription(QObject* parent) : QObject(parent) {}

MessageSubscription::~MessageSubscription() { dropSubscription(); }

QString MessageSubscription::name() const { return name_; }

void MessageSubscription::setName(const QString& value)
{
    if (value == name_) return;
    name_ = value;
    emit nameChanged();
    resubscribe();
}

int MessageSubscription::sysid() const { return sysid_; }

void MessageSubscription::setSysid(int value)
{
    if (value == sysid_) return;
    sysid_ = value;
    emit sysidChanged();
    resubscribe();
}

int MessageSubscription::compid() const { return compid_; }

void MessageSubscription::setCompid(int value)
{
    if (value == compid_) return;
    compid_ = value;
    emit compidChanged();
    resubscribe();
}

bool MessageSubscription::every() const { return every_; }

void MessageSubscription::setEvery(bool value)
{
    if (value == every_) return;
    every_ = value;
    emit everyChanged();
    resubscribe();
}

bool MessageSubscription::enabled() const { return enabled_; }

void MessageSubscription::setEnabled(bool value)
{
    if (value == enabled_) return;
    enabled_ = value;
    emit enabledChanged();
    resubscribe();
}

void MessageSubscription::classBegin() {}

void MessageSubscription::componentComplete()
{
    // 그 엔진의 Addon이 있어야 플러그인 엔진이에요. 앱 엔진에는 "kgcAddonApi"가 없어 구독하지 않아요(§3.2).
    complete_ = true;
    const QQmlEngine* engine = qmlEngine(this);
    if (engine) api_ = qobject_cast<AddonApi*>(engine->property("kgcAddonApi").value<QObject*>());
    if (live()) hub_ = &api_->host().messages();
    resubscribe();
}

void MessageSubscription::resubscribe()
{
    if (!complete_) return;
    dropSubscription();
    if (!live() || !hub_ || !enabled_ || name_.isEmpty()) return;
    const std::optional<quint32> msgid = messageIdOf(name_);
    if (!msgid) {
        addSubscriptionProblem(*api_, QStringLiteral("Unknown message: %1").arg(name_));
        return;
    }
    const int generation = ++generation_;
    handle_ = hub_->subscribe(this, api_->id(), *msgid, sysid_, compid_, every_,
                              [this, generation](const QVariantMap& header, const QVariantMap& fields) {
                                  deliver(generation, header, fields);
                              });
}

bool MessageSubscription::live()
{
    // 멈춘 플러그인의 구독은 허브가 잊어요(5.3-11). WorkerScript로 붙잡은 엔진은 지워지지 않아 싱글턴이 쥔 이 객체가
    // 남을 수 있어요. 그 엔진에서 속성이 바뀌어도 다시 구독하지 않고, 잊기 전에 예약된 전달도 버리려고 매번 봐요.
    if (api_ && api_->host().pluginOf(qmlEngine(this)) == api_->id()) return true;
    // 플러그인이 돌고 있어도 엔진이 없을 수 있어요: 모델이 놓은 위임 객체는 지워지기 전까지 문맥이 비어 있어요.
    // 그 구독은 허브에 아직 있으니 잊기 전에 내려요(5.3-1, 5.3-3). 허브가 이미 잊은 번호면 아무 일도 없어요.
    dropSubscription();
    api_ = nullptr;
    hub_ = nullptr;
    return false;
}

void MessageSubscription::dropSubscription()
{
    if (handle_ >= 0 && hub_) hub_->unsubscribe(handle_);
    handle_ = -1;
}

void MessageSubscription::deliver(int generation, const QVariantMap& header, const QVariantMap& fields)
{
    // 허브가 이벤트 고리로 보냈어요. 그 사이 구독을 내렸거나 바꿨거나 엔진이 떠나는 중이면 버려요.
    if (handle_ < 0 || generation != generation_ || !live()) return;
    QQmlEngine* engine = qmlEngine(this);
    if (!engine) return;
    if (Watchdog* watchdog = api_->host().watchdog()) watchdog->touch(api_->id());
    emit received(messageValue(*engine, header.value(QStringLiteral("name")).toString(),
                               header.value(QStringLiteral("sysid")).toInt(), header.value(QStringLiteral("compid")).toInt(),
                               header.value(QStringLiteral("time")).toLongLong(), fields));
}
}
