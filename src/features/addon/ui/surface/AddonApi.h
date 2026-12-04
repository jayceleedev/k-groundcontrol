// [0.8.0 3.2 3.3] specs/features/0.8.0-addon-code.md
#pragma once
#include <QObject>
#include <QQmlEngine>
#include <QString>
#include <QUrl>
namespace kgc::addon {
class AddonHost;
/** 플러그인 엔진마다 하나씩 있는 Addon 싱글턴이에요(플러그인 API 1.0의 이름표 멤버).
 * 입력: AddonUiLink가 그 엔진의 QML이 돌기 전에 만들어 엔진 속성 "kgcAddonApi"에 둬요(부모 = 그 플러그인 엔진).
 * 출력: id·version·apiVersion(plugin.json 그대로), appApiVersion(앱의 플러그인 API), folder(플러그인 폴더의 file: 주소, /로 끝남),
 *       language(앱 언어 "ko"·"en")와 languageChanged예요.
 * 실패: 앱 엔진에서는 null이에요. plugin.json을 찾지 못하면 이름표는 빈 글이에요.
 */
class AddonApi : public QObject {
    Q_OBJECT
    QML_NAMED_ELEMENT(Addon)
    QML_SINGLETON
    Q_PROPERTY(QString id READ id CONSTANT)
    Q_PROPERTY(QString version READ version CONSTANT)
    Q_PROPERTY(QString apiVersion READ apiVersion CONSTANT)
    Q_PROPERTY(QString appApiVersion READ appApiVersion CONSTANT)
    Q_PROPERTY(QUrl folder READ folder CONSTANT)
    Q_PROPERTY(QString language READ language NOTIFY languageChanged)
public:
    /** 그 플러그인의 이름표를 읽어 둬요.
     * 입력: 호스트, 플러그인 이름(폴더 이름 = plugin.json id), 그 플러그인의 엔진(부모)이에요.
     * 출력: 엔진과 함께 지워지는 객체예요.
     * 실패: 목록에 그 이름이 없으면 이름표가 빈 글이에요.
     */
    AddonApi(AddonHost& host, const QString& pluginId, QQmlEngine* engine);   // parent = that plugin's engine
    /** Qt가 그 엔진의 Addon을 얻을 때 불러요.
     * 입력: Qt가 넘긴 엔진이에요.
     * 출력: 플러그인 엔진이면 엔진 속성 "kgcAddonApi"의 객체(C++ 소유)예요.
     * 실패: 앱 엔진이거나 그 속성이 없으면 null이에요.
     */
    static AddonApi* create(QQmlEngine* engine, QJSEngine* scriptEngine);
    QString id() const;
    QString version() const;
    QString apiVersion() const;
    QString appApiVersion() const;
    QUrl folder() const;
    QString language() const;
    /** C++에서만 써요: 표면 객체가 이 플러그인의 호스트에 닿는 길이에요.
     * 입력: 없음.
     * 출력: 호스트예요.
     * 실패: 없음.
     */
    AddonHost& host() const;
signals:
    void languageChanged();
private:
    AddonHost& host_;
    QString id_;
    QString version_;
    QString apiVersion_;
    QUrl folder_;
};
}
