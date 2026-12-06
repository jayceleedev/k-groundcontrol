// [0.8.0 2.3b T26] specs/features/0.8.0-addon-code.md
// [0.5.0 S2 T9] specs/features/0.5.0-map.md
// [0.2.0 T3] specs/features/0.2.0-fcflash.md
#include <kgc/app/net/Http.h>
#include <kgc/app/net/Errors.h>
#include <kgc/app/log/Log.h>
#include "Constants.h"
#include "Events.h"
#include <QFile>
#include <algorithm>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QPointer>
#include <QSslConfiguration>
namespace kgc::app::net {
struct HttpRequest::Private {
    HttpRequest* request;
    QNetworkAccessManager* manager = nullptr;
    QPointer<QNetworkReply> reply;
    QUrl url;
    HttpOptions options;
    QString path;
    QFile file;
    QByteArray body;
    QList<QNetworkReply::RawHeaderPair> headers;
    qint64 receivedBytes = 0;
    int status = 0;
    int retries = 0;
    bool download = false;
    bool completed = false;
    bool partialCreated = false;
    // 넘겨주기를 따라간 뒤 새 주소의 머리글이 아직 오지 않았어요. Qt는 이때도 앞 응답의 상태 속성(302)을 남겨 둬요.
    bool awaitingHeaders = false;

