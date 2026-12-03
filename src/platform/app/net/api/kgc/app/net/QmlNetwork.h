// [0.8.0 2.3a] specs/features/0.8.0-addon-code.md
#pragma once
#include <QString>
#include <QUrl>
#include <atomic>
#include <functional>
#include <memory>
class QQmlNetworkAccessManagerFactory;
namespace kgc::app::net {
/** 플러그인 엔진이 낸 네트워크 요청 하나를 관찰자에게 알려요.
 * 입력: 공장을 만들 때 받은 꼬리표 tag(플러그인 id), 요청한 주소 url, 내보냈는지 allowed예요.
 * 출력: 없어요. 값만 담아요.
 * 실패: 없어요.
 */
struct QmlRequest { QString tag; QUrl url; bool allowed = false; };          // tag = 플러그인 id
/** 플러그인 엔진의 요청을 받아 보는 관찰자의 꼴이에요.
 * 입력: 요청 하나 request예요.
 * 출력: 없어요. 요청한 스레드(GUI 또는 그림 읽기 스레드)에서 불리므로 받는 쪽이 GUI로 넘겨요.
 * 실패: 없어요.
 */
using QmlRequestObserver = std::function<void(const QmlRequest& request)>;  // 요청한 스레드(GUI 또는 그림 읽기 스레드)에서 불림
/** 플러그인 엔진이 내보내도 되는 주소인지 판정해요.
 * 입력: 요청 주소 url이에요.
 * 출력: 유효하고 scheme이 https이고 호스트가 있으면 참이에요. scheme·호스트의 대소문자는 QUrl이 다듬은 값으로 봐요.
 * 실패: http·ftp·file·data·qrc·wss·상대 주소·"//host" 꼴은 거짓이에요.
 */
bool qmlRequestAllowed(const QUrl& url);                                     // 유효하고 scheme이 https이고 호스트가 있을 때만 참
/** 플러그인 엔진 하나에 줄 네트워크 공장을 만들어요. HTTPS만 내보내고 플러그인 id를 User-Agent에 적어요.
 * 입력: 꼬리표 tag(플러그인 id), 요청마다 부를 관찰자 observer, 닫힘 표시 closed(없으면 닫지 않음)예요.
 * 출력: 공장이에요. 엔진은 공장을 소유하지 않으므로 부르는 쪽이 엔진보다 오래 들고 있어요.
 *       허용한 요청은 관찰자에 {tag, url, true}를 알리고 "K-GroundControl/<버전> plugin/<tag>" 머리글과
 *       덜 안전한 곳으로 옮기지 않는 넘겨주기 규칙으로 내보내요.
 * 실패: 허용하지 않는 주소는 관찰자에 {tag, url, false}를 알리고 denied://refused로 바꿔 네트워크에 닿지 않고 곧바로 실패해요.
 *       closed가 참이면(이미 만든 관리자 포함) 모든 요청을 관찰자 없이 denied://refused로 바꿔요.
 */
// closed가 있고 참이면(이미 만든 관리자 포함) 모든 요청을 denied://refused로, 관찰자는 부르지 않음 — addon이 붙잡은 엔진(§4.12 7)
std::unique_ptr<QQmlNetworkAccessManagerFactory> createQmlNetworkFactory(QString tag, QmlRequestObserver observer,
                                                                          std::shared_ptr<const std::atomic<bool>> closed = {});
}
