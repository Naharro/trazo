#include "traceview.h"

#include "glyphs.h"

#include <QLineF>
#include <QLoggingCategory>
#include <QPainter>
#include <QQuickWindow>
#include <QScreen>
#include <QPainterPath>
#include <QtMath>
#include <cmath>

// QT_LOGGING_RULES="trazo.input.debug=true" shows every pointer event and
// where it lands, to see why a trace doesn't take.
Q_LOGGING_CATEGORY(lcInput, "trazo.input", QtWarningMsg)

namespace {

const QColor Paper("#0e0e10");
const QColor Guide("#25252b");
const QColor Current("#1f4a2c");
const QColor Later("#1c1c21");
const QColor Road("#3b3b43");
const QColor Go("#34c759");
constexpr double FingerPixels = 56;

QPainterPath polyline(const QVector<QPointF> &points, int upTo = -1) {
    QPainterPath path;
    const int last = upTo < 0 ? points.size() - 1 : std::min<int>(upTo, points.size() - 1);
    if (points.isEmpty())
        return path;
    path.moveTo(points.first());
    for (int i = 1; i <= last; ++i)
        path.lineTo(points[i]);
    return path;
}

QPen roundPen(const QColor &color, double width) {
    QPen pen(color, width);
    pen.setCapStyle(Qt::RoundCap);
    pen.setJoinStyle(Qt::RoundJoin);
    return pen;
}

QPen cosmeticPen(const QColor &color, double width, const QVector<qreal> &dashes = {}) {
    QPen pen(color, width);
    pen.setCosmetic(true);
    pen.setCapStyle(Qt::RoundCap);
    if (!dashes.isEmpty())
        pen.setDashPattern(dashes);
    return pen;
}

// The direction of travel at a point, from its neighbours.
QPointF heading(const QVector<QPointF> &points, int at) {
    const QPointF a = points[std::max(0, at - 2)], b = points[std::min<int>(points.size() - 1, at + 2)];
    const QPointF d = b - a;
    const double length = std::hypot(d.x(), d.y());
    return length > 0 ? d / length : QPointF(1, 0);
}

void chevron(QPainter *painter, QPointF at, QPointF direction, double size) {
    const QPointF normal(-direction.y(), direction.x());
    const QPointF tip = at + direction * size * 0.5;
    QPainterPath path;
    path.moveTo(tip - direction * size + normal * size * 0.7);
    path.lineTo(tip);
    path.lineTo(tip - direction * size - normal * size * 0.7);
    painter->drawPath(path);
}

void badge(QPainter *painter, QPointF at, double radius, const QColor &fill, const QColor &ink, int number) {
    painter->setPen(Qt::NoPen);
    painter->setBrush(fill);
    painter->drawEllipse(at, radius, radius);
    QFont font = painter->font();
    font.setPixelSize(int(radius * 1.25));
    font.setBold(true);
    painter->setFont(font);
    painter->setPen(ink);
    painter->drawText(QRectF(at.x() - radius, at.y() - radius, radius * 2, radius * 2), Qt::AlignCenter,
                      QString::number(number));
}

}

TraceView::TraceView(QQuickItem *parent) : QQuickPaintedItem(parent) {
    setAntialiasing(true);
    setAcceptedMouseButtons(Qt::LeftButton);
    setAcceptTouchEvents(true);
    setFillColor(Paper);
}

void TraceView::setLesson(Backend *lesson) {
    if (m_lesson == lesson)
        return;
    if (m_lesson)
        disconnect(m_lesson, nullptr, this, nullptr);
    m_lesson = lesson;
    if (m_lesson) {
        connect(m_lesson, &Backend::textChanged, this, [this] { update(); });
        connect(m_lesson, &Backend::progressChanged, this, [this] { update(); });
    }
    emit lessonChanged();
    update();
}

void TraceView::setAccent(const QColor &accent) {
    if (m_accent == accent)
        return;
    m_accent = accent;
    emit accentChanged();
    update();
}

void TraceView::setCarProgress(double progress) {
    if (qFuzzyCompare(m_carProgress, progress))
        return;
    m_carProgress = progress;
    emit carChanged();
    update();
}

void TraceView::setCarVisible(bool visible) {
    if (m_carVisible == visible)
        return;
    m_carVisible = visible;
    emit carChanged();
    update();
}

