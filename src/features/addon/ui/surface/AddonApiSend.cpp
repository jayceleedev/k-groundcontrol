// [0.8.0 3.2 3.3 5.8 5.12] specs/features/0.8.0-addon-code.md
#include "AddonApi.h"
#include "AddonHost.h"
#include "Constants.h"
#include <QChar>
namespace kgc::addon {
bool AddonApi::notify(const QString& text, const QString& level)
{
    // 멈춘 플러그인의 표면은 알리지 않고 문제·로그도 남기지 않아요(§5.12).
    if (closed_) return false;
    if (level != QLatin1StringView("info") && level != QLatin1StringView("warning")) return false;
    // 줄바꿈·탭·U+2028·방향 제어 따위는 코드 포인트 하나마다 빈칸이에요: 둘째 줄을 이름 없이 시작해 앱의 글처럼 보이게 하지 못해요.
    // (QStringIterator는 Qt 비공개 헤더라 짝 서로게이트를 직접 묶어요.)
    QString shown;
    shown.reserve(text.size());
    for (qsizetype at = 0; at < text.size(); ++at) {
        const bool pair = text.at(at).isHighSurrogate() && at + 1 < text.size() && text.at(at + 1).isLowSurrogate();
        const char32_t point = pair ? QChar::surrogateToUcs4(text.at(at), text.at(at + 1)) : text.at(at).unicode();
        const QChar::Category category = QChar::category(point);
        const bool blank = category == QChar::Other_Control || category == QChar::Other_Format || category == QChar::Separator_Line
                           || category == QChar::Separator_Paragraph;
        if (blank) shown.append(QLatin1Char(' '));
        else shown.append(text.mid(at, pair ? 2 : 1));
        if (pair) ++at;
    }
    shown = shown.trimmed();
    if (shown.isEmpty()) return false;
    if (notifiedAt_.isValid() && notifiedAt_.elapsed() < kNotifyPeriod.count()) {
        addProblem(QStringLiteral("runtime"), QStringLiteral("Notification dropped: more than one per 2 s"));
        return false;
    }
    notifiedAt_.start();
    host_.notify(id_, shown, level);
    return true;
}
}
