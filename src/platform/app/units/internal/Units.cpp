// [0.7.0 2.1 B1] specs/features/0.7.0-mission-code.md
#include <kgc/app/units/Units.h>
#include <cmath>
namespace kgc::app::units {
QString distanceText(double meters)
{
    if (std::isnan(meters)) return QStringLiteral("—");
    if (qRound(meters) < 1000) return QStringLiteral("%1 m").arg(qRound(meters));
    return QStringLiteral("%1 km").arg(lengthNumber(meters / 1000));
}
QString lengthNumber(double meters)
{
    auto text = QString::number(meters, 'f', 1);
    if (text.endsWith(QStringLiteral(".0"))) text.chop(2);
    return text;
}
QString positionText(double latDeg, double lonDeg)
{
    return QString::number(latDeg, 'f', 6) + QStringLiteral(", ") + QString::number(lonDeg, 'f', 6);
}
}