void TraceView::setPulse(double pulse) {
    if (qFuzzyCompare(m_pulse, pulse))
        return;
    m_pulse = pulse;
    emit pulseChanged();
    if (m_lesson && !m_lesson->completed())
        update();
}

void TraceView::setColorProgress(double progress) {
    if (qFuzzyCompare(m_colorProgress, progress))
        return;
    m_colorProgress = progress;
    emit colorChanged();
    update();
}

QTransform TraceView::toPixels() const {
    QRectF bounds = m_lesson ? m_lesson->bounds() : QRectF(0, Glyphs::Top, 60, Glyphs::Bottom - Glyphs::Top);
    bounds.adjust(-16, 0, 16, 0);
    const double scale = std::min(width() / bounds.width(), height() / bounds.height());
    const double x = (width() - bounds.width() * scale) / 2 - bounds.left() * scale;
    const double y = (height() - bounds.height() * scale) / 2 - bounds.top() * scale;
    return QTransform(scale, 0, 0, scale, x, y);
}

QPointF TraceView::toLetters(QPointF pixel) const { return toPixels().inverted().map(pixel); }

void TraceView::paint(QPainter *painter) {
    if (!m_lesson || width() <= 0 || height() <= 0)
        return;
    painter->setRenderHint(QPainter::Antialiasing);
    painter->setRenderHint(QPainter::TextAntialiasing);
    // Combine with, never replace, the transform Qt already set: on a scaled
    // screen it maps item pixels to the texture's device pixels, and losing
    // it draws everything at 1/scale, squeezed into the top-left corner.
    painter->setTransform(toPixels(), true);

    const bool drawing = m_lesson->drawingMode();
    if (!drawing) {
        // Notebook lines: capital line, the dashed x-height line, the baseline,
        // and the descender line.
        const QRectF bounds = m_lesson->bounds();
        const double left = bounds.left() - 28, right = bounds.right() + 28;
        auto rule = [&](double y, const QPen &pen) {
            painter->setPen(pen);
            painter->drawLine(QPointF(left, y), QPointF(right, y));
        };
        rule(Glyphs::CapLine, cosmeticPen(QColor(255, 255, 255, 30), 1.5));
        rule(Glyphs::MidLine, cosmeticPen(QColor(255, 255, 255, 30), 1.5, {4, 6}));
        rule(Glyphs::BaseLine, cosmeticPen(QColor(255, 255, 255, 70), 2));
        if (bounds.bottom() > Glyphs::DescentLine)
            rule(Glyphs::DescentLine, cosmeticPen(QColor(255, 255, 255, 20), 1.5));
    }

    const auto &strokes = m_lesson->strokes();
    const bool done = m_lesson->completed();
    const int current = m_lesson->currentStroke();
    const int index = m_lesson->progressIndex();

    if (done && drawing) {
        paintColored(painter);
        return;
    }

    // The path to follow, which becomes a road once it's all traced. While
    // tracing, the stroke to follow now is tinted green and the ones still to
    // come are dimmed, so two strokes leaving the same point (the top of an
    // A) never leave a child guessing which way to go.
    painter->setBrush(Qt::NoBrush);
    // The current stroke goes last, so it stays on top where strokes cross.
    QVector<int> order;
    for (int s = 0; s < strokes.size(); ++s)
        if (s != current)
            order << s;
    if (current < strokes.size())
        order << current;
    for (int s : order) {
        const QColor color = done ? Road : s == current ? Current : s > current ? Later : Guide;
        painter->setPen(roundPen(color, 22));
        painter->drawPath(polyline(strokes[s]));
    }
    for (int s : order) {
        painter->setPen(done ? cosmeticPen(QColor(255, 255, 255, 170), 2, {5, 5})
                        : s == current ? cosmeticPen(QColor(255, 255, 255, 110), 2, {1, 4})
                                       : cosmeticPen(QColor(255, 255, 255, 35), 2, {1, 4}));
        painter->drawPath(polyline(strokes[s]));
    }

    if (!done && current < strokes.size()) {
        // Arrows along the stroke to follow now, and only that one.
        const auto &stroke = strokes[current];
        if (Glyphs::length(stroke) >= 8) {
            painter->setPen(roundPen(QColor(255, 255, 255, 170), 2.6));
            for (int i = index + 24; i < stroke.size() - 6; i += 14)
                chevron(painter, stroke[i], heading(stroke, i), 5);
        }
    }

    // What has been traced.
    painter->setPen(roundPen(m_accent, 14));
    const int traced = done ? strokes.size() : current;
    for (int s = 0; s < traced && !done; ++s)
        painter->drawPath(polyline(strokes[s]));
    if (!done && index > 0)
        painter->drawPath(polyline(strokes[current], index));

    if (!done && current < strokes.size()) {
        // Numbered starts for the rest of this letter's strokes, then the
        // green dot where the finger goes next, gently breathing.
        const int letter = m_lesson->strokeLetter(current);
        for (int s = strokes.size() - 1; s > current; --s)
            if (m_lesson->strokeLetter(s) == letter
                && QLineF(strokes[s].first(), strokes[current][index]).length() > 20)
                badge(painter, strokes[s].first(), 9, QColor("#4a4a52"), Qt::white, m_lesson->strokeNumber(s));

        const auto &stroke = strokes[current];
        const QPointF at = stroke[index];
        painter->setPen(Qt::NoPen);
        painter->setBrush(QColor(52, 199, 89, int(60 + 60 * m_pulse)));
        const double halo = 14 + 4 * m_pulse;
        painter->drawEllipse(at, halo, halo);
        badge(painter, at, 12, Go, Qt::black, m_lesson->strokeNumber(current));

        if (Glyphs::length(stroke) >= 8) {
            const int lead = std::min<int>(stroke.size() - 1, index + 12 + int(3 * m_pulse));
            painter->setPen(roundPen(Go, 4.5));
            painter->setBrush(Qt::NoBrush);
            chevron(painter, stroke[lead], heading(stroke, lead), 8);
        }
    }

    // Where the finger has been during this touch, on the path or not.
    if (m_trail.size() > 1 && !done) {
        painter->setPen(roundPen(QColor(255, 255, 255, 110), 5));
        painter->setBrush(Qt::NoBrush);
        painter->drawPolyline(m_trail.constData(), m_trail.size());
    }

    if (m_carVisible)
        paintCar(painter);
}

