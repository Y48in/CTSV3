#ifndef STRATEGYROUTER_H
#define STRATEGYROUTER_H

#include <QObject>

#include "StrategyType.h"
#include "BrokerType.h"
#include "BrokerEnvironment.h"
#include "MarketType.h"
#include "TradingPair.h"
#include "profitplan.h"

// can be used to trade one pair using another pair's output (only when source and destination strategies are the same. note that profit index only has meaning if both source and destination strategies are the same)
// can also be used to trade conditionally, using the output from multiple strategies and implementing a complex logic based on different strategies and pairs
// in short, this class abstract away the strategy aspect and provides a simple market evaluation for the target broker-environment-market-pair so that it knows what to do (buy/hold or sell) from this point forward
class StrategyRouter : public QObject
{
    Q_OBJECT
public:
    explicit StrategyRouter(QObject *parent = nullptr);
    inline const QHash<StrategyType::StrategyTypeEnum, QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QHash<TradingPair, QSharedPointer<ProfitPlan> > > > > > > > &sortedProfitPlans() const;

    void onBrokerMarketPairStrategyProfitPlanSet(StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, QSharedPointer<ProfitPlan> profitPlan);
    void setStrategyInitializationStatus(StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, bool strategyInitialized);
    void setStrategySubscriptionStatus(StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, bool subscribed);

signals:
    void brokerMarketPairRoutedProfitPlanSet(StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, QSharedPointer<ProfitPlan> profitPlan);
    void strategyInitializationStatusChanged(StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, bool strategyInitialized);
    void strategySubscriptionStatusChanged(StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, bool subscribed);

private:
    // final routed results
    QHash<StrategyType::StrategyTypeEnum, QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QSet<TradingPair> > > > > initializedStrategies;
    QHash<StrategyType::StrategyTypeEnum, QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QSet<TradingPair> > > > > subscribedStrategies;
    QHash<StrategyType::StrategyTypeEnum, QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QHash<TradingPair, QSharedPointer<ProfitPlan> > > > > > profitPlans;
    QHash<StrategyType::StrategyTypeEnum, QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QHash<TradingPair, QSharedPointer<ProfitPlan> > > > > > > > categorizedAndSortedProfitPlans;
};

#endif // STRATEGYROUTER_H
