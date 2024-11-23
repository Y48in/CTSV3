#include <QGuiApplication>
#include <QQmlApplicationEngine>
// #include <QNetworkProxyFactory>

#include "logger.h"
#include "ta_common.h"
#include "strategytester.h"

int main(int argc, char *argv[])
{
    // qputenv("QT_IM_MODULE", QByteArray("qtvirtualkeyboard"));
    // QNetworkProxyFactory::setUseSystemConfiguration(true);

    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.loadFromModule("ctsClient_qml", "Main");

    auto retCode = TA_Initialize();
    if (retCode != TA_SUCCESS) {
        Logger::instance()->recordLog(Logger::LogDetails {"main initialize", Logger::Red, Logger::ProgrammerDebug, QStringLiteral("Failed to initialize TA-lib. return code: %1").arg(retCode)});
        return -1;
    }

    auto result = app.exec();
    TA_Shutdown();
    return result;
}
