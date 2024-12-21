#include <QGuiApplication>
#include <QQmlApplicationEngine>
// #include <QNetworkProxyFactory>

#include "logger.h"
#include "ta_common.h"
#include "strategytester.h"
#include "coinex.h"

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

    auto coinex = CoinEx::instance().get();
    // coinex->subscribeCandles(BrokerEnvironment::MainNet, MarketType::Spot, CandleID {TradingPair {Currency {"BTC"}, Currency {"USDT"}}, Timeframe::Min1});
    // QObject::connect(coinex, &IBroker::newCandle, coinex, [&](BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID, QSharedPointer<CandleData> newCandleDataReport) {
    //     qDebug() << QStringLiteral("new candle received from env %1 market %2 pair %3 timeframe %4").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market), candleID.tradingPair.toString(), Timeframe::getStringRepresentation(candleID.timeframe));
    //     qDebug() << QStringLiteral("open time %1 O %2 H %3 L %4 C %5").arg(newCandleDataReport->candleOpenTime.toString()).arg(newCandleDataReport->openPrice).arg(newCandleDataReport->highestPrice).arg(newCandleDataReport->lowestPrice).arg(newCandleDataReport->closePrice);
    // });
    // coinex->subscribeTrades(BrokerEnvironment::MainNet, MarketType::Spot, TradingPair {Currency {"BTC"}, Currency {"USDT"}});
    // QObject::connect(coinex, &IBroker::newTrade, coinex, [&](BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, QSharedPointer<NewTradeReport> newTradeReport) {
    //     qDebug() << QStringLiteral("new trade received from env %1 market %2 pair %3").arg(BrokerEnvironment::getStringRepresentation(environment), MarketType::getStringRepresentation(market), pair.toString());
    //     qDebug() << QStringLiteral("time %1 price %2 volume %3 side %4").arg(newTradeReport->time.toString()).arg(newTradeReport->price).arg(newTradeReport->volume).arg(OrderSide::getStringRepresentation(newTradeReport->takerSide));
    // });
    // coinex->openPrivateStream(BrokerEnvironment::MainNet, BrokerAccountCredentials {"E35F304DB2514B0AB8BBD64AC2215F6F", "5050B849564B8F96A027776C345EE4571F4D7FDEAF5AB902"}, MarketType::Spot);
    // coinex->fetchAllBalances(BrokerEnvironment::MainNet, BrokerAccountCredentials {"E35F304DB2514B0AB8BBD64AC2215F6F", "5050B849564B8F96A027776C345EE4571F4D7FDEAF5AB902"}, MarketType::Spot);
    // coinex->getPairInfos(BrokerEnvironment::MainNet, MarketType::Spot);

    auto result = app.exec();
    TA_Shutdown();
    return result;
}
