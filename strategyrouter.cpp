#include "strategyrouter.h"

StrategyRouter::StrategyRouter(QObject *parent)
    : QObject{parent}
{}

const QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QHash<TradingPair, MarketEvaluation> > > > > > &StrategyRouter::sortedEvaluations() const
{
    return m_sortedEvaluations;
}

void StrategyRouter::onBrokerMarketPairStrategyEvaluationSet(StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, MarketEvaluation evaluation)
{
    Q_UNUSED(strategyType)
    // No routing. For now...
    if(evaluationsPerPair[broker][environment][market].contains(pair))
    {
        const auto &oldEvaluation = evaluationsPerPair[broker][environment][market][pair];
        const auto &oldProfitabilityIndex = oldEvaluation.profitabilityIndex;
        const auto &oldMarketStatus = oldEvaluation.marketStatus;
        m_sortedEvaluations[broker][environment][market][oldMarketStatus][oldProfitabilityIndex].remove(pair);
        if(m_sortedEvaluations[broker][environment][market][oldMarketStatus][oldProfitabilityIndex].isEmpty())
            m_sortedEvaluations[broker][environment][market][oldMarketStatus].remove(oldProfitabilityIndex);

        const auto &newProfitabilityIndex = evaluation.profitabilityIndex;
        const auto &newMarketStatus = evaluation.marketStatus;
        m_sortedEvaluations[broker][environment][market][newMarketStatus][newProfitabilityIndex].insert(pair, evaluation);
        emit brokerMarketPairRoutedEvaluationSet(broker, environment, market, pair, evaluation);
        evaluationsPerPair[broker][environment][market][pair] = evaluation;
    }
    else
    {
        const auto &newProfitabilityIndex = evaluation.profitabilityIndex;
        const auto &newMarketStatus = evaluation.marketStatus;
        m_sortedEvaluations[broker][environment][market][newMarketStatus][newProfitabilityIndex].insert(pair, evaluation);
        evaluationsPerPair[broker][environment][market][pair] = evaluation;
        emit brokerMarketPairRoutedEvaluationSet(broker, environment, market, pair, evaluation);
    }
}
