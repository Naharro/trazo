#include "backend.h"

#include "glyphs.h"

#include <QLineF>
#include <limits>
#include <cmath>

namespace {

// Jumps between strokes count for less distance than driving, so the car
// doesn't spend most of a word in the air.
constexpr double HopWeight = 0.5;

double distance(QPointF a, QPointF b) { return QLineF(a, b).length(); }

// A dot (the one on i or j) is done by touching it.
bool isTap(const QVector<QPointF> &stroke) { return Glyphs::length(stroke) < 8; }

}

Backend::Backend(QObject *parent) : QObject(parent) {}

QString Backend::sequence() {
    return QStringLiteral("ABCDEFGHIJKLMNÑOPQRSTUVWXYZabcdefghijklmnñopqrstuvwxyz0123456789");
}

bool Backend::supports(const QString &text) const {
    for (QChar c : text)
        if (!c.isSpace() && !Glyphs::glyph(c))
            return false;
    return true;
}

void Backend::setText(const QString &text) {
    const QString limited = text.left(MaxLength);
    if (limited == m_text && !m_drawingMode)
        return;
    // Typing a letter always means tracing letters.
    m_text = limited;
    m_drawingMode = false;
    rebuild();
    emit textChanged();
    emit progressChanged();
}

void Backend::rebuild() {
    m_strokes.clear();
    m_strokeLetter.clear();
    m_strokeNumber.clear();
    m_missing.clear();
    if (m_drawingMode)
        buildDrawing();
    else
        buildText();

    m_journeyLength = 0;
    for (int i = 0; i < m_strokes.size(); ++i) {
        if (i > 0)
            m_journeyLength += distance(m_strokes[i - 1].last(), m_strokes[i].first()) * HopWeight;
        m_journeyLength += Glyphs::length(m_strokes[i]);
    }

    m_stroke = 0;
    m_index = 0;
    m_tracing = false;
    m_undo.clear();
    m_redo.clear();
}

void Backend::buildText() {
    double x = 0;
    int letter = 0;
    for (QChar c : m_text) {
        if (c.isSpace()) {
            x += SpaceWidth;
            continue;
        }
        const auto glyph = Glyphs::glyph(c);
        if (!glyph) {
            if (!m_missing.contains(c))
                m_missing += c;
            continue;
        }
        if (letter > 0)
            x += LetterGap;
        int number = 1;
        for (const QString &path : glyph->strokes) {
            QVector<QPointF> points = Glyphs::resample(Glyphs::outline(path), Spacing);
            for (QPointF &p : points)
                p.rx() += x;
            m_strokes << points;
            m_strokeLetter << letter;
            m_strokeNumber << number++;
        }
        x += glyph->width;
        ++letter;
    }
    m_width = x;

    // Only as tall as the letters need: the capital line and baseline always
    // show, accents and descenders add room only when the text has them, so
    // a child's letter fills as much of the screen as it can.
    m_left = 0;
    m_right = std::max(m_width, 60.0);
    m_top = Glyphs::CapLine;
    m_bottom = Glyphs::BaseLine;
    for (const auto &stroke : m_strokes)
        for (const QPointF &p : stroke) {
            m_top = std::min(m_top, p.y());
            m_bottom = std::max(m_bottom, p.y());
        }
    m_top -= Margin;
    m_bottom += Margin;
}

void Backend::buildDrawing() {
    const Drawing &drawing = Drawings::all()[m_drawing];
    int number = 1;
    for (const QString &path : drawing.strokes) {
        m_strokes << Glyphs::resample(Glyphs::outline(path), Spacing);
        m_strokeLetter << 0;
        m_strokeNumber << number++;
    }

    // Fit the picture with its fills, which can reach past the strokes.
    QVector<QVector<QPointF>> outlines = m_strokes;
    for (const auto &fill : drawing.fills)
        outlines << Glyphs::outline(fill.path);
    m_left = m_top = std::numeric_limits<double>::max();
    m_right = m_bottom = std::numeric_limits<double>::lowest();
    for (const auto &outline : outlines)
        for (const QPointF &p : outline) {
            m_left = std::min(m_left, p.x());
            m_right = std::max(m_right, p.x());
            m_top = std::min(m_top, p.y());
            m_bottom = std::max(m_bottom, p.y());
        }
    m_left -= Margin;
    m_right += Margin;
    m_top -= Margin;
    m_bottom += Margin;
    m_width = m_right - m_left;
}

void Backend::setDrawingMode(bool on) {
    if (on == m_drawingMode)
        return;
    m_drawingMode = on;
    rebuild();
    emit textChanged();
    emit progressChanged();
}

void Backend::setDrawing(int index) {
    index = std::clamp(index, 0, int(Drawings::all().size()) - 1);
    if (index == m_drawing && m_drawingMode)
        return;
    m_drawing = index;
    m_drawingMode = true;
    rebuild();
    emit textChanged();
    emit progressChanged();
}

QStringList Backend::drawingNames() const {
    QStringList names;
    for (const auto &drawing : Drawings::all())
        names << drawing.name;
    return names;
}

const Drawing *Backend::currentDrawing() const {
    return m_drawingMode ? &Drawings::all()[m_drawing] : nullptr;
}

QRectF Backend::bounds() const {
    return QRectF(m_left, m_top, m_right - m_left, m_bottom - m_top);
}

bool Backend::press(QPointF point) {
    if (m_strokes.isEmpty() || completed())
        return false;
    const auto &stroke = m_strokes[m_stroke];
    if (distance(point, stroke[m_index]) > startTolerance()) {
        emit missed();
        return false;
    }
    m_undo.push({m_stroke, m_index});
    m_redo.clear();
    m_tracing = true;
    m_last = point;
    if (isTap(stroke))
        completeStroke(point);
    else
        step(point);
    emit progressChanged();
    if (completed())
        emit finished();
    return true;
}

