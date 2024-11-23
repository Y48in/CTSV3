#ifndef STRATEGYPROFILER_H
#define STRATEGYPROFILER_H

#include <QObject>
#include <QScopedPointer>
#include <QSharedPointer>

#include "StrategyType.h"
#include "BrokerType.h"
#include "BrokerEnvironment.h"
#include "MarketType.h"
#include "TradingPair.h"
#include "profitplan.h"
#include "planexecutiondetails.h"

class StrategyProfiler : public QObject
{
    Q_OBJECT
    StrategyProfiler();
public:
    ~StrategyProfiler() {}
    static StrategyProfiler* instance()
    {
        // for multi-thread
        // static QMutex mutex;
        // QMutexLocker locker(&mutex);

        static QScopedPointer<StrategyProfiler> instance {new StrategyProfiler};
        return instance.get();
    }

    void onNewProfitPlan(StrategyType::StrategyTypeEnum strategy, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, QSharedPointer<ProfitPlan> profitPlan);
    void printResults(StrategyType::StrategyTypeEnum strategy);

signals:

private:
    Q_DISABLE_COPY(StrategyProfiler)
    QHash<StrategyType::StrategyTypeEnum, QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QHash<TradingPair, QMap<QDateTime, QSharedPointer<PlanExecutionDetails> > > > > > > recordedPlans;
};

#endif // STRATEGYPROFILER_H
