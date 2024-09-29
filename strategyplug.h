#ifndef STRATEGYPLUG_H
#define STRATEGYPLUG_H

#include <QObject>
#include <QMap>
#include <QHash>
#include <QSharedPointer>

#include "TradingPair.h"
#include "profitplan.h"

// class used to hold raw history of each strategy's output
class StrategyPlug : public QObject
{
    Q_OBJECT
public:
    explicit StrategyPlug(QObject *parent = nullptr);
    inline const QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QHash<TradingPair, QSharedPointer<ProfitPlan> > > > &sortedProfitPlans() const;

signals:
    void pairProfitPlanSet(TradingPair pair, QSharedPointer<ProfitPlan> profitPlan);

public slots:
    void profitPlanSet(TradingPair pair, QSharedPointer<ProfitPlan> profitPlan);

private:
    QHash<TradingPair, QSharedPointer<ProfitPlan> > profitPlans;
    QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QHash<TradingPair, QSharedPointer<ProfitPlan> > > > categorizedAndSortedProfitPlans;
};

#endif // STRATEGYPLUG_H
