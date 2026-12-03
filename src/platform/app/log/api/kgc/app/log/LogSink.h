// [0.8.0 2.4] specs/features/0.8.0-addon-code.md
// [0.0.3 T7 T8] specs/features/0.0.3-windows.md
// [0.0.1 T1] specs/features/0.0.1-shell.md
#pragma once
#include <kgc/app/log/LogLevel.h>
#include <QStringList>
#include <QtLogging>
#include <functional>

namespace kgc::app::log {
/** Qt 메시지를 파일에 쓰기 전에 먼저 받아 보는 고리의 꼴이에요.
 * 입력: Qt 메시지의 수준 type, 낸 자리 context, 글 text예요.
 * 출력: 참이면 고리가 가져간 것이라 LogSink가 "kgc.qt"로 쓰지 않아요. 거짓이면 지금처럼 써요.
 * 실패: 없어요. 고리는 스스로 Qt 메시지를 내지 않아야 해요(내면 처리기로 되돌아와요).
 */
using QtMessageTap = std::function<bool(QtMsgType type, const QMessageLogContext& context, const QString& text)>;
struct LogEvent;
class LogFeed;
namespace detail {
// 수준 매크로의 구현만 접근하도록 공개 서비스와 구분해요.
template<class... Values>
void writeLog(LogLevel level, const char* category, LogEvent event, const char* eventName,
              const char* message, const Values&... values);
}
/** 앱과 Qt의 로그를 같은 파일에 기록해요.
 * 입력: 없음.
 * 출력: 없음.
 * 실패: 없음.
 */
class LogSink {
public:
/** 로그 파일과 Qt 메시지 처리기를 준비해요.
 * 입력: 폴더와 최소 수준과 회전 크기와 보관 개수.
 * 출력: 준비 성공 여부.
 * 실패: 파일을 열 수 없으면 false.
 */
    static bool install(const QString& dir, LogLevel level, int maxFileMB, int maxFiles);
    /** 화면으로 로그를 전달할 통로를 붙이거나 떼어요.
     * 입력: 엔진보다 오래 사는 통로와 조립이 넘긴 경고 출처 접두 목록, 떼려면 nullptr.
     * 출력: 없음.
     * 실패: 없음.
     */
    static void attachFeed(LogFeed* feed, QStringList guardFilePrefixes = {});
    /** Qt 메시지를 먼저 받아 볼 고리 하나를 두거나 지워요.
     * 입력: 고리 tap이며, 앞 고리를 바꿔요. 빈 함수면 고리를 지워요.
     * 출력: 없음. 고리는 Qt 메시지 처리기 안에서 파일에 쓰기 전에, 그 메시지를 낸 스레드에서 잠금 밖으로 불려요.
     * 실패: 없음.
     */
    static void setQtMessageTap(QtMessageTap tap);
private:
    template<class... Values>
    friend void detail::writeLog(LogLevel, const char*, LogEvent, const char*, const char*, const Values&...);
    static void write(LogLevel level, const QString& category, const QString& event, const QString& message,
                      const QMessageLogContext& context = {});
    static QString format(LogLevel level, const QString& category,
                          const QString& event, const QString& message);
    static LogLevel fromQtLevel(QtMsgType level);
};
}
