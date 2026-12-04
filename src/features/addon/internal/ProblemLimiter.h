// [0.8.0 6.5] specs/features/0.8.0-addon-code.md
#pragma once
#include <QList>
#include <QString>
#include <QtGlobal>
namespace kgc::addon {
// 같은 문제인지 가르는 열쇠예요(kind·file·line·text가 모두 같으면 같은 문제).
struct ProblemKey { QString kind; QString file; int line = 0; QString text;
                    bool operator==(const ProblemKey&) const = default; };
enum class Admit { New, Merged, Suppressed };
class ProblemLimiter {    // 플러그인마다 하나, 불러오기(markLoaded)와 문제 지우기 때 새로 만든다
public:
    Admit admit(const ProblemKey& key, qint64 nowMs);
    int suppressed() const;              // 마지막 resetWindow 뒤 Suppressed 수
    void resetWindow(qint64 nowMs);
private:
    QList<ProblemKey> kept_;             // New로 받은 열쇠, 많아야 kProblemMax
    qint64 windowStart_ = -1;
    int fresh_ = 0;                      // 이 창의 New 수
    int suppressed_ = 0;
};
}
