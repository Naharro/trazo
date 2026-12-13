#pragma once

#include <QChar>
#include <QPointF>
#include <QString>
#include <QStringList>
#include <QVector>
#include <optional>

// A letter as a child writes it: its width and its strokes in writing order.
//
// Coordinates are in "letter units": capitals and ascenders run from y = 0 to
// the baseline at y = 100, the x-height line sits at y = 40, descenders reach
// y = 135, and accents and tildes rise above to y = -30. Every stroke is a
// small path: M x y, L x y, Q cx cy x y, C c1x c1y c2x c2y x y, and
// A cx cy rx ry start sweep for an elliptical arc in degrees, where angles
// grow clockwise on screen (90 is straight down).
struct Glyph {
    double width = 0;
    QStringList strokes;
};

namespace Glyphs {

constexpr double Top = -32;
constexpr double CapLine = 0;
constexpr double MidLine = 40;
constexpr double BaseLine = 100;
constexpr double DescentLine = 135;
constexpr double Bottom = 140;

// The glyph for a character, composing accented letters (á, Ü, ñ) from their
// base letter and mark; nothing for a character Trazo can't draw.
std::optional<Glyph> glyph(QChar c);

// A stroke path as a dense polyline.
QVector<QPointF> outline(const QString &path);

// The same polyline with points evenly spaced along it.
QVector<QPointF> resample(const QVector<QPointF> &points, double spacing);

double length(const QVector<QPointF> &points);

}
