#include "strategytester.h"

StrategyTester::StrategyTester(QObject *parent)
    : QObject{parent}
{}

void StrategyTester::initializeBrokers()
{
    auto connectBrokerSignals = [=, this](IBroker *broker) {
        const auto brokerType = broker->brokerType();
        QObject::connect(broker, &IBroker::newCandle, this, [=, this](BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID, QSharedPointer<CandleData> newCandleDataReport) {
        });
    };
    brokers[BrokerType::BingX].reset(new BingX);
    brokers[BrokerType::BingX]->getPairInfos(BrokerEnvironment::MainNet, MarketType::Spot);
    connectBrokerSignals(brokers[BrokerType::BingX].get());

}
