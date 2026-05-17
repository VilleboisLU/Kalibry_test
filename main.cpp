#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickStyle>
#include "fileprocessor.h"
#include "filewatcher.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName("XOR File Processor");
    app.setOrganizationName("FileProcessor");

    qmlRegisterType<FileProcessor>("FileProcessor", 1, 0, "FileProcessor");
    qmlRegisterType<FileWatcher>("FileWatcher", 1, 0, "FileWatcher");

    QQmlApplicationEngine engine;

    engine.addImportPath(":/qml/");
    engine.addImportPath(QStringLiteral("qrc:/qml/"));

    const QUrl url(QStringLiteral("qrc:/qml/main.qml"));

    QObject::connect(&engine, &QQmlApplicationEngine::objectCreated,
                     &app, [url](QObject *obj, const QUrl &objUrl) {
        if (!obj && url == objUrl)
            QCoreApplication::exit(-1);
    }, Qt::QueuedConnection);

    engine.load(url);

    return app.exec();
}
