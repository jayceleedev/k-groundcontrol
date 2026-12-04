// [0.8.0 6.1 8.4] specs/features/0.8.0-addon-code.md
// [0.8.0 6.5] specs/features/0.8.0-addon-code.md
#pragma once
#include "ProblemLimiter.h"
#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QObject>
#include <QString>
#include <QStringList>
#include <memory>
namespace kgc::addon {
// 플러그인 문제 한 줄이에요(problems.json의 항목 하나).
struct Problem {
    QDateTime time;            // 처음 생긴 때
    QDateTime lastTime;        // 마지막으로 합쳐진 때
    int count = 1;
    QString version;           // 그때 플러그인 버전
    QString app;               // 그때 앱 버전(빌드의 KGC_VERSION, §4.17)
    QString file;              // 플러그인 폴더 기준 상대 경로, 폴더 밖이면 URL 글, 없으면 ""; 코드 포인트 500개까지
    int line = 0;
    QString kind;              // load runtime console unresponsive network send settings window
    QString text;              // Qt·앱의 영어 글 그대로, 코드 포인트 2000개까지
    bool sinceLoad = false;    // 이번 실행의 마지막 불러오기 뒤에 생김(파일에 쓰지 않음)
};
struct AppInfo { QString pluginVersion; QString pluginApi; QString appVersion; QString appApi; QString source; };   // 복사 글 머리; appVersion = KGC_VERSION(§4.17)
QList<Problem> parseProblems(const QByteArray& json);
QByteArray writeProblems(const QList<Problem>& problems);
QString problemPlace(const QString& file, int line);                                       // "file:line", "file", "" — 이 한 곳(§8.3 AddonLook.h는 이 헤더를 include)
Problem clipProblem(Problem problem);                                                      // text·file을 한도로 자름
QString problemsText(const QString& id, const QList<Problem>& problems, const AppInfo& app);   // "문제 복사" 글
// 플러그인마다 문제 목록·제한기·problems.json을 맡아요(GUI 스레드).
class ProblemLog : public QObject {
    Q_OBJECT
public:
    ProblemLog(QString recordsDir, QObject* parent);
    ~ProblemLog() override;
    void load(const QStringList& names);             // 아직 읽지 않은 이름의 problems.json만 한 번 읽는다
    Admit add(const QString& name, Problem problem); // problem.time이 제한기의 시각
    void endWindow(const QString& name, const QDateTime& at);   // 10초 창 끝: 막은 수가 있으면 요약 한 줄
    QList<Problem> list(const QString& name) const;  // 오래된 것부터
    int sinceLoad(const QString& name) const;
    void markLoaded(const QString& name);
    bool clear(const QString& name);                 // 거짓 = problems.json 쓰기 실패(사용자가 누른 지우기라 앱 설정 토스트)
    QString copyText(const QString& name, const AppInfo& app) const;
    void forget(const QString& name);                // 지우기 전에: 메모리와 기다리는 저장을 버리고, 다시 load할 때까지 그 이름의 add를 버린다
    void flush();
signals:
    void changed(const QString& name);
private:
    struct Private;
    std::unique_ptr<Private> d_;
};
}
