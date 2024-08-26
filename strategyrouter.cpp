#include "strategyrouter.h"

StrategyRouter::StrategyRouter(QObject *parent)
    : QObject{parent}
{}

void StrategyRouter::onNewPairEvaluation(StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, MarketEvaluation newEvaluation)
{
    emit newRoutedPairEvaluation(broker, environment, market, pair, newEvaluation);
}

void StrategyRouter::onPairEvaluationUpdated(StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, MarketEvaluation oldEvaluation, MarketEvaluation newEvaluation)
{
    emit routedPairEvaluationUpdated(broker, environment, market, pair, oldEvaluation, newEvaluation);
}