// A finished drawing: what the child traced fades into the picture's
// colours, with a light outline over them like a colouring book.
void TraceView::paintColored(QPainter *painter) const {
    const Drawing *drawing = m_lesson->currentDrawing();
    const auto &strokes = m_lesson->strokes();
    const double p = m_colorProgress;

    painter->setOpacity(p);
    painter->setPen(Qt::NoPen);
    for (const auto &fill : drawing->fills) {
        QPainterPath path = polyline(Glyphs::outline(fill.path));
        path.closeSubpath();
        painter->setBrush(fill.color);
        painter->drawPath(path);
    }
    painter->setBrush(Qt::NoBrush);
    for (int s = 0; s < strokes.size(); ++s) {
        const QColor line = drawing->lineColors.value(s);
        painter->setPen(roundPen(line.isValid() ? line : QColor("#f4f4f6"), line.isValid() ? 12 : 6));
        painter->drawPath(polyline(strokes[s]));
    }

    painter->setOpacity(1 - p);
    painter->setPen(roundPen(m_accent, 14));
    for (const auto &stroke : strokes)
        painter->drawPath(polyline(stroke));
    painter->setOpacity(1);
}

void TraceView::paintCar(QPainter *painter) const {
    const CarPose pose = m_lesson->carPose(m_carProgress);
    painter->save();
    painter->translate(pose.position);
    painter->rotate(pose.angle);
    // Heading left, flip it so it's never upside down.
    if (std::cos(qDegreesToRadians(pose.angle)) < -0.01)
        painter->scale(1, -1);
    painter->translate(0, -pose.lift);

    // A little red car, drawn facing right with its wheels on the road.
    painter->setPen(QPen(QColor("#1b1b1f"), 1.6));
    painter->setBrush(QColor("#e63946"));
    QPainterPath body;
    body.addRoundedRect(QRectF(-18, -12, 36, 11), 4, 4);
    QPainterPath cabin;
    cabin.moveTo(-10, -12);
    cabin.lineTo(-6, -21);
    cabin.lineTo(7, -21);
    cabin.lineTo(12, -12);
    cabin.closeSubpath();
    painter->drawPath(body.united(cabin));
    painter->setBrush(QColor("#a8dadc"));
    painter->drawPolygon(QPolygonF{{-7.5, -13}, {-5, -19}, {0, -19}, {0, -13}});
    painter->drawPolygon(QPolygonF{{2, -13}, {2, -19}, {6, -19}, {9.5, -13}});
    painter->setBrush(QColor("#ffd166"));
    painter->setPen(Qt::NoPen);
    painter->drawEllipse(QPointF(16, -8), 2, 2);
    painter->setPen(QPen(QColor("#111"), 1.2));
    painter->setBrush(QColor("#222"));
    painter->drawEllipse(QPointF(-10, -1), 5, 5);
    painter->drawEllipse(QPointF(10, -1), 5, 5);
    painter->setBrush(QColor("#bbb"));
    painter->drawEllipse(QPointF(-10, -1), 2, 2);
    painter->drawEllipse(QPointF(10, -1), 2, 2);
    painter->restore();
}

