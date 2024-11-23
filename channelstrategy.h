#ifndef CHANNELSTRATEGY_H
#define CHANNELSTRATEGY_H

#include <QSharedPointer>
#include <QtGlobal>
#include <QTimer>
#include <QMap>
#include <QDateTime>
#include <QHash>

#include "strategymodulebase.h"
#include "ITradeModule.h"
#include "ICandleModule.h"
#include "channelobserver.h"

class ChannelStrategy : public StrategyModuleBase, public ITradeModule, public ICandleModule
{
    Q_OBJECT
public:
    ChannelStrategy(QObject *parent = nullptr);

    void onNewTrade(QSharedPointer<NewTradeReport> newTrade);
    QSet<Timeframe::TimeframeEnum> requiredCandleSubscriptionTimeframes();
    void onNewCandle(Timeframe::TimeframeEnum timeframe, QSharedPointer<CandleData> newCandleDataReport);
    void setCandleRequestCallback(std::function<void(Timeframe::TimeframeEnum,QDateTime,QDateTime)> func);
    void setCandleDataRequestBatchMax(quint32 maxBatchCount);
    void candleHistoryDataReceived(CandleID candleID, QMap<QDateTime, CandleData> data);

private slots:
    void fetchRecentCandles(Timeframe::TimeframeEnum timeframe);

private:
    void checkAndFillRequiredCandles();
    struct ObserverPack {
        ObserverPack(Timeframe::TimeframeEnum timeframe)
            : observer{timeframe}
        {}
        ChannelObserver observer;
        QTimer dataFetchTimer;
    };
    QMap<Timeframe::TimeframeEnum, QSharedPointer<ObserverPack> > m_observerPacks;
    QSharedPointer<ProfitPlan> activeProfitPlan;
    void createNewProfitPlan(MarketStatus::MarketStatusEnum marketStatus, ReliableDouble profitabilityIndex, bool investOpportunityOpen);
    void reset();
    double m_minimumSmallChannelNormalizedHeight {0.007};
    // unused for now
    double m_bigChannelRisingNormalizedSlope {0.0002};
    double m_smallChannelRisingNormalizedSlope {0.0002};
    double m_smallChannelSkyrocketingNormalizedSlope {0.0008};
    double m_normalizedStopLossThreshold {0.005};
    double m_entryPrice {0};
    bool wasInSellZone {false};
};

#endif // CHANNELSTRATEGY_H

