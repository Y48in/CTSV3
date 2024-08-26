#include "strategyplug.h"

StrategyPlug::StrategyPlug(QObject *parent)
    : QObject{parent}
{}

void StrategyPlug::evaluationSet(TradingPair pair, MarketEvaluation evaluation)
{
    if(evaluationsPerPair.contains(pair))
    {
        const auto &oldEvaluation = evaluationsPerPair[pair];
        const auto &oldProfitabilityIndex = oldEvaluation.profitabilityIndex;
        const auto &oldMarketStatus = oldEvaluation.marketStatus;
        m_sortedEvaluations[oldMarketStatus][oldProfitabilityIndex].remove(pair);
        if(m_sortedEvaluations[oldMarketStatus][oldProfitabilityIndex].isEmpty())
            m_sortedEvaluations[oldMarketStatus].remove(oldProfitabilityIndex);

        const auto &newProfitabilityIndex = evaluation.profitabilityIndex;
        const auto &newMarketStatus = evaluation.marketStatus;
        m_sortedEvaluations[newMarketStatus][newProfitabilityIndex].insert(pair, evaluation);
        emit pairEvaluationSet(pair, evaluation);
        evaluationsPerPair[pair] = evaluation;
    }
    else
    {
        const auto &newProfitabilityIndex = evaluation.profitabilityIndex;
        const auto &newMarketStatus = evaluation.marketStatus;
        m_sortedEvaluations[newMarketStatus][newProfitabilityIndex].insert(pair, evaluation);
        evaluationsPerPair[pair] = evaluation;
        emit pairEvaluationSet(pair, evaluation);
    }
}

const QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QHash<TradingPair, MarketEvaluation> > > &StrategyPlug::sortedEvaluations() const
{
    return m_sortedEvaluations;
}
