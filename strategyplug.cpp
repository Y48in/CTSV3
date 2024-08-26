#include "strategyplug.h"

StrategyPlug::StrategyPlug(QObject *parent)
    : QObject{parent}
{}

void StrategyPlug::evaluationUpdated(TradingPair pair, MarketEvaluation newEvaluation)
{
    if(evaluationsPerPair.contains(pair))
    {
        const auto &oldEvaluation = evaluationsPerPair[pair];
        const auto &oldProfitabilityIndex = oldEvaluation.profitabilityIndex;
        const auto &oldMarketStatus = oldEvaluation.marketStatus;
        m_sortedEvaluations[oldMarketStatus][oldProfitabilityIndex].remove(pair);
        if(m_sortedEvaluations[oldMarketStatus][oldProfitabilityIndex].isEmpty())
            m_sortedEvaluations[oldMarketStatus].remove(oldProfitabilityIndex);

        const auto &newProfitabilityIndex = newEvaluation.profitabilityIndex;
        const auto &newMarketStatus = newEvaluation.marketStatus;
        m_sortedEvaluations[newMarketStatus][newProfitabilityIndex].insert(pair, newEvaluation);
        emit pairEvaluationUpdated(pair, oldEvaluation, newEvaluation);
        evaluationsPerPair[pair] = newEvaluation;
    }
    else
    {
        const auto &newProfitabilityIndex = newEvaluation.profitabilityIndex;
        const auto &newMarketStatus = newEvaluation.marketStatus;
        m_sortedEvaluations[newMarketStatus][newProfitabilityIndex].insert(pair, newEvaluation);
        evaluationsPerPair[pair] = newEvaluation;
        emit newPairEvaluation(pair, newEvaluation);
    }
}

const QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QHash<TradingPair, MarketEvaluation> > > &StrategyPlug::sortedEvaluations() const
{
    return m_sortedEvaluations;
}
