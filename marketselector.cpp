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
        auto &oldConnectionHandles = profitPlans[strategyType][broker][environment][market][pair].connectionHandles;
        for(const auto &connectionHandle : std::as_const(oldConnectionHandles))
        {
            QObject::disconnect(connectionHandle);
        }
        oldConnectionHandles.clear();
        const auto &oldProfitPlan = profitPlans[strategyType][broker][environment][market][pair].profitPlan;
        const auto &oldProfitabilityIndex = oldProfitPlan->profitabilityIndex();
        const auto &oldMarketStatus = oldProfitPlan->marketStatus();
        categorizedAndSortedProfitPlans[strategyType][broker][environment][market][oldMarketStatus][oldProfitabilityIndex].remove(pair);
        if(categorizedAndSortedProfitPlans[strategyType][broker][environment][market][oldMarketStatus][oldProfitabilityIndex].isEmpty())
            categorizedAndSortedProfitPlans[strategyType][broker][environment][market][oldMarketStatus].remove(oldProfitabilityIndex);

        const auto &newProfitabilityIndex = profitPlan->profitabilityIndex();
        const auto &newMarketStatus = profitPlan->marketStatus();
        categorizedAndSortedProfitPlans[strategyType][broker][environment][market][newMarketStatus][newProfitabilityIndex].insert(pair, profitPlan);
        emit brokerMarketPairFilteredProfitPlanSet(strategyType, broker, environment, market, pair, profitPlan);
        profitPlans[strategyType][broker][environment][market][pair].profitPlan = profitPlan;
        auto connectionHandle = QObject::connect(profitPlan.get(), &ProfitPlan::planFinished, this, [=, this]() {
            const auto &profitPlan = profitPlans[strategyType][broker][environment][market][pair].profitPlan;
            categorizedAndSortedProfitPlans[strategyType][broker][environment][market][newMarketStatus][newProfitabilityIndex].remove(pair);
            if(categorizedAndSortedProfitPlans[strategyType][broker][environment][market][newMarketStatus][newProfitabilityIndex].isEmpty())
                categorizedAndSortedProfitPlans[strategyType][broker][environment][market][newMarketStatus].remove(newProfitabilityIndex);
            profitPlans[strategyType][broker][environment][market].remove(pair);
        });
        profitPlans[strategyType][broker][environment][market][pair].connectionHandles.append(connectionHandle);
    }
    else
    {
        const auto &newProfitabilityIndex = profitPlan->profitabilityIndex();
        const auto &newMarketStatus = profitPlan->marketStatus();
        categorizedAndSortedProfitPlans[strategyType][broker][environment][market][newMarketStatus][newProfitabilityIndex].insert(pair, profitPlan);
        profitPlans[strategyType][broker][environment][market][pair].profitPlan = profitPlan;
        auto connectionHandle = QObject::connect(profitPlan.get(), &ProfitPlan::planFinished, this, [=, this]() {
            const auto &profitPlan = profitPlans[strategyType][broker][environment][market][pair].profitPlan;
            categorizedAndSortedProfitPlans[strategyType][broker][environment][market][newMarketStatus][newProfitabilityIndex].remove(pair);
            if(categorizedAndSortedProfitPlans[strategyType][broker][environment][market][newMarketStatus][newProfitabilityIndex].isEmpty())
                categorizedAndSortedProfitPlans[strategyType][broker][environment][market][newMarketStatus].remove(newProfitabilityIndex);
            profitPlans[strategyType][broker][environment][market].remove(pair);
        });
        profitPlans[strategyType][broker][environment][market][pair].connectionHandles.append(connectionHandle);
        emit brokerMarketPairFilteredProfitPlanSet(strategyType, broker, environment, market, pair, profitPlan);
    }
}

void MarketSelector::setStrategyInitializationStatus(StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, bool strategyInitialized)
{
    // No filtering. For now...
    if(strategyInitialized)
        m_initializedStrategies[strategyType][broker][environment][market].insert(pair);
    else
        m_initializedStrategies[strategyType][broker][environment][market].remove(pair);
    emit strategyInitializationStatusChanged(strategyType, broker, environment, market, pair, strategyInitialized);
}

void MarketSelector::setStrategySubscriptionStatus(StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, bool subscribed)
{
    // No filtering. For now...
    if(subscribed)
        m_subscribedStrategies[strategyType][broker][environment][market].insert(pair);
    else
        m_subscribedStrategies[strategyType][broker][environment][market].remove(pair);
    emit strategySubscriptionStatusChanged(strategyType, broker, environment, market, pair, subscribed);
}

const QHash<StrategyType::StrategyTypeEnum, QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QSet<TradingPair> > > > > &MarketSelector::initializedStrategies() const
{
    return m_initializedStrategies;
}

const QHash<StrategyType::StrategyTypeEnum, QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QSet<TradingPair> > > > > &MarketSelector::subscribedStrategies() const
{
    return m_subscribedStrategies;
}
