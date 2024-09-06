#include "strategyplug.h"

StrategyPlug::StrategyPlug(QObject *parent)
    : QObject{parent}
{}

void StrategyPlug::setPriceModule(QSharedPointer<WeightedAveragePriceTracker> newPriceModuleSptr)
{
    priceModuleSptr = newPriceModuleSptr;
}

void StrategyPlug::evaluationSet(TradingPair pair, MarketEvaluation evaluation)
{
    if(evaluations.contains(pair))
    {
        const auto &oldEvaluation = evaluations[pair];
        const auto &oldProfitabilityIndex = oldEvaluation.profitabilityIndex;
        const auto &oldMarketStatus = oldEvaluation.marketStatus;
        categorizedAndSortedEvaluations[oldMarketStatus][oldProfitabilityIndex].remove(pair);
        if(categorizedAndSortedEvaluations[oldMarketStatus][oldProfitabilityIndex].isEmpty())
            categorizedAndSortedEvaluations[oldMarketStatus].remove(oldProfitabilityIndex);

        const auto &newProfitabilityIndex = evaluation.profitabilityIndex;
        const auto &newMarketStatus = evaluation.marketStatus;
        categorizedAndSortedEvaluations[newMarketStatus][newProfitabilityIndex].insert(pair, evaluation);
        emit pairEvaluationSet(pair, evaluation);
        evaluations[pair] = evaluation;
    }
    else
    {
        const auto &newProfitabilityIndex = evaluation.profitabilityIndex;
        const auto &newMarketStatus = evaluation.marketStatus;
        categorizedAndSortedEvaluations[newMarketStatus][newProfitabilityIndex].insert(pair, evaluation);
        evaluations[pair] = evaluation;
        emit pairEvaluationSet(pair, evaluation);
    }
}

const QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QHash<TradingPair, MarketEvaluation> > > &StrategyPlug::sortedEvaluations() const
{
    return categorizedAndSortedEvaluations;
}
