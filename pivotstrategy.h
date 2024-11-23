#ifndef PIVOTSTRATEGY_H
#define PIVOTSTRATEGY_H

#include <QTimer>

#include "strategymodulebase.h"
#include "ITradeModule.h"
#include "ICandleModule.h"
#include "pivotobserver.h"
#include "candleholder.h"

class PivotStrategy : public StrategyModuleBase, public ITradeModule, public ICandleModule
{
    Q_OBJECT
public:
    PivotStrategy(QObject *parent = nullptr);

    void candleHistoryDataReceived(CandleID candleID, QMap<QDateTime, CandleData> data);
    QSet<Timeframe::TimeframeEnum> requiredCandleSubscriptionTimeframes();
    void onNewCandle(Timeframe::TimeframeEnum timeframe, QSharedPointer<CandleData> newCandleDataReport);
    void setCandleRequestCallback(std::function<void(Timeframe::TimeframeEnum,QDateTime,QDateTime)> func);
    void setCandleDataRequestBatchMax(quint32 maxBatchCount);
    void onNewTrade(QSharedPointer<NewTradeReport> newTrade);

private slots:
    void processEntry();

private:
    void checkAndFillRequiredCandles();
    struct ObserverPack {
        ObserverPack(QHash<quint32, PivotObserverSliderConfig> sliderWindowConfigs, Timeframe::TimeframeEnum timeframe, QSharedPointer<QDateTime> customCurrentDateTime)
            : observer{sliderWindowConfigs, timeframe, customCurrentDateTime}
        {}
        PivotObserver observer;
    };
    QMap<Timeframe::TimeframeEnum, QSharedPointer<ObserverPack> > m_observerPacks;
    QSharedPointer<ProfitPlan> activeProfitPlan;
    void createNewProfitPlan(MarketStatus::MarketStatusEnum marketStatus, ReliableDouble profitabilityIndex, bool investOpportunityOpen, QDateTime creationTime);
    double m_allTimeHigh {0};
    double m_thisPlanHigh {0};
    bool m_hasBoughtAsset {false};
    double m_entryPrice;
    double m_stopLossPrice;
    double m_tpPrice;
    double m_minLevelDistanceToATH {0.01};
    // CandleHolder smallTimeframeCandleHolder {Timeframe::Min5};
    double m_lastPrice {0};
    Timeframe::TimeframeEnum m_bigTimeframe {Timeframe::Hour2};
    Timeframe::TimeframeEnum m_smallTimeframe {Timeframe::Min5};
    std::function<void (Timeframe::TimeframeEnum, QDateTime, QDateTime)> candleRequestCallback;
    quint32 candleDataRequestBatchMax;
    QSet<Timeframe::TimeframeEnum> observersRequiringInitialization;
    quint32 bigTimeframeSliderWindowSize {3};
};

#endif // PIVOTSTRATEGY_H
