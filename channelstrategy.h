#ifndef CHANNELSTRATEGY_H
#define CHANNELSTRATEGY_H

#include <QSharedPointer>
#include <QtGlobal>
#include <QTimer>
#include <QMap>
#include <QDateTime>
#include <QHash>
#include <QSharedPointer>

#include "strategymodulebase.h"
#include "ITradeModule.h"
#include "ICandleModule.h"
#include "channelobserver.h"

class ChannelStrategy : public StrategyModuleBase, public ITradeModule, public ICandleModule, public ICandleHistoryDigest
{
    Q_OBJECT
public:
    ChannelStrategy(QObject *parent = nullptr);

    void onNewTrade(QSharedPointer<NewTradeReport> newTrade);
    QSet<Timeframe::TimeframeEnum> requiredCandleSubscriptionTimeframes();
    void onNewCandle(Timeframe::TimeframeEnum timeframe, QSharedPointer<CandleData> newCandleDataReport);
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
    double m_minNormalizedChannelSlopeAllowTrading {0.00002};
    double m_normalizedChannelSlopeForceLongThreshold {0.00008};
    double m_normalizedChannelSlopeForceLongHoldCoefficient {0.8};
    double m_normalizedStopLossThreshold {0.005};
    double m_entryPrice {0};
    bool wasInSellZone {false};
    inline bool checkBuy(double currentPrice);
};

#endif // CHANNELSTRATEGY_H

