#ifndef WAVESTRATEGY_H
#define WAVESTRATEGY_H

#include <QObject>
#include <QtGlobal>
#include <QSharedPointer>
#include <QTimer>
#include <QElapsedTimer>
#include <QDateTime>
#include <QMap>
#include <QMapIterator>

#include "ITradeModule.h"
#include "OrderSide.h"
#include "NewTradeReport.h"
#include "strategymodulebase.h"
#include "MarketEvaluation.h"

// struct WaveStrategyReport
// {
//     MarketStatus::MarketStatusEnum marketStatus;
//     OrderSide::OrderSideEnum direction; // whether the price is moving up (buy) or down (sell)
//     quint64 elapsedMS;
//     double priceChangePercent; // for example, 0.001 for 0.1% change. this maye be more than the threshold for the wave, and may be a lot more if waves are chained together
//     double priceChangeSlope; // equal to priceChangePercent/elapsedMS. provided for optimization later on
// };

class PriceChangeTick : public QObject
{
    Q_OBJECT
public:
    explicit PriceChangeTick(int expireIntervalMS, QObject *parent = nullptr)
        : QObject{parent}
    {
        expireTimer.setInterval(expireIntervalMS);
        QObject::connect(&expireTimer, &QTimer::timeout, this, &PriceChangeTick::expired);
        expireTimer.start();
    };

    OrderSide::OrderSideEnum direction() const {return m_direction;}
    void setDirection(const OrderSide::OrderSideEnum &newDirection) {m_direction = newDirection;}

    quint64 tickTookMS() const {return m_tickTookMS;}
    void setTickTookMS(quint64 newTickTookMS) {m_tickTookMS = newTickTookMS;}

    double tickRelativeChangeRate() const {return m_tickRelativeChangeRate;}
    void setTickRelativeChangeRate(double newTickRelativeChangeRate) {m_tickRelativeChangeRate = newTickRelativeChangeRate;}

    QDateTime triggerTime() const {return m_triggerTime;}
    void setTriggerTime(const QDateTime &newTriggerTime) {m_triggerTime = newTriggerTime;}

    quint64 tickID() const {return m_tickID;}
    void setTickID(quint64 newTickID) {m_tickID = newTickID;}

signals:
    void expired();

private:
    QTimer expireTimer {this};
    OrderSide::OrderSideEnum m_direction;
    // duration it took this tick to get triggered
    quint64 m_tickTookMS;
    // amount of change of this tick's price relative to the last tick's price
    double m_tickRelativeChangeRate;
    QDateTime m_triggerTime;
    quint64 m_tickID;
};

class WaveStrategy : public QObject, public StrategyModuleBase, public ITradeModule
{
    Q_OBJECT
public:
    explicit WaveStrategy(QObject *parent = nullptr);
    // bool hasActiveWave();
    // WaveStrategyReport waveDetails();

    int priceUpdateIntervalMS() const;
    double priceImmediateUpdateThreshold() const;

    double tickThreshold() const;
    int tickExpireIntervalMS() const;

signals:
    void newPrice(double price);

    void newTick(QSharedPointer<PriceChangeTick> tick);

    void newEvaluation(MarketEvaluation evaluation);

public slots:
    void onNewTrade(QSharedPointer<NewTradeReport> newTrade);
    void setPriceUpdateIntervalMS(int intervalMS);
    void setPriceImmediateUpdateThreshold(double changeRelativeToOldPrice);

    void setTickExpireIntervalMS(int newTickExpireIntervalMS);
    void setTickThreshold(double newTickThreshold);

private slots:
    void handlePriceUpdateTimerTimeout();
    void onNewPrice(double price);

    void onNewTick(QSharedPointer<PriceChangeTick> tick);

private:
    // trade level logic
    QTimer priceUpdateTimer {this};
    double tradedVolume {0};
    double weightedAveragePrice {0};
    bool haveNewTrades {false};
    double lastPrice {0};
    double m_priceImmediateUpdateThreshold {0.05};

    // price level logic
    bool firstPriceFetched {false};
    double lastTickPrice;
    // amount of change in price required to generate a tick
    double m_tickThreshold {0.05};
    int m_tickExpireIntervalMS {1000*60*60};
    // time it took the tick to get emitted
    QElapsedTimer tickTookTimer;

    // market movement level logic
    quint64 lastTickID {0};
    inline quint64 getNextTickID() {return ++lastTickID;}
    QMap<quint64, QSharedPointer<PriceChangeTick> > recentTicks;
    inline void evaluateMarketStatus();
};

#endif // WAVESTRATEGY_H