    void detach()
    {
        if (!reply) return;
        QObject::disconnect(reply, nullptr, request, nullptr);
        reply->abort();
        reply->deleteLater();
        reply.clear();
    }
    void cleanPartial()
    {
        file.close();
        if (partialCreated) QFile::remove(file.fileName());
        partialCreated = false;
    }
    void finish(kgc::app::errors::Result<QByteArray> result)
    {
        if (completed) return;
        completed = true;
        detach();
        cleanPartial();
        QMetaObject::invokeMethod(request, [owner = QPointer<HttpRequest>(request), result = std::move(result)] {
            if (!owner) return;
            emit owner->finished(result);
            if (owner) owner->deleteLater();
        }, Qt::QueuedConnection);
    }
    // 떼어 낸 응답은 상태·머리글을 읽을 수 없어서 먼저 적어 둬요. 머리글 없이 끊기면 상태는 0이에요.
    void note()
    {
        status = reply->attribute(QNetworkRequest::HttpStatusCodeAttribute).toInt();
        headers = reply->rawHeaderPairs();
    }
    bool tooLarge(qint64 bytes) const { return options.maxBytes > 0 && bytes > options.maxBytes; }
    void failTooLarge()
    {
        logFailure(HttpError::TooLarge);
        finish(std::unexpected(make(HttpError::TooLarge)));
    }
    bool consume()
    {
        if (!reply || completed) return false;
        const auto bytes = reply->readAll();
        receivedBytes += bytes.size();
        if (tooLarge(receivedBytes)) {
            failTooLarge();
            return false;
        }
        if (!download) body += bytes;
        else if (file.write(bytes) != bytes.size()) {
            finish(std::unexpected(make(HttpError::WriteFailed)));
            return false;
        }
        return true;
    }
    // 최종 응답의 머리글이 오면 Content-Length로 미리 끊어요. 받은 바이트는 consume이 따로 세요.
    void metaData()
    {
        if (!reply || completed) return;
        awaitingHeaders = false;
        note();
        // Qt는 따라갈 넘겨주기 응답(kHttpFollowedRedirectStatuses의 상태와 Location)에도 metaDataChanged를 내요.
        // 그 Content-Length는 최종 응답의 것이 아니라서 보지 않아요. Qt가 따르지 않는 300·304 같은 3xx와
        // Location이 붙은 201·200 따위는 최종 응답이라 머리글에서 끊어요.
        const bool redirectHop = std::ranges::find(kHttpFollowedRedirectStatuses, status) != kHttpFollowedRedirectStatuses.end()
            && reply->hasRawHeader("Location");
        if (redirectHop) return;
        if (tooLarge(reply->header(QNetworkRequest::ContentLengthHeader).toLongLong())) failTooLarge();
    }
    void received()
    {
        if (!reply || completed) return;
        // 넘겨준 뒤 새 주소가 머리글 없이 끝났으면 Qt에 남은 앞 응답의 302를 적지 않고 0으로 둬요.
        if (!awaitingHeaders) note();
        const auto error = reply->error();
        if (error != QNetworkReply::NoError) {
            const auto failure = failureOf(error, reply->attribute(QNetworkRequest::HttpStatusCodeAttribute));
            detach();
            cleanPartial();
            // 4xx는 다시 보내도 같은 답이라 retries가 남아도 여기서 끝내요.
            if (retries++ < options.retries && retryAllowed(status)) {
                QMetaObject::invokeMethod(request, [this] { start(); }, Qt::QueuedConnection);
            } else {
                logFailure(failure);
                finish(std::unexpected(make(failure)));
            }
            return;
        }
        if (!consume()) return;
        if (download) {
            if (!file.flush()) { finish(std::unexpected(make(HttpError::WriteFailed))); return; }
            file.close();
            if ((QFile::exists(path) && !QFile::remove(path)) || !file.rename(path)) {
                finish(std::unexpected(make(HttpError::WriteFailed)));
                return;
            }
            partialCreated = false;
        }
        finish(std::move(body));
    }
    // 마지막 실패만 남겨요. 로그는 영어만 쓰므로 오류는 열거 이름이나 HTTP 상태 번호로 적어요.
    void logFailure(HttpError failure)
    {
        if (failure == HttpError::HttpStatus) {
            KGC_LOG_WARN(kCategory, NetEvent::RequestFailed, "Request failed: %1, HTTP %2", url.host(), status);
            return;
        }
        const auto name = failure == HttpError::TimedOut ? QStringLiteral("TimedOut")
            : failure == HttpError::TooLarge             ? QStringLiteral("TooLarge")
                                                         : QStringLiteral("NetworkFailed");
        KGC_LOG_WARN(kCategory, NetEvent::RequestFailed, "Request failed: %1, %2", url.host(), name);
    }
    void start()
    {
        if (completed) return;
        if (url.scheme() != QStringLiteral("https")) {
            finish(std::unexpected(make(HttpError::NotHttps)));
            return;
        }
        body.clear();
        // 다시 보낼 때도 처음부터 세요. 그러지 않으면 앞 시도에서 받다 끊긴 만큼이 한도에 더해져요.
        receivedBytes = 0;
        status = 0;
        headers.clear();
        awaitingHeaders = false;
        if (download) {
            file.setFileName(path + QStringLiteral(".part"));
            if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
                finish(std::unexpected(make(HttpError::WriteFailed)));
                return;
            }
            partialCreated = true;
        }
        QNetworkRequest query(url);
        query.setTransferTimeout(options.timeout);
        query.setAttribute(QNetworkRequest::RedirectPolicyAttribute, QNetworkRequest::UserVerifiedRedirectPolicy);
        query.setRawHeader("User-Agent", QByteArrayLiteral("K-GroundControl/" KGC_VERSION));
        for (auto it = options.headers.cbegin(); it != options.headers.cend(); ++it)
            query.setRawHeader(it.key(), it.value());
        reply = manager->get(query);
        QObject::connect(reply, &QNetworkReply::downloadProgress, request, &HttpRequest::progress);
        QObject::connect(reply, &QNetworkReply::readyRead, request, [this] { consume(); });
        QObject::connect(reply, &QNetworkReply::finished, request, [this] { received(); });
        QObject::connect(reply, &QNetworkReply::metaDataChanged, request, [this] { metaData(); });
        QObject::connect(reply, &QNetworkReply::redirected, request, [this](const QUrl& target) {
            if (!redirectAllowed(reply->url(), target)) {
                finish(std::unexpected(make(HttpError::RedirectRefused)));
                return;
            }
            // 중간 응답 본문을 최종 파일이나 메모리 결과에 섞지 않고, 받은 바이트에도 세지 않아요.
            // 상태·머리글도 비워 둬요. 마지막 응답은 옮겨 간 뒤의 것이고, 새 주소가 머리글을 보내기 전에 끝나면 0이에요.
            body.clear();
            receivedBytes = 0;
            status = 0;
            headers.clear();
            awaitingHeaders = true;
            if (download && (!file.resize(0) || !file.seek(0))) {
                finish(std::unexpected(make(HttpError::WriteFailed)));
                return;
            }
            reply->redirectAllowed();
        });
    }
};
HttpRequest::HttpRequest(QObject* parent) : QObject(parent), d_(std::make_unique<Private>()) { d_->request = this; }
HttpRequest::~HttpRequest() { d_->detach(); d_->cleanPartial(); }
void HttpRequest::abort() { d_->finish(std::unexpected(make(HttpError::Aborted))); }
int HttpRequest::status() const { return d_->status; }
QByteArray HttpRequest::responseHeader(const QByteArray& name) const
{
    for (const auto& [key, value] : d_->headers)
        if (key.compare(name, Qt::CaseInsensitive) == 0) return value;
    return {};
}
struct Http::Private {
    QNetworkAccessManager manager;
    std::optional<bool> online;
    HttpRequest* create(Http* http, const QUrl& url, const QString& path, bool download, const HttpOptions& options)
    {
        auto* request = new HttpRequest(http);
        auto& data = *request->d_;
        data.manager = &manager;
        data.url = url;
        data.path = path;
        data.download = download;
        data.options = options;
        QObject::connect(request, &HttpRequest::finished, http, [this, http](const auto& result) {
            // 취소는 서버에 닿았는지 알려 주지 않아요. 상태 오류와 크기 초과는 서버가 답했으니 온라인이에요.
            if (!result && result.error() == make(HttpError::Aborted)) return;
            const bool reached = result.has_value() || result.error() == make(HttpError::HttpStatus)
                || result.error() == make(HttpError::TooLarge);
            if (online == reached) return;
            online = reached;
            emit http->onlineChanged(reached);
        });
        QMetaObject::invokeMethod(request, [request] { request->d_->start(); }, Qt::QueuedConnection);
        return request;
    }
};
Http::Http(QObject* parent) : QObject(parent), d_(std::make_unique<Private>()) {}
Http::~Http() { qDeleteAll(findChildren<HttpRequest*>(QString(), Qt::FindDirectChildrenOnly)); }
HttpRequest* Http::get(const QUrl& url, const HttpOptions& options)
{
    return d_->create(this, url, {}, false, options);
}
HttpRequest* Http::download(const QUrl& url, const QString& path, const HttpOptions& options)
{
    return d_->create(this, url, path, true, options);
}
bool redirectAllowed(const QUrl& from, const QUrl& to)
{
    return from.scheme() == QStringLiteral("https") && to.scheme() == QStringLiteral("https");
}
bool retryAllowed(int status)
{
    return status < kHttpErrorStatusMin || status > kHttpClientErrorMax;
}
HttpError failureOf(QNetworkReply::NetworkError error, const QVariant& httpStatus)
{
    bool number = false;
    const int status = httpStatus.toInt(&number);
    if (httpStatus.isValid() && number && status >= kHttpErrorStatusMin) return HttpError::HttpStatus;
    return error == QNetworkReply::TimeoutError ? HttpError::TimedOut : HttpError::NetworkFailed;
}
kgc::app::errors::Result<void> trustCertificateFile(const QString& pemPath)
{
    auto config = QSslConfiguration::defaultConfiguration();
    // 꼭 경로를 받는 addCaCertificates를 써요. 목록을 받는 것은 시스템 루트 인증서를 필요할 때 읽는 기능을 꺼서,
    // 시스템 루트 인증서로 확인하던 다른 서버를 믿지 못하게 될 수 있어요.
    if (!config.addCaCertificates(pemPath, QSsl::Pem)) return std::unexpected(make(HttpError::BadCertificate));
    QSslConfiguration::setDefaultConfiguration(config);
    KGC_LOG_WARN(kCategory, NetEvent::CertificateTrusted, "Extra CA trusted: %1", pemPath);
    return {};
}
}
