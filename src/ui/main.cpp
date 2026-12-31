#include "buildconfig.h"
#include "ui/appcontroller.h"

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include <QStandardPaths>

#ifdef DRAIVER_HAS_WEBVIEW
#include <QtWebView>
#endif

int main(int argc, char *argv[])
{
#ifdef DRAIVER_HAS_WEBVIEW
    QtWebView::initialize(); // must precede the application object
#endif
    QGuiApplication app(argc, argv);
    QCoreApplication::setOrganizationName(QStringLiteral("Draiver"));
    QCoreApplication::setApplicationName(QStringLiteral("Draiver"));
    QCoreApplication::setApplicationVersion(QStringLiteral(DRAIVER_VERSION_STRING));
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    draiver::AppSettings settings({}, QStringLiteral(DRAIVER_BUILTIN_API_KEY));
    draiver::LibraryStore store(
        QStandardPaths::writableLocation(QStandardPaths::AppDataLocation) + "/library.json");
    draiver::AppController controller(&settings, &store, draiver::createPlatformBridge());

    QQmlApplicationEngine engine;
    controller.setEngine(&engine);
    engine.rootContext()->setContextProperty(QStringLiteral("App"), &controller);
    QObject::connect(&engine, &QQmlApplicationEngine::objectCreationFailed, &app,
                     [] { QCoreApplication::exit(1); }, Qt::QueuedConnection);
    engine.loadFromModule("Draiver", "Main");

    // Used by CI to verify that the QML scene loads.
    if (app.arguments().contains(QStringLiteral("--smoke-test"))) {
        if (engine.rootObjects().isEmpty())
            return 1;
        QMetaObject::invokeMethod(&app, &QCoreApplication::quit, Qt::QueuedConnection);
    }
    return app.exec();
}
