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
    // BrokerAccountCredentials credentials {"JnPW2jkWUZ2YLV4PNSOh7t0gxXtM6tbkcdxOmpJyEej2Cu75L3f84ZhroCPJvJfcM4ShULB2ZAWHIu1dsw", "wz5rhBbhO3u02mpG9FxiGtDlmjXa209NFqUsGeMZHrG123Wf0EiNV5s4HhB48VbHr5t7IOQG2EpBHoeWlxHPTg"};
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
    QSharedPointer<UserAccount> userAccount {new UserAccount};
    userAccount->setCredentials(userAccountCredentials);
    manager->addUserAccount(userAccount);
    manager->addUserStrategySubscription(userAccountCredentials, StrategyType::Wave, BrokerType::BingX, BrokerEnvironment::MainNet, MarketType::Spot, tradingPair);

    BrokerAccountCredentials brokerAccountCredentials {"JnPW2jkWUZ2YLV4PNSOh7t0gxXtM6tbkcdxOmpJyEej2Cu75L3f84ZhroCPJvJfcM4ShULB2ZAWHIu1dsw", "wz5rhBbhO3u02mpG9FxiGtDlmjXa209NFqUsGeMZHrG123Wf0EiNV5s4HhB48VbHr5t7IOQG2EpBHoeWlxHPTg"};
    userAccount->addBrokerAccount(BrokerType::BingX, BrokerEnvironment::MainNet, brokerAccountCredentials);
    userAccount->brokerAccount(BrokerType::BingX, BrokerEnvironment::MainNet, brokerAccountCredentials)->spotMarketManager()->setSwitchThreshold(0.1);

    return app.exec();
}
