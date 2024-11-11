#ifndef PIVOTSTRATEGY_H
#define PIVOTSTRATEGY_H

#include <QTimer>

#include "strategymodulebase.h"
#include "ITradeModule.h"
#include "ICandleModule.h"
#include "pivotobserver.h"
#include "candleholder.h"

class PivotStrategy : public StrategyModuleBase, public ITradeModule, public ICandleModule, public ICandleHistoryDigest
{
    Q_OBJECT
public:
    PivotStrategy(QObject *parent = nullptr);

    void candleHistoryDataReceived(CandleID candleID, QMap<QDateTime, CandleData> data);
    QSet<Timeframe::TimeframeEnum> requiredCandleSubscriptionTimeframes();
    void onNewCandle(Timeframe::TimeframeEnum timeframe, QSharedPointer<CandleData> newCandleDataReport);
    void onNewTrade(QSharedPointer<NewTradeReport> newTrade);

private slots:
    void processEntry();

private:
    void checkAndFillRequiredCandles();
    struct ObserverPack {
        ObserverPack(Timeframe::TimeframeEnum timeframe)
            : observer{timeframe}
        {}
        PivotObserver observer;
    };
    QMap<Timeframe::TimeframeEnum, QSharedPointer<ObserverPack> > m_observerPacks;
    QSharedPointer<ProfitPlan> activeProfitPlan;
    void createNewProfitPlan(MarketStatus::MarketStatusEnum marketStatus, ReliableDouble profitabilityIndex, bool investOpportunityOpen);
    double m_allTimeHigh {0};
    double m_thisPlanHigh {0};
    bool m_hasBoughtAsset {false};
    double m_entryPrice;
    double m_stopLossThresholdFromBuyPoint {0.075};
    double m_HardStopLossThresholdFromBuyPoint {0.012};
    double m_closeToLevelThreshold {0.0025};
    double m_minLevelDistanceToATH {0.01};
    CandleHolder smallTimeframeCandleHolder {Timeframe::Min5};
    double m_lastPrice {0};
};

#endif // PIVOTSTRATEGY_H
