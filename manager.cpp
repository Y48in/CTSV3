#include "manager.h"

Manager::Manager(QObject *parent)
    : QObject{parent}
{
    initializeBrokers();
}

void Manager::enableWaveStrategy(BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair)
{
    if(!brokers.contains(broker))
        return;
    auto &brokerSptr = brokers[broker];
    if(activeWaveStrategies[broker][environment][market].contains(pair))
        return;
    QSharedPointer<WaveStrategy> waveStrategySptr {new WaveStrategy};
    activeWaveStrategies[broker][environment][market][pair] = waveStrategySptr;
    tradeSubscriptions[broker][environment][market][pair].insert(waveStrategySptr);
    brokerSptr->subscribeTrades(environment, market, pair);
    waveStrategySptr->setBrokerType(broker);
    waveStrategySptr->setEnvironment(environment);
    waveStrategySptr->setMarketType(market);
    waveStrategySptr->setTradingPair(pair);
}

void Manager::initializeBrokers()
{
    auto connectBrokerSignals = [&](IBroker *broker) {
        const auto brokerType = broker->brokerType();
        QObject::connect(broker, &IBroker::newTrade, this, [=, this](BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, QSharedPointer<NewTradeReport> newTradeReport) {
            const auto &subscribedTradeModules = tradeSubscriptions[brokerType][environment][market][pair];
            for(const auto &tradeModuleWeakPtr : std::as_const(subscribedTradeModules))
            {
                auto tradeModuleSptr = tradeModuleWeakPtr.lock();
                if(!tradeModuleSptr)
                    continue;
                tradeModuleSptr->onNewTrade(newTradeReport);
            }
        });
    };
    bingX.reset(new BingX);
    brokers[BrokerType::BingX] = bingX;
    connectBrokerSignals(bingX.get());
}
