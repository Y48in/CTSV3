#ifndef WAVESTRATEGY_H
#define WAVESTRATEGY_H

#include <QObject>
#include <QtGlobal>
#include <QSharedPointer>
#include <QTimer>
#include <QElapsedTimer>
#include <QMap>
#include <QMapIterator>
#include <QDateTime>

#include "ITradeModule.h"
#include "strategymodulebase.h"
#include "PriceTick.h"

class WaveStrategy : public StrategyModuleBase, public ITradeModule
{
    Q_OBJECT
public:
    explicit WaveStrategy(QObject *parent = nullptr);
    void setBroker(QSharedPointer<IBroker> broker);
    void setEnvironment(BrokerEnvironment::BrokerEnvironmentEnum environment);
    void setMarket(MarketType::MarketTypeEnum market);
    void setPair(TradingPair pair);

    int priceUpdateIntervalMS() const;
    double priceImmediateUpdateThreshold() const;

    void onNewTrade(QSharedPointer<NewTradeReport> newTrade);

    void onNewPrice(QDateTime priceTime, double price);

signals:
    void newPrice(QDateTime priceTime, double price);

public slots:
    void setPriceUpdateIntervalMS(int intervalMS);
    void setPriceImmediateUpdateThreshold(double changeRelativeToOldPrice);

private slots:
    void handlePriceUpdateTimerTimeout(QDateTime updateTime);
    void handleSDeleteExpiredTicksTimerTimeout(QDateTime updateTime);

private:
    QSharedPointer<IBroker> m_broker;
    BrokerEnvironment::BrokerEnvironmentEnum m_environment;
    MarketType::MarketTypeEnum m_market;
    TradingPair m_pair;
    // trade level logic
    QDateTime lastPriceUpdateTime;
    QTimer priceUpdateTimer {this};
    double tradedVolume {0};
    double weightedAveragePrice {0};
    bool haveNewTrades {false};
    double lastPrice {0};
    double m_priceImmediateUpdateThreshold {0.0005};

    // price level logic
    double exchangeFeePerTransaction {0.001};
    // height divided to channel height ratio. NOTE: this should be less than 0.5
    double normalizedInvestableDistanceFromEdges {0.001};
    double minimumNormalizedChannelHeight {/*2*exchangeFeePerTransaction/(1-2*normalizedInvestableDistanceFromEdges)*/ 0.035};
    double normalizedTriggerHeight {0.0018};
    double normalizedStopLoss {0.002};
    quint64 lastPriceID {0};
    inline quint64 getPriceUniqueID() {return ++lastPriceID;};
    // this is our channel's price ticks
    QMap<ReliableDouble, QMap<quint64, PriceTick *> > tickByPriceMap;
    QMap<quint64, PriceTick *> tickByIDMap;
    // MarketEvaluation lastEvaluation;
    // inline void updateEvaluation(MarketEvaluation evaluation);
    inline void updateInvestableOnly(bool isInvestable);
    inline void newPriceTick(QDateTime priceTime, double price);
    inline void removePriceTick(PriceTick *tick);
    void cutFromLastHighestPrice();
    void cutFromLastLowestPrice();

    quint64 sLastPriceID {0};
    inline quint64 sGetPriceUniqueID() {return ++sLastPriceID;};
    inline void sNewPriceTick(QDateTime priceTime, double price);
    inline void clearSlopeTicks();
    QDateTime lastSDeleteExpiredTicksTime;
    QTimer sDeleteExpiredTicksTimer {this};
    int sTimeFrameMS {1000*60*30};
    QMap<ReliableDouble, QMap<quint64, PriceTick *> > sTickByPriceMap;
    QMap<quint64, PriceTick *> sTickByIDMap;
    double sChangeThreshold {0.0052};
};

#endif // WAVESTRATEGY_H
