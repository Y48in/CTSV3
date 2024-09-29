#include "marketselector.h"

MarketSelector::MarketSelector(QObject *parent)
    : QObject{parent}
{}

const QHash<StrategyType::StrategyTypeEnum, QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QHash<TradingPair, QSharedPointer<ProfitPlan> > > > > > > > &MarketSelector::sortedProfitPlans() const
{
    return categorizedAndSortedProfitPlans;
}

void MarketSelector::onBrokerMarketPairProfitPlanSet(StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, QSharedPointer<ProfitPlan> profitPlan)
{
    // No filtering. For now...
    if(profitPlans[strategyType][broker][environment][market].contains(pair))
    {
        const auto &oldProfitPlan = profitPlans[strategyType][broker][environment][market][pair];
        const auto &oldProfitabilityIndex = oldProfitPlan->profitabilityIndex();
        const auto &oldMarketStatus = oldProfitPlan->marketStatus();
        categorizedAndSortedProfitPlans[strategyType][broker][environment][market][oldMarketStatus][oldProfitabilityIndex].remove(pair);
        if(categorizedAndSortedProfitPlans[strategyType][broker][environment][market][oldMarketStatus][oldProfitabilityIndex].isEmpty())
            categorizedAndSortedProfitPlans[strategyType][broker][environment][market][oldMarketStatus].remove(oldProfitabilityIndex);

        const auto &newProfitabilityIndex = profitPlan->profitabilityIndex();
        const auto &newMarketStatus = profitPlan->marketStatus();
        categorizedAndSortedProfitPlans[strategyType][broker][environment][market][newMarketStatus][newProfitabilityIndex].insert(pair, profitPlan);
        emit brokerMarketPairFilteredProfitPlanSet(strategyType, broker, environment, market, pair, profitPlan);
        profitPlans[strategyType][broker][environment][market][pair] = profitPlan;
    }
    else
    {
        const auto &newProfitabilityIndex = profitPlan->profitabilityIndex();
        const auto &newMarketStatus = profitPlan->marketStatus();
        categorizedAndSortedProfitPlans[strategyType][broker][environment][market][newMarketStatus][newProfitabilityIndex].insert(pair, profitPlan);
        profitPlans[strategyType][broker][environment][market][pair] = profitPlan;
        emit brokerMarketPairFilteredProfitPlanSet(strategyType, broker, environment, market, pair, profitPlan);
    }
}
