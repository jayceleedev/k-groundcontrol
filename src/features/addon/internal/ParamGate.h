// [0.8.0 5.7] specs/features/0.8.0-addon-code.md
#pragma once
#include <kgc/app/errors/Result.h>
#include <kgc/vehicle/safety/ArmedPolicy.h>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariantMap>
#include <functional>
#include <memory>
namespace kgc::vehicle::registry { class Vehicle; }
namespace kgc::addon {
struct ParamCheck {
    bool known = false;                     // ParamService가 있고 params()->find(이름)
    bool readOnly = false;                  // meta(이름)->readOnly
    kgc::vehicle::safety::Decision decision = kgc::vehicle::safety::Decision::Allow;   // ParamSingle
    bool panelBusy = false;                 // ParamService::job()이 있음
    bool pending = false;                   // 그 파라미터에 패널의 바꿀 값이 있음
    qint64 nowMs = 0;
    QList<qint64> recentStartsMs;           // 이 플러그인·기체가 시작한 쓰기의 때
};
QString paramRefusal(const ParamCheck& check);                                     // 빈 글 = 씀
QVariantMap paramStatus(const kgc::app::errors::Result<void>& result);             // writeSingle의 끝 → {status, reason}
// 플러그인의 파라미터 읽기·값 바뀜 알림·한 개 쓰기예요(ParamService가 든 값만 읽고, 쓰기는 패널과 따로예요).
class ParamGate : public QObject {
    Q_OBJECT
public:
    using ProblemFn = std::function<void(const QString& plugin, const QString& text)>;   // 문제 kind send
    ParamGate(kgc::vehicle::safety::ArmedPolicy& policy, ProblemFn problem, QObject* parent);
    ~ParamGate() override;
    QVariantMap read(kgc::vehicle::registry::Vehicle& vehicle, const QString& name);   // {known, value, type}
    bool ready(kgc::vehicle::registry::Vehicle& vehicle) const;                          // paramsReady
    void write(const QString& plugin, kgc::vehicle::registry::Vehicle& vehicle, const QString& name, double value,
               QObject* context, std::function<void(const QVariantMap&)> done);
    void watch(kgc::vehicle::registry::Vehicle& vehicle);   // 기체가 나타남: 그 Params 모델의 값 바뀜을 듣기 시작
    void forget(kgc::vehicle::registry::Vehicle& vehicle);  // 기체가 사라짐: 도는 한 개 쓰기는 failed/vehicle gone
signals:
    void valuesChanged(kgc::vehicle::registry::Vehicle* vehicle, const QStringList& names);   // 값이 바뀐 이름들(이벤트 고리에서)
private:
    struct Private;
    std::unique_ptr<Private> d_;
};
}
