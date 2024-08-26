#ifndef STRATEGYROUTER_H
#define STRATEGYROUTER_H

#include <QObject>

#include "StrategyType.h"
#include "BrokerType.h"
#include "BrokerEnvironment.h"
#include "MarketType.h"
#include "TradingPair.h"
#include "MarketEvaluation.h"

// can be used to trade one pair using another pair's output (only when source and destination strategies are the same. note that profit index only has meaning if both source and destination strategies are the same)
// can also be used to trade conditionally, using the output from multiple strategies and implementing a complex logic based on different strategies and pairs
// in short, this class abstract away the strategy aspect and provides a simple market evaluation for the target broker-environment-market-pair so that it knows what to do (buy/hold or sell) from this point forward
class StrategyRouter : public QObject
{
    Q_OBJECT
public:
    explicit StrategyRouter(QObject *parent = nullptr);

    void onNewPairEvaluation(StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, MarketEvaluation newEvaluation);
    void onPairEvaluationUpdated(StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, MarketEvaluation oldEvaluation, MarketEvaluation newEvaluation);

signals:
    void newRoutedPairEvaluation(BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, MarketEvaluation newEvaluation);
    void routedPairEvaluationUpdated(BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, MarketEvaluation oldEvaluation, MarketEvaluation newEvaluation);
};

#endif // STRATEGYROUTER_H
