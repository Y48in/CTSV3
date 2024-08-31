#ifndef MARKETSELECTOR_H
#define MARKETSELECTOR_H

#include <QObject>

#include "BrokerType.h"
#include "BrokerEnvironment.h"
#include "MarketType.h"
#include "TradingPair.h"
#include "MarketEvaluation.h"

// filters pairs according to user preferences. can also manually set a evaluation for a pair, etc.
class MarketSelector : public QObject
{
    Q_OBJECT
public:
    explicit MarketSelector(QObject *parent = nullptr);
    inline const QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QHash<TradingPair, MarketEvaluation> > > > > > &sortedEvaluations() const;

    void onBrokerMarketPairEvaluationSet(BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, MarketEvaluation evaluation);

signals:
    void brokerMarketPairFilteredEvaluationSet(BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, MarketEvaluation evaluation);

private:
    // final filtered results
    QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QHash<TradingPair, MarketEvaluation> > > > evaluations;
    QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QHash<TradingPair, MarketEvaluation> > > > > > categorizedAndSortedEvaluations;
};

#endif // MARKETSELECTOR_H
