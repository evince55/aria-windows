// The Aria desktop app: a Qt Quick window over the core and audio libraries.

#include <QCoreApplication>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickStyle>
#include <QStringList>
#include <QUrl>

int main(int argc, char* argv[]) {
    QGuiApplication app(argc, argv);
    QGuiApplication::setApplicationName(QStringLiteral("Aria"));
    QGuiApplication::setOrganizationName(QStringLiteral("Aria"));

    // "Basic" draws the same on every Windows version and can be restyled
    // freely. The native Windows style ignores custom backgrounds.
    QQuickStyle::setStyle(QStringLiteral("Basic"));

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreationFailed, &app, [] { QCoreApplication::exit(1); },
        Qt::QueuedConnection);

    // The QML module "AriaDesktop" is compiled into the executable under
    // qrc:/qt/qml (see RESOURCE_PREFIX in app/CMakeLists.txt). On Qt 6.5+
    // this pair can become engine.loadFromModule("AriaDesktop", "Main").
    engine.addImportPath(QStringLiteral("qrc:/qt/qml"));

    // `Aria.exe song.flac` plays that file. Windows' "Open with" calls the app
    // this way. arguments() is Unicode-safe on Windows, unlike argv.
    if (const QStringList args = QCoreApplication::arguments(); args.size() > 1) {
        engine.setInitialProperties({{QStringLiteral("initialFile"), QUrl::fromLocalFile(args.at(1))}});
    }
    engine.load(QUrl(QStringLiteral("qrc:/qt/qml/AriaDesktop/Main.qml")));

    return QGuiApplication::exec();
}
