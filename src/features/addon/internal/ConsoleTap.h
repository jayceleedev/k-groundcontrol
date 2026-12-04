// [0.8.0 4.15] specs/features/0.8.0-addon-code.md
#pragma once
#include "Constants.h"
#include <QHash>
#include <QString>
#include <QtGlobal>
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
}