void Backend::move(QPointF point) {
    if (!m_tracing)
        return;
    const State before{m_stroke, m_index};

    // Pointer events arrive far apart when a finger moves fast, so walk the
    // gap in small steps; otherwise a quick swipe would look like a jump off
    // the line.
    const double gap = distance(m_last, point);
    const int steps = std::max(1, int(std::ceil(gap / Spacing)));
    for (int k = 1; k <= steps && m_tracing && !completed(); ++k)
        step(m_last + (point - m_last) * (double(k) / steps));
    m_last = point;

    if (before.stroke != m_stroke || before.index != m_index || !m_tracing) {
        emit progressChanged();
        if (completed())
            emit finished();
    }
}

void Backend::release() {
    if (!m_tracing)
        return;
    m_tracing = false;
    emit progressChanged();
}

void Backend::step(QPointF point) {
    const auto &stroke = m_strokes[m_stroke];
    if (isTap(stroke)) {
        if (distance(point, stroke.first()) <= startTolerance())
            completeStroke(point);
        return;
    }

    // Follow the finger to the nearest point on the stretch of line just
    // ahead. Looking only a short way ahead keeps an O from jumping to its
    // end, which sits beside its start, and stops shortcuts across a letter.
    // A point counts only if it's closer to the finger than where the line
    // already is, so a finger resting or sliding off to one side doesn't
    // creep the line on.
    int best = m_index;
    double bestDistance = distance(point, stroke[m_index]);
    const int ahead = std::min<int>(stroke.size() - 1, m_index + int(LookAhead / Spacing));
    for (int j = m_index + 1; j <= ahead; ++j) {
        const double d = distance(point, stroke[j]);
        if (d <= tolerance() && d < bestDistance) {
            best = j;
            bestDistance = d;
        }
    }
    m_index = best;

    if (m_index >= stroke.size() - 2) {
        completeStroke(point);
        return;
    }
    if (distance(point, stroke[m_index]) > lostDistance()) {
        m_tracing = false;
        emit lost();
    }
}

void Backend::completeStroke(QPointF point) {
    ++m_stroke;
    m_index = 0;
    // Keep going without lifting when the next stroke starts right where the
    // finger is, as the second stroke of u does.
    m_tracing = m_stroke < m_strokes.size() && distance(point, m_strokes[m_stroke].first()) <= tolerance();
}

void Backend::restore(State state) {
    m_stroke = state.stroke;
    m_index = state.index;
    m_tracing = false;
    emit progressChanged();
}

void Backend::restart() {
    if (!started())
        return;
    m_undo.push({m_stroke, m_index});
    m_redo.clear();
    restore({0, 0});
}

void Backend::undo() {
    if (m_undo.isEmpty())
        return;
    m_redo.push({m_stroke, m_index});
    restore(m_undo.pop());
}

void Backend::redo() {
    if (m_redo.isEmpty())
        return;
    m_undo.push({m_stroke, m_index});
    const State state = m_redo.pop();
    restore(state);
    if (completed())
        emit finished();
}

void Backend::next() { stepSequence(1); }
void Backend::previous() { stepSequence(-1); }

void Backend::stepSequence(int direction) {
    if (m_drawingMode) {
        const int count = Drawings::all().size();
        setDrawing((m_drawing + direction + count) % count);
        return;
    }
    const QString order = sequence();
    const int at = m_text.size() == 1 ? order.indexOf(m_text[0]) : -1;
    if (at < 0) {
        // A word, or a letter outside the sequence: go back to its start.
        if (m_text.isEmpty())
            setText(order.left(1));
        else
            restart();
        return;
    }
    setText(order.mid((at + direction + order.size()) % order.size(), 1));
}

CarPose Backend::carPose(double progress) const {
    CarPose pose;
    if (m_strokes.isEmpty())
        return pose;
    double remaining = std::clamp(progress, 0.0, 1.0) * m_journeyLength;

    for (int i = 0; i < m_strokes.size(); ++i) {
        const auto &stroke = m_strokes[i];
        if (i > 0) {
            const QPointF from = m_strokes[i - 1].last(), to = stroke.first();
            const double hop = distance(from, to) * HopWeight;
            if (hop > 0 && remaining <= hop) {
                const double t = remaining / hop;
                pose.position = from + (to - from) * t;
                pose.lift = std::sin(M_PI * t) * std::min(40.0, 12 + hop * 0.5);
                pose.angle = to.x() >= from.x() ? 0 : 180;
                return pose;
            }
            remaining -= hop;
        }
        for (int k = 1; k < stroke.size(); ++k) {
            const double segment = distance(stroke[k - 1], stroke[k]);
            if (remaining <= segment || (i == m_strokes.size() - 1 && k == stroke.size() - 1)) {
                const double t = segment > 0 ? std::min(1.0, remaining / segment) : 0;
                pose.position = stroke[k - 1] + (stroke[k] - stroke[k - 1]) * t;
                // Heading over a few points either side, so the car turns
                // smoothly instead of twitching with each sample.
                const QPointF a = stroke[std::max(0, k - 3)], b = stroke[std::min<int>(stroke.size() - 1, k + 2)];
                pose.angle = std::atan2(b.y() - a.y(), b.x() - a.x()) * 180 / M_PI;
                return pose;
            }
            remaining -= segment;
        }
    }
    pose.position = m_strokes.last().last();
    return pose;
}
