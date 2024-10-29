#include "strategyplug.h"

StrategyPlug::StrategyPlug(QObject *parent)
    : QObject{parent}
{}

const QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QHash<TradingPair, QSharedPointer<ProfitPlan> > > > &StrategyPlug::sortedProfitPlans() const
{
    return categorizedAndSortedProfitPlans;
}

void StrategyPlug::profitPlanSet(TradingPair pair, QSharedPointer<ProfitPlan> profitPlan)
{
    if(profitPlans.contains(pair))
    {
        // const auto &oldProfitPlan = profitPlans[pair];
        // const auto &oldProfitabilityIndex = oldProfitPlan->profitabilityIndex();
        // const auto &oldMarketStatus = oldProfitPlan->marketStatus();
        // categorizedAndSortedProfitPlans[oldMarketStatus][oldProfitabilityIndex].remove(pair);
        // if(categorizedAndSortedProfitPlans[oldMarketStatus][oldProfitabilityIndex].isEmpty())
        //     categorizedAndSortedProfitPlans[oldMarketStatus].remove(oldProfitabilityIndex);

        // const auto &newProfitabilityIndex = profitPlan->profitabilityIndex();
        // const auto &newMarketStatus = profitPlan->marketStatus();
        // categorizedAndSortedProfitPlans[newMarketStatus][newProfitabilityIndex].insert(pair, profitPlan);
        // emit pairProfitPlanSet(pair, profitPlan);
        // profitPlans[pair] = profitPlan;
        return;
    }
    else
    {
        const auto &newProfitabilityIndex = profitPlan->profitabilityIndex();
        const auto &newMarketStatus = profitPlan->marketStatus();
        categorizedAndSortedProfitPlans[newMarketStatus][newProfitabilityIndex].insert(pair, profitPlan);
        profitPlans[pair] = profitPlan;
        QObject::connect(profitPlan.get(), &ProfitPlan::planFinished, this, [=, this]() {
            const auto &profitPlan = profitPlans[pair];
            categorizedAndSortedProfitPlans[newMarketStatus][newProfitabilityIndex].remove(pair);
            if(categorizedAndSortedProfitPlans[newMarketStatus][newProfitabilityIndex].isEmpty())
                categorizedAndSortedProfitPlans[newMarketStatus].remove(newProfitabilityIndex);
            profitPlans.remove(pair);
        });
        emit pairProfitPlanSet(pair, profitPlan);
    }
}
