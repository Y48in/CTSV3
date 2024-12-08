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
    quint32 candleDataRequestBatchMax;
    QMap<Timeframe::TimeframeEnum, QSharedPointer<CandleObserver> > m_observers;
    QSet<Timeframe::TimeframeEnum> observersRequiringInitialization;
    void processEntry();
    QSharedPointer<ProfitPlan> activeProfitPlan;
    void createNewProfitPlan(MarketStatus::MarketStatusEnum marketStatus, ReliableDouble profitabilityIndex, bool investOpportunityOpen, QDateTime creationTime);

    Timeframe::TimeframeEnum m_bigTimeframe {Timeframe::Hour4};
    Timeframe::TimeframeEnum m_smallTimeframe {Timeframe::Min5};
    quint32 m_movingMinimumBoxLength {3};

    bool m_hasCandleStickaInPreviousCandle {false};
    double m_nextStopLossPrice {-1};
    bool m_isInPosition {false};
    double m_entryPrice;
    double m_tpPrice;
    double m_stopLossPrice;
    bool m_tpReached {false};
};

#endif // FVGSTRATEGY_H
