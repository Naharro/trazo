#pragma once

#include <QColor>
#include <QPointer>
#include <QQuickPaintedItem>
#include <QTransform>

#include "backend.h"

// Draws the lesson on notebook lines: the path to follow with numbered starts
// and arrows, what the child has traced in the accent, and once every stroke
// is done, the route as a road with the car driving along it. Pointer input
// goes to the backend in letter units.
class TraceView : public QQuickPaintedItem {
    Q_OBJECT
    Q_PROPERTY(Backend *lesson READ lesson WRITE setLesson NOTIFY lessonChanged)
    Q_PROPERTY(QColor accent READ accent WRITE setAccent NOTIFY accentChanged)
    Q_PROPERTY(double carProgress READ carProgress WRITE setCarProgress NOTIFY carChanged)
    Q_PROPERTY(bool carVisible READ carVisible WRITE setCarVisible NOTIFY carChanged)
    Q_PROPERTY(double pulse READ pulse WRITE setPulse NOTIFY pulseChanged)

public:
    explicit TraceView(QQuickItem *parent = nullptr);

    Backend *lesson() const { return m_lesson; }
    void setLesson(Backend *lesson);
    QColor accent() const { return m_accent; }
    void setAccent(const QColor &accent);
    double carProgress() const { return m_carProgress; }
    void setCarProgress(double progress);
    bool carVisible() const { return m_carVisible; }
    void setCarVisible(bool visible);
    double pulse() const { return m_pulse; }
    void setPulse(double pulse);

    void paint(QPainter *painter) override;

signals:
    void lessonChanged();
    void accentChanged();
    void carChanged();
    void pulseChanged();

protected:
    void mousePressEvent(QMouseEvent *event) override;
    void mouseMoveEvent(QMouseEvent *event) override;
    void mouseReleaseEvent(QMouseEvent *event) override;
    void touchEvent(QTouchEvent *event) override;
    void touchUngrabEvent() override;

private:
    QTransform toPixels() const;
    QPointF toLetters(QPointF pixel) const;
    void paintCar(QPainter *painter) const;
    void pointerPressed(QPointF pixel, const QString &device);
    void pointerMoved(QPointF pixel);
    void pointerReleased();

    QPointer<Backend> m_lesson;
    QColor m_accent = QColor("#FFD60A");
    double m_carProgress = 0;
    bool m_carVisible = false;
    double m_pulse = 0;
    QVector<QPointF> m_trail;
};