// Mouse, touchpad, and touchscreen all come through these three, in item
// pixels.
void TraceView::pointerPressed(QPointF pixel, const QString &device) {
    forceActiveFocus(Qt::MouseFocusReason);
    const QPointF at = toLetters(pixel);
    m_trail = {at};
    // About a centimetre on a laptop screen, whatever size the letter is.
    if (m_lesson)
        m_lesson->setFingerSize(FingerPixels / toPixels().m11());
    const bool landed = m_lesson && m_lesson->press(at);
    if (lcInput().isDebugEnabled()) {
        const auto &strokes = m_lesson ? m_lesson->strokes() : QVector<QVector<QPointF>>();
        const int current = m_lesson ? m_lesson->currentStroke() : 0;
        qCDebug(lcInput) << "press" << device << "text" << (m_lesson ? m_lesson->text() : QString())
                         << "pixel" << pixel << "letters" << at << "landed" << landed
                         << "green dot" << (current < strokes.size() ? strokes[current].value(m_lesson->progressIndex()) : QPointF())
                         << "item" << QRectF(position(), size()) << "dpr" << (window() ? window()->devicePixelRatio() : 0);
    }
    update();
}

void TraceView::pointerMoved(QPointF pixel) {
    const QPointF at = toLetters(pixel);
    if (!m_trail.isEmpty())
        m_trail << at;
    if (m_lesson)
        m_lesson->move(at);
    update();
}

void TraceView::pointerReleased() {
    qCDebug(lcInput) << "release" << "stroke" << (m_lesson ? m_lesson->currentStroke() : -1)
                     << "index" << (m_lesson ? m_lesson->progressIndex() : -1);
    m_trail.clear();
    if (m_lesson)
        m_lesson->release();
    update();
}

void TraceView::mousePressEvent(QMouseEvent *event) {
    pointerPressed(event->position(), event->device() ? event->device()->name() : QString("mouse"));
    event->accept();
}

void TraceView::mouseMoveEvent(QMouseEvent *event) { pointerMoved(event->position()); }

void TraceView::mouseReleaseEvent(QMouseEvent *) { pointerReleased(); }

// One finger traces; a second resting hand or finger is ignored.
void TraceView::touchEvent(QTouchEvent *event) {
    if (event->points().isEmpty()) {
        event->ignore();
        return;
    }
    const auto &point = event->points().first();
    if (point.state() == QEventPoint::Pressed)
        qCDebug(lcInput) << "touch raw: position" << point.position() << "scene" << point.scenePosition()
                         << "global" << point.globalPosition() << "normalized" << point.normalizedPosition()
                         << "window" << (window() ? QRect(window()->position(), window()->size()) : QRect())
                         << "screen" << (window() && window()->screen() ? window()->screen()->geometry() : QRect());
    switch (point.state()) {
    case QEventPoint::Pressed:
        pointerPressed(point.position(), event->device() ? event->device()->name() : QString("touch"));
        break;
    case QEventPoint::Updated:
        pointerMoved(point.position());
        break;
    case QEventPoint::Released:
        pointerReleased();
        break;
    default:
        break;
    }
    event->accept();
}

void TraceView::touchUngrabEvent() { pointerReleased(); }
