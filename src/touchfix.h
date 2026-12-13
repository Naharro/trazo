#pragma once

#include <QObject>

class QWindow;

// On this Omarchy/Hyprland setup, touches reach Qt windows at their real
// position divided by the window's scale (2/3 of the way from the corner at
// 150%, half at 200%), while the touchscreen works in other toolkits. This
// filter scales touch points back up before Qt Quick delivers them, so
// buttons and tracing both land under the finger.
//
// TRAZO_TOUCH_SCALE overrides the factor; set it to 1 to turn this off.
class TouchFix : public QObject {
    Q_OBJECT

public:
    explicit TouchFix(QWindow *window);

    double factor() const;
    static bool needed();

protected:
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    QWindow *m_window;
    bool m_resending = false;
};
