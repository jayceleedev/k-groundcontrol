// [0.8.0 2.3a] specs/features/0.8.0-addon-code.md
#include <kgc/app/net/QmlNetwork.h>
#include <QNetworkAccessManager>
#include <QNetworkRequest>
#include <QQmlNetworkAccessManagerFactory>
#include <utility>
namespace kgc::app::net {
namespace {
// 플러그인 엔진의 요청을 모두 지나게 하는 관리자예요. Qt가 그림 읽기 스레드에서도 만들므로,
// 꼬리표·관찰자 복사본과 읽기만 하는 닫힘 표시 밖에는 함께 고치는 값을 두지 않아요.
class PluginNetworkManager final : public QNetworkAccessManager {
public:
    PluginNetworkManager(QString tag, QmlRequestObserver observer, std::shared_ptr<const std::atomic<bool>> closed,
                         QObject* parent)
        : QNetworkAccessManager(parent), tag_(std::move(tag)), observer_(std::move(observer)), closed_(std::move(closed)),
          userAgent_(QByteArrayLiteral("K-GroundControl/" KGC_VERSION " plugin/") + tag_.toUtf8())
    {
    }
protected:
    QNetworkReply* createRequest(Operation operation, const QNetworkRequest& original, QIODevice* data) override
    {
        QNetworkRequest request(original);
        // 붙잡은 엔진은 남은 일꾼이 무엇을 내든 조용히 막아요(관찰자도 부르지 않아요).
        if (closed_ && closed_->load()) {
            request.setUrl(refused());
            return QNetworkAccessManager::createRequest(operation, request, data);
        }
        const bool allowed = qmlRequestAllowed(original.url());
        if (observer_) observer_({tag_, original.url(), allowed});
        if (!allowed) {
            request.setUrl(refused());
        } else {
            request.setRawHeader("User-Agent", userAgent_);
            // 넘겨주기로 https에서 http로 내려가지 않게 해요.
            request.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::NoLessSafeRedirectPolicy);
        }
        return QNetworkAccessManager::createRequest(operation, request, data);
    }
private:
    // 모르는 scheme이라 Qt가 네트워크에 닿지 않고 곧바로 실패한 응답을 돌려줘요.
    static QUrl refused() { return QUrl(QStringLiteral("denied://refused")); }
    const QString tag_;
    const QmlRequestObserver observer_;
    const std::shared_ptr<const std::atomic<bool>> closed_;
    const QByteArray userAgent_;
};
// 엔진이 스레드마다 관리자를 청하는 공장이에요. 만든 관리자는 같은 꼬리표·관찰자·닫힘 표시를 나눠 가져요.
class PluginNetworkFactory final : public QQmlNetworkAccessManagerFactory {
public:
    PluginNetworkFactory(QString tag, QmlRequestObserver observer, std::shared_ptr<const std::atomic<bool>> closed)
        : tag_(std::move(tag)), observer_(std::move(observer)), closed_(std::move(closed))
    {
    }
    QNetworkAccessManager* create(QObject* parent) override
    {
        return new PluginNetworkManager(tag_, observer_, closed_, parent);
    }
private:
    const QString tag_;
    const QmlRequestObserver observer_;
    const std::shared_ptr<const std::atomic<bool>> closed_;
};
}
bool qmlRequestAllowed(const QUrl& url)
{
    return url.isValid() && url.scheme() == u"https" && !url.host().isEmpty();
}
std::unique_ptr<QQmlNetworkAccessManagerFactory> createQmlNetworkFactory(QString tag, QmlRequestObserver observer,
                                                                          std::shared_ptr<const std::atomic<bool>> closed)
{
    return std::make_unique<PluginNetworkFactory>(std::move(tag), std::move(observer), std::move(closed));
}
}
