#include <QGuiApplication>
#include <QQmlApplicationEngine>
// #include <QNetworkProxyFactory>

#include "logger.h"
#include "bingx.h"
#include "manager.h"

int main(int argc, char *argv[])
{
    qputenv("QT_IM_MODULE", QByteArray("qtvirtualkeyboard"));
    // QNetworkProxyFactory::setUseSystemConfiguration(true);

    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    QObject::connect(
        &engine,
        &QQmlApplicationEngine::objectCreationFailed,
        &app,
        []() { QCoreApplication::exit(-1); },
        Qt::QueuedConnection);
    engine.loadFromModule("appCTS", "Main");

    Logger::initialize();

    // BingX bingx;
    // BrokerAccountCredentials credentials {"lgZa2Od8l6KVzR6V50QYhdo54CFUUy1tGGDQWgC0i0WnUt0QRM3SnRYDhOUyHgGBQ5eFHKcxFOzjuNc94SQ", "5wM5XKrDqQYEa3zKqIdtoYMTNDXUEt03hTExFgcuIoqUPCyhLsB3KEA1YTh4RYNi3fKmXW8Y7WQRod3I5OXGVA"};
    // QTimer::singleShot(0, &bingx, [&]() {
    //     bingx.openPrivateStream(BrokerEnvironment::MainNet, credentials, MarketType::Spot);
    // });
    // QTimer::singleShot(10000, &bingx, [&]() {
    //     bingx.extendPrivateStreamListenKey(BrokerEnvironment::MainNet, credentials, MarketType::Spot);
    // });
    // QTimer::singleShot(0, &bingx, [&]() {
    //     TradingPair pair {Currency {CurrencyName::BTC}, Currency {CurrencyName::USDT}};
    //     bingx.subscribeTrades(BrokerEnvironment::MainNet, MarketType::Spot, pair);
    //     bingx.subscribeCandles(BrokerEnvironment::MainNet, MarketType::Spot, CandleID {pair, TimeFrame::Min1});
    // });


    QSharedPointer<Manager> manager {new Manager};
    TradingPair tradingPair {Currency {CurrencyName::BTC}, Currency {CurrencyName::USDT}};
    manager->enableStrategy(StrategyType::Wave, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, tradingPair);

    UserAccountCredentials userAccountCredentials {"1", "BingX MainNet test account"};
    QSharedPointer<UserAccount> userAccount;
    userAccount->setCredentials(userAccountCredentials);
    manager->addUserAccount(userAccount);
    manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Wave, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, tradingPair);

    BrokerAccountCredentials brokerAccountCredentials {"lgZa2Od8l6KVzR6V50QYhdo54CFUUy1tGGDQWgC0i0WnUt0QRM3SnRYDhOUyHgGBQ5eFHKcxFOzjuNc94SQ", "5wM5XKrDqQYEa3zKqIdtoYMTNDXUEt03hTExFgcuIoqUPCyhLsB3KEA1YTh4RYNi3fKmXW8Y7WQRod3I5OXGVA"};
    userAccount->addBrokerAccount(BrokerType::BingX, BrokerEnvironment::MainNet, brokerAccountCredentials);
    userAccount->brokerAccount(BrokerType::BingX, BrokerEnvironment::MainNet, brokerAccountCredentials)->setSwitchThreshold(0.2);

    return app.exec();
}
