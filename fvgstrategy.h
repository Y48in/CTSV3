#ifndef FVGSTRATEGY_H
#define FVGSTRATEGY_H

#include "strategymodulebase.h"
#include "ITradeModule.h"
#include "ICandleModule.h"
#include "candleobserver.h"

class FVGStrategy : public StrategyModuleBase, public ITradeModule, public ICandleModule
{
public:
    explicit FVGStrategy(QObject *parent = nullptr);

    // ICandleHistoryDigest interface
public:
    void candleHistoryDataReceived(CandleID candleID, QMap<QDateTime, CandleData> data);

    // ICandleModule interface
public:
    QSet<Timeframe::TimeframeEnum> requiredCandleSubscriptionTimeframes();
    void onNewCandle(Timeframe::TimeframeEnum timeframe, QSharedPointer<CandleData> newCandleDataReport);
    void setCandleRequestCallback(std::function<void (Timeframe::TimeframeEnum, QDateTime, QDateTime)> func);
    void setCandleDataRequestBatchMax(quint32 maxBatchCount);

    // ITradeModule interface
public:
    void onNewTrade(QSharedPointer<NewTradeReport> newTrade);

private:
    std::function<void (Timeframe::TimeframeEnum, QDateTime, QDateTime)> candleRequestCallback;
};

#endif // FVGSTRATEGY_H
