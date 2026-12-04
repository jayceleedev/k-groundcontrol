// [0.8.0 4.15] specs/features/0.8.0-addon-code.md
#pragma once
#include "Constants.h"
#include <QHash>
#include <QMutex>
#include <QString>
#include <QtGlobal>
#include <QtLogging>
#include <functional>
namespace kgc::addon {
// context.file → 그 플러그인 이름. "file:" 주소나 절대 경로만 보고(qrc:·다른 scheme·상대 이름·빈 글은 ""), §4.3 N2로 정리한 경로가
// 폴더와 같거나 "폴더/"로 시작하면 그 이름(윈도 꼴 폴더는 대소문자 무시, UrlPolicy와 같은 규칙); 없으면 ""
QString pluginOfFile(const QString& contextFile, const QHash<QString, QString>& folderToId);
class LineLimiter {                                   // 고정 창(kProblemWindow)마다 perWindow 줄
public:
    explicit LineLimiter(int perWindow = kConsoleLinesPerWindow);
    struct Take { bool write = false; int summary = 0; };   // summary > 0: 방금 끝난 창에서 버린 수
    Take take(qint64 nowMs);
    int expire(qint64 nowMs);                         // 창이 끝났으면 그 창에서 버린 수를 돌려주고 창을 닫음, 아니면 0
    int flush();                                      // 지금 창에서 버린 수를 돌려주고 0으로
private:
    int perWindow_;
    qint64 windowStart_ = -1;
    int written_ = 0;
    int dropped_ = 0;
};
// LogSink의 Qt 메시지 탭이에요: 플러그인 파일에서 난 console 메시지는 그 플러그인의 문제·DEBUG 줄로, 나머지 Qt 메시지는
// 10초에 50줄까지만 kgc.qt로 보내요(플러그인을 켰을 때만 있어요).
class ConsoleTap {
public:
    using Console = std::function<void(const QString& id, const QString& file, int line, const QString& text)>;   // 아무 스레드
    explicit ConsoleTap(Console console);
    void setPluginFolders(const QHash<QString, QString>& folderToId);   // GUI 스레드(시작·다시 읽기·하나 다시 읽기)
    bool take(QtMsgType type, const QMessageLogContext& context, const QString& text);   // LogSink 탭, 아무 스레드
    void expire();                                                     // GUI 스레드, addonPulse마다(§4.7)
    void flush();                                                      // AddonHost::shutdown()이 탭을 뗀 뒤
private:
    QMutex mutex_;
    QHash<QString, QString> folders_;
    QHash<QString, LineLimiter> perPlugin_;          // 처음 쓸 때 LineLimiter(kConsoleLinesPerWindow)
    LineLimiter qt_{kQtLinesPerWindow};
    Console console_;
};
}
