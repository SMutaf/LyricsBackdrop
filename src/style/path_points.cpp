#include "style/path_points.h"

#include <QStringList>

#include <algorithm>
#include <cmath>
#include <numbers>

namespace lw::style {
namespace {

// Enough for a drawn line to look drawn rather than stepped, and short
// enough that a path of a hundred points is still a readable line of text.
constexpr int kDigits = 4;

}  // namespace

QString formatPoints(const QList<QPointF>& points) {
    QStringList written;
    written.reserve(points.size());

    for (const QPointF& point : points) {
        written.append(QStringLiteral("%1,%2")
                           .arg(point.x(), 0, 'f', kDigits)
                           .arg(point.y(), 0, 'f', kDigits));
    }

    return written.join(QLatin1Char(' '));
}

QList<QPointF> wobbled(
    const QList<QPointF>& points, qreal amount, qreal waves, qreal phase, bool closed) {
    if (points.size() < 2 || qFuzzyIsNull(amount)) {
        return points;
    }

    QList<QPointF> moved;
    moved.reserve(points.size());

    const qsizetype last = points.size() - 1;

    for (qsizetype index = 0; index <= last; ++index) {
        // Which way the line is going here, taken from the points on
        // either side so that a corner is pushed the way the corner faces.
        const QPointF before = points.at(index > 0 ? index - 1 : (closed ? last : 0));
        const QPointF after = points.at(index < last ? index + 1 : (closed ? 0 : last));

        QPointF along = after - before;
        const qreal length = std::hypot(along.x(), along.y());
        if (qFuzzyIsNull(length)) {
            moved.append(points.at(index));
            continue;
        }

        along /= length;

        // Across the line, which is what a wave along a path displaces by.
        const QPointF across(-along.y(), along.x());

        const double where = static_cast<double>(index) / static_cast<double>(last);
        const double wave = std::sin(2.0 * std::numbers::pi * (waves * where + phase));

        // Faded in and out towards the ends of an open path, so the first
        // and last points do not move at all.
        const double pinned =
            closed ? 1.0 : std::sin(std::numbers::pi * std::clamp(where, 0.0, 1.0));

        moved.append(points.at(index) + across * (amount * wave * pinned));
    }

    return moved;
}

QList<QPointF> parsePoints(const QString& text) {
    QList<QPointF> points;

    const QStringList pairs = text.split(QLatin1Char(' '), Qt::SkipEmptyParts);
    points.reserve(pairs.size());

    for (const QString& pair : pairs) {
        const QStringList halves = pair.split(QLatin1Char(','), Qt::SkipEmptyParts);
        if (halves.size() != 2) {
            continue;
        }

        bool hasX = false;
        bool hasY = false;
        const double x = halves.at(0).toDouble(&hasX);
        const double y = halves.at(1).toDouble(&hasY);

        if (hasX && hasY) {
            points.append(QPointF(x, y));
        }
    }

    return points;
}

}  // namespace lw::style
