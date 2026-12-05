// [0.8.0 5.9 T14] specs/features/0.8.0-addon-code.md
#include "Shapes.h"
#include "Constants.h"
#include "Manifest.h"
#include <QFileInfo>
#include <QRegularExpression>
#include <QVariantMap>
#include <cmath>
#include <optional>
namespace kgc::addon {
namespace {
// 플러그인에게 약속한 Theme 색 이름 24개예요(코드 스펙 §3.6). 지도 레이어는 이 이름을 Theme에서 읽어요.
const QStringList kShapeColourNames{
    QStringLiteral("window"), QStringLiteral("region"), QStringLiteral("surface"), QStringLiteral("surfaceAlt"), QStringLiteral("ink"),
    QStringLiteral("inkMuted"), QStringLiteral("inkInverse"), QStringLiteral("inkDisabled"), QStringLiteral("line"), QStringLiteral("lineStrong"),
    QStringLiteral("accent"), QStringLiteral("accentInk"), QStringLiteral("ok"), QStringLiteral("warn"), QStringLiteral("danger"),
    QStringLiteral("info"), QStringLiteral("okSoft"), QStringLiteral("warnSoft"), QStringLiteral("dangerSoft"), QStringLiteral("infoSoft"),
    QStringLiteral("addon"), QStringLiteral("addonSoft"), QStringLiteral("addonLine"), QStringLiteral("addonInk")};

// 수로 온 값만 받아요: QML의 수는 double이고, 글("35")·참거짓은 수가 아니에요.
std::optional<double> shapeNumber(const QVariant& value)
{
    switch (value.typeId()) {
    case QMetaType::Double:
    case QMetaType::Float:
    case QMetaType::Int:
    case QMetaType::UInt:
    case QMetaType::LongLong:
    case QMetaType::ULongLong: return value.toDouble();
    default: return std::nullopt;
    }
}

// {lat, lon} 한 점이에요. 둘 다 유한한 수이고 |lat| ≤ 90, |lon| ≤ 180이어야 해요.
std::optional<QGeoCoordinate> shapePoint(const QVariant& value)
{
    if (value.typeId() != QMetaType::QVariantMap) return std::nullopt;
    const QVariantMap map = value.toMap();
    const auto lat = shapeNumber(map.value(QStringLiteral("lat")));
    const auto lon = shapeNumber(map.value(QStringLiteral("lon")));
    if (!lat || !lon || !std::isfinite(*lat) || !std::isfinite(*lon)) return std::nullopt;
    if (std::abs(*lat) > 90 || std::abs(*lon) > 180) return std::nullopt;
    return QGeoCoordinate(*lat, *lon);
}

// 차례 3: 원·표식은 한 점, 선은 2점 이상·다각형은 3점 이상의 배열이에요.
QString shapePlaceFault(const QVariantMap& map, Shape& shape)
{
    if (shape.kind == QLatin1StringView("circle") || shape.kind == QLatin1StringView("marker")) {
        const auto point = shapePoint(map.value(shape.kind == QLatin1StringView("circle") ? QStringLiteral("center") : QStringLiteral("at")));
        if (!point) return QStringLiteral("bad coordinate");
        shape.points = {*point};
        return {};
    }
    const QVariant path = map.value(QStringLiteral("path"));
    const QVariantList points = path.toList();
    if (path.typeId() != QMetaType::QVariantList || points.size() < (shape.kind == QLatin1StringView("polygon") ? 3 : 2))
        return QStringLiteral("bad path");
    for (const QVariant& value : points) {
        const auto point = shapePoint(value);
        if (!point) return QStringLiteral("bad coordinate");
        shape.points.append(*point);
    }
    return {};
}

// 차례 8·9: 표식의 그림(plugin.json 경로와 같은 규칙에 .svg, 폴더 안의 파일 — 앱이 일꾼에서 그려요)과 글이에요.
QString markerFault(const QVariantMap& map, const QString& folder, Shape& shape)
{
    // 빈 글은 키가 없는 것과 같아요(그림 없음). 글이 아닌 값은 그대로 걸려요.
    const QVariant icon = map.value(QStringLiteral("icon"), QString());
    const QString file = icon.toString();
    if (icon.typeId() != QMetaType::QString) return QStringLiteral("bad icon");
    if (!file.isEmpty()) {
        if (!relativePathAllowed(file) || !file.endsWith(QLatin1StringView(".svg"), Qt::CaseInsensitive)
            || !QFileInfo(folder + QLatin1Char('/') + file).isFile())
            return QStringLiteral("bad icon");
        shape.icon = QUrl::fromLocalFile(folder + QLatin1Char('/') + file);
    }
    if (map.contains(QStringLiteral("text"))) {
        if (map.value(QStringLiteral("text")).typeId() != QMetaType::QString) return QStringLiteral("bad text");
        shape.text = map.value(QStringLiteral("text")).toString();
    }
    return {};
}

// 한 항목을 검사해 도형을 채워요. 걸리면 문제의 말을 돌려줘요(차례는 5.9-2의 1~9; 점 수 한도는 부르는 쪽이에요).
QString shapeFault(const QVariant& item, const QString& folder, Shape& shape)
{
    if (item.typeId() != QMetaType::QVariantMap) return QStringLiteral("not an object");
    const QVariantMap map = item.toMap();
    const QVariant kind = map.value(QStringLiteral("kind"));
    shape.kind = kind.typeId() == QMetaType::QString ? kind.toString() : QString();
    const bool circle = shape.kind == QLatin1StringView("circle");
    const bool marker = shape.kind == QLatin1StringView("marker");
    const bool polygon = shape.kind == QLatin1StringView("polygon");
    if (!circle && !marker && !polygon && shape.kind != QLatin1StringView("line")) return QStringLiteral("unknown kind");
    if (const QString fault = shapePlaceFault(map, shape); !fault.isEmpty()) return fault;
    if (circle) {
        const auto radius = shapeNumber(map.value(QStringLiteral("radiusM")));
        if (!radius || !std::isfinite(*radius) || *radius <= 0 || *radius > kShapeRadiusMaxM) return QStringLiteral("bad radius");
        shape.radiusM = *radius;
    }
    if (!marker && map.contains(QStringLiteral("width"))) {
        const auto width = shapeNumber(map.value(QStringLiteral("width")));
        if (!width || !std::isfinite(*width) || *width < 1 || *width > kShapeWidthMax) return QStringLiteral("bad width");
        shape.width = qRound(*width);
    }
    const QVariant colour = map.value(QStringLiteral("color"), QStringLiteral("accent"));
    if (colour.typeId() != QMetaType::QString || !shapeColourOk(colour.toString())) return QStringLiteral("bad colour");
    shape.color = colour.toString();
    if (circle || polygon) {
        // 빈 글은 키가 없는 것과 같아요(채우지 않음). 그 밖의 글은 선 색과 같은 규칙이에요.
        const QVariant fill = map.value(QStringLiteral("fill"), QString());
        if (fill.typeId() != QMetaType::QString || (!fill.toString().isEmpty() && !shapeColourOk(fill.toString())))
            return QStringLiteral("bad fill");
        shape.fill = fill.toString();
    }
    return marker ? markerFault(map, folder, shape) : QString();
}
}

ShapeSet parseShapes(const QVariantList& shapes, const QString& pluginFolder)
{
    // 잘못된 항목은 건너뛰고 좋은 항목은 그려요. 문제는 한 번 읽기에 첫 하나만 남겨요(같은 것은 문제 기록이 합쳐요).
    ShapeSet result;
    int points = 0;
    const auto fault = [&result](qsizetype index, const QString& why) {
        if (result.problems.isEmpty()) result.problems.append(QStringLiteral("Map shape %1: %2").arg(index).arg(why));
    };
    for (qsizetype index = 0; index < shapes.size(); ++index) {
        if (index >= kShapesMax) {
            fault(index, QStringLiteral("more than %1 shapes").arg(kShapesMax));
            break;
        }
        Shape shape;
        const QString why = shapeFault(shapes.at(index), pluginFolder, shape);
        if (!why.isEmpty()) {
            fault(index, why);
            continue;
        }
        if (points + shape.points.size() > kShapePointsMax) {
            fault(index, QStringLiteral("more than %1 points").arg(kShapePointsMax));
            continue;
        }
        points += int(shape.points.size());
        result.shapes.append(shape);
    }
    return result;
}

bool shapeColourOk(const QString& colour)
{
    static const QRegularExpression hex(QStringLiteral("^#([0-9a-fA-F]{6}|[0-9a-fA-F]{8})$"));
    return kShapeColourNames.contains(colour) || hex.match(colour).hasMatch();
}
}
