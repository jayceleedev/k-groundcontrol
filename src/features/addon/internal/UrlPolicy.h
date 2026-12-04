// [0.8.0 T35d] specs/features/0.8.0-addon.md
// [0.8.0 4.3] specs/features/0.8.0-addon-code.md
#pragma once
#include <QByteArray>
#include <QChar>
#include <QList>
#include <QQmlAbstractUrlInterceptor>
#include <QString>
#include <QStringList>
#include <QUrl>
#include <atomic>
#include <functional>
namespace kgc::addon {
// 플러그인 엔진이 부른 주소의 판정이에요.
enum class UrlVerdict { Allow, BlockAppModule, BlockAddonUi, BlockQtModule, BlockOutside, BlockRemote, BlockScheme, BlockNativeQmldir };
struct UrlFacts {
    QUrl url;
    bool code = false;              // DataType이 UrlString이 아닌 주소(코드)예요
    bool qmldir = false;            // DataType이 QmldirFile이에요
    QString pluginFolder;           // 정규 경로예요
    QString qtQmlDir;               // 정규 경로예요
    bool qmldirHasPlugin = false;   // pluginFolder 안의 그 qmldir에 "plugin"/"optional plugin" 줄이 있거나 64 KiB보다 길어요
    bool qmldirReserved = false;    // pluginFolder 안의 그 qmldir에 Qt… 또는 Kgc…를 이름으로 하는 "module" 줄이 있어요(qmldirNamesReserved)
};
QString normalisedPath(const QUrl& url);   // qrc:는 풀어서 정리하고, file:은 로컬 경로로 바꿔 정리하고, 나머지는 빈 문자열이에요
UrlVerdict urlVerdict(const UrlFacts& facts);
bool qmldirNamesReserved(const QByteArray& qmldir);   // 이름이 "Qt"나 "Kgc"로 시작하는 "module" 줄이 있는지 봐요(qmldir 낱말 기준)
// 가로채기가 막은 주소를 돌려 보낸 자리인지 봐요: scheme qrc이고 경로가 정확히 /kgc-blocked/ 뒤에 ASCII 숫자 하나 이상이에요.
// 창 지킴의 qrc: 처리기가 이 주소를 플랫폼에 넘기지 않고 버려요.
bool blockedRedirect(const QUrl& url);
// qmldir 바이트를 CODE §4.3의 "qmldir 낱말" 규칙으로 줄마다 낱말 목록으로 나눠요.
// UTF-8로 읽고 맨 앞의 BOM 하나는 버려요. 공백(탭 포함)이 낱말을 가르고, 낱말의 처음이 '#'이면 그 줄 끝까지 주석이에요.
// 낱말의 맨 앞과 맨 뒤의 '"' 하나씩은 벗겨요. Qt의 qmldir 읽기와 같게 나눠서 따옴표·BOM·탭으로 숨긴 줄을 놓치지 않아요.
// qmldirNamesReserved와 FolderScan의 qmldirHasPlugin이 같은 낱말을 써요.
// 입력: qmldir 파일의 바이트.
// 출력: 원래 줄 수만큼의 낱말 목록(빈 줄과 주석뿐인 줄은 빈 목록).
// 실패: 없어요(잘못된 UTF-8은 대체 문자로 읽어요).
QList<QStringList> qmldirWordLines(const QByteArray& qmldir);
// 플러그인 엔진 하나의 가로채기예요. Qt가 형 적재 스레드에서도 부르므로 바꾸는 상태는 원자 셈 하나뿐이에요.
class AddonUrlInterceptor : public QQmlAbstractUrlInterceptor {
public:
    using Blocked = std::function<void(const QUrl& url, UrlVerdict verdict, bool code)>;   // 어느 스레드에서나 불려요
    AddonUrlInterceptor(QString pluginFolder, QString qtQmlDir, Blocked blocked);
    QUrl intercept(const QUrl& url, DataType type) override;
private:
    QString folder_;
    QString qtQmlDir_;
    Blocked blocked_;
    std::atomic<int> redirected_{0};
};
}
