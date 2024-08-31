#include "marketselector.h"

MarketSelector::MarketSelector(QObject *parent)
    : QObject{parent}
{}

const QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QHash<TradingPair, MarketEvaluation> > > > > > &MarketSelector::sortedEvaluations() const
{
    return categorizedAndSortedEvaluations;
}

void MarketSelector::onBrokerMarketPairEvaluationSet(BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, MarketEvaluation evaluation)
{
    // No filtering. For now...
    if(evaluations[broker][environment][market].contains(pair))
    {
        const auto &oldEvaluation = evaluations[broker][environment][market][pair];
        const auto &oldProfitabilityIndex = oldEvaluation.profitabilityIndex;
        const auto &oldMarketStatus = oldEvaluation.marketStatus;
        categorizedAndSortedEvaluations[broker][environment][market][oldMarketStatus][oldProfitabilityIndex].remove(pair);
        if(categorizedAndSortedEvaluations[broker][environment][market][oldMarketStatus][oldProfitabilityIndex].isEmpty())
            categorizedAndSortedEvaluations[broker][environment][market][oldMarketStatus].remove(oldProfitabilityIndex);

        const auto &newProfitabilityIndex = evaluation.profitabilityIndex;
        const auto &newMarketStatus = evaluation.marketStatus;
        categorizedAndSortedEvaluations[broker][environment][market][newMarketStatus][newProfitabilityIndex].insert(pair, evaluation);
        emit brokerMarketPairFilteredEvaluationSet(broker, environment, market, pair, evaluation);
        evaluations[broker][environment][market][pair] = evaluation;
    }
    else
    {
        const auto &newProfitabilityIndex = evaluation.profitabilityIndex;
        const auto &newMarketStatus = evaluation.marketStatus;
        categorizedAndSortedEvaluations[broker][environment][market][newMarketStatus][newProfitabilityIndex].insert(pair, evaluation);
        evaluations[broker][environment][market][pair] = evaluation;
        emit brokerMarketPairFilteredEvaluationSet(broker, environment, market, pair, evaluation);
    }
}
