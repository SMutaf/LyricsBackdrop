#pragma once

#include <QList>
#include <QPointF>
#include <QString>
#include <QtGlobal>

namespace lw::style {

// The points of a drawn path, as a document holds them.
//
// Written as text rather than as a list of objects: a path is the one thing
// in a theme file that is long, and "0.100,0.500 0.400,0.300" is both
// shorter and far easier to read than forty lines of JSON. It is also a
// property like any other, so the schema needs nothing new for it.
//
// Both numbers are fractions of the screen, so a path drawn on one monitor
// is the same shape on another.

[[nodiscard]] QString formatPoints(const QList<QPointF>& points);

// Whatever can be read, in the order it was written. Anything unreadable is
// skipped rather than refused: half a path is still a path, and a theme file
// somebody typed by hand should not disappear over a stray comma.
[[nodiscard]] QList<QPointF> parsePoints(const QString& text);

// The same path with a wave run along it.
//
// Each point is pushed sideways, across the line rather than along it, by a
// wave of `waves` cycles over the whole path. `phase` is where that wave has
// got to, which is what makes it travel.
//
// The ends of an open path do not move. A line drawn from one side of the
// screen to the other should stay attached to both sides however hard the
// music pushes it, so the wave is faded in and out towards the ends. A
// closed path has no ends and is pushed all the way round.
[[nodiscard]] QList<QPointF> wobbled(
    const QList<QPointF>& points, qreal amount, qreal waves, qreal phase, bool closed);

}  // namespace lw::style
