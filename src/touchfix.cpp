#include "touchfix.h"

#include <QGuiApplication>
#include <QTouchEvent>
#include <QWindow>
#include <qpa/qwindowsysteminterface.h>

TouchFix::TouchFix(QWindow *window) : QObject(window), m_window(window) {
    window->installEventFilter(this);
}

bool TouchFix::needed() {
    return QGuiApplication::platformName().startsWith("wayland")
        && !qEnvironmentVariableIsEmpty("HYPRLAND_INSTANCE_SIGNATURE");
}

double TouchFix::factor() const {
    bool ok = false;
    const double forced = qEnvironmentVariable("TRAZO_TOUCH_SCALE").toDouble(&ok);
    if (ok && forced > 0)
        return forced;
    return needed() ? m_window->devicePixelRatio() : 1.0;
}

bool TouchFix::eventFilter(QObject *watched, QEvent *event) {
    const auto type = event->type();
    if (m_resending || watched != m_window
        || (type != QEvent::TouchBegin && type != QEvent::TouchUpdate && type != QEvent::TouchEnd))
        return false;
    const double scale = factor();
    if (qFuzzyCompare(scale, 1.0))
        return false;

    // Feed the corrected points back in through Qt's own input pipeline, as
    // if the compositor had sent them; Qt Quick only tracks touches that come
    // that way, so a resent QTouchEvent would be ignored.
    auto *touch = static_cast<QTouchEvent *>(event);
    const QPointF origin = m_window->mapToGlobal(QPointF(0, 0));
    QList<QWindowSystemInterface::TouchPoint> points;
    for (const QEventPoint &point : touch->points()) {
        QWindowSystemInterface::TouchPoint tp;
        tp.id = point.id();
        tp.state = point.state();
        tp.pressure = point.pressure();
        tp.area = QRectF(0, 0, 8, 8);
        tp.area.moveCenter(origin + point.scenePosition() * scale);
        points << tp;
    }
    m_resending = true;
    QWindowSystemInterface::handleTouchEvent<QWindowSystemInterface::SynchronousDelivery>(
        m_window, touch->timestamp(), touch->pointingDevice(), points, touch->modifiers());
    m_resending = false;
    return true;
}
