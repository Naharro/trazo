// trazo — teaches children to write letters by tracing them, then a car
// drives the route they traced.

#include <QGuiApplication>
#include <QIcon>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QUrl>
#include <QWindow>

#include "backend.h"
#include "theme.h"
#include "touchfix.h"
#include "traceview.h"
#include "translator.h"

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setApplicationName("trazo");
    app.setApplicationVersion("0.1.0");

    // Matches the window to trazo.desktop, so the compositor (Wayland app_id)
    // and the launcher pick up the installed icon.
    app.setDesktopFileName("trazo");
    app.setWindowIcon(QIcon::fromTheme("trazo"));

    QQuickStyle::setStyle("Material");
    qmlRegisterType<TraceView>("Trazo", 1, 0, "TraceView");

    // Installed before anything is translated, and every qsTr() binding is
    // re-evaluated when the Omarchy language changes.
    Translator translator;
    app.installTranslator(&translator);

    Theme theme;
    Backend backend;
    // `trazo casa` opens straight on a word.
    const QStringList arguments = app.arguments().mid(1);
    backend.setText(arguments.isEmpty() ? QStringLiteral("A") : arguments.join(' '));

    QQmlApplicationEngine engine;
    QObject::connect(&translator, &Translator::changed, &engine, &QQmlEngine::retranslate);
    engine.rootContext()->setContextProperty("translator", &translator);
    engine.rootContext()->setContextProperty("theme", &theme);
    engine.rootContext()->setContextProperty("backend", &backend);
    engine.load(QUrl("qrc:/Main.qml"));
    if (engine.rootObjects().isEmpty())
        return 1;
    if (auto *window = qobject_cast<QWindow *>(engine.rootObjects().first()))
        new TouchFix(window);

    return app.exec();
}
