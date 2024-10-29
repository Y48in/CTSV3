#include "strategyrouter.h"

StrategyRouter::StrategyRouter(QObject *parent)
    : QObject{parent}
{}

const QHash<StrategyType::StrategyTypeEnum, QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QHash<TradingPair, QSharedPointer<ProfitPlan> > > > > > > > &StrategyRouter::sortedProfitPlans() const
{
    return categorizedAndSortedProfitPlans;
}

void StrategyRouter::onBrokerMarketPairStrategyProfitPlanSet(StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, QSharedPointer<ProfitPlan> profitPlan)
{
    Q_UNUSED(strategyType)
    // No routing. For now...
    if(profitPlans[strategyType][broker][environment][market].contains(pair))
    {
        // const auto &oldProfitPlan = profitPlans[strategyType][broker][environment][market][pair];
        // const auto &oldProfitabilityIndex = oldProfitPlan->profitabilityIndex();
        // const auto &oldMarketStatus = oldProfitPlan->marketStatus();
        // categorizedAndSortedProfitPlans[strategyType][broker][environment][market][oldMarketStatus][oldProfitabilityIndex].remove(pair);
        // if(categorizedAndSortedProfitPlans[strategyType][broker][environment][market][oldMarketStatus][oldProfitabilityIndex].isEmpty())
        //     categorizedAndSortedProfitPlans[strategyType][broker][environment][market][oldMarketStatus].remove(oldProfitabilityIndex);

        // const auto &newProfitabilityIndex = profitPlan->profitabilityIndex();
        // const auto &newMarketStatus = profitPlan->marketStatus();
        // categorizedAndSortedProfitPlans[strategyType][broker][environment][market][newMarketStatus][newProfitabilityIndex].insert(pair, profitPlan);
        // emit brokerMarketPairRoutedProfitPlanSet(strategyType, broker, environment, market, pair, profitPlan);
        // profitPlans[strategyType][broker][environment][market][pair] = profitPlan;
        return;
    }
    else
    {
        const auto &newProfitabilityIndex = profitPlan->profitabilityIndex();
        const auto &newMarketStatus = profitPlan->marketStatus();
        categorizedAndSortedProfitPlans[strategyType][broker][environment][market][newMarketStatus][newProfitabilityIndex].insert(pair, profitPlan);
        profitPlans[strategyType][broker][environment][market][pair] = profitPlan;
        QObject::connect(profitPlan.get(), &ProfitPlan::planFinished, this, [=, this]() {
            const auto &profitPlan = profitPlans[strategyType][broker][environment][market][pair];
            categorizedAndSortedProfitPlans[strategyType][broker][environment][market][newMarketStatus][newProfitabilityIndex].remove(pair);
            if(categorizedAndSortedProfitPlans[strategyType][broker][environment][market][newMarketStatus][newProfitabilityIndex].isEmpty())
                categorizedAndSortedProfitPlans[strategyType][broker][environment][market][newMarketStatus].remove(newProfitabilityIndex);
            profitPlans[strategyType][broker][environment][market].remove(pair);
        });
        emit brokerMarketPairRoutedProfitPlanSet(strategyType, broker, environment, market, pair, profitPlan);
    }
}

void StrategyRouter::setStrategyInitializationStatus(StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, bool strategyInitialized)
{
    // No routing. For now...
    if(strategyInitialized)
        initializedStrategies[strategyType][broker][environment][market].insert(pair);
    else
        initializedStrategies[strategyType][broker][environment][market].remove(pair);
    emit strategyInitializationStatusChanged(strategyType, broker, environment, market, pair, strategyInitialized);
}

void StrategyRouter::setStrategySubscriptionStatus(StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, bool subscribed)
{
    // No routing. For now...
    if(subscribed)
        subscribedStrategies[strategyType][broker][environment][market].insert(pair);
    else
        subscribedStrategies[strategyType][broker][environment][market].remove(pair);
    emit strategySubscriptionStatusChanged(strategyType, broker, environment, market, pair, subscribed);
}
