#ifndef WEIGHTEDAVERAGEPRICETRACKER_H
#define WEIGHTEDAVERAGEPRICETRACKER_H

#include <QObject>
#include <QTimer>
#include <QDateTime>

#include "ITradeModule.h"

class WeightedAveragePriceTracker : public QObject, public ITradeModule
{
    Q_OBJECT
public:
    explicit WeightedAveragePriceTracker(QObject *parent = nullptr);

    int priceUpdateIntervalMS() const;
    double priceImmediateUpdateThreshold() const;

    void onNewTrade(QSharedPointer<NewTradeReport> newTrade);

signals:
    void newPrice(QDateTime priceTime, double price);

public slots:
    void setPriceUpdateIntervalMS(int intervalMS);
    void setPriceImmediateUpdateThreshold(double changeRelativeToOldPrice);

private slots:
    void handlePriceUpdateTimerTimeout(QDateTime updateTime);

private:
    // trade level logic
    QDateTime lastPriceUpdateTime;
    QTimer priceUpdateTimer {this};
    double tradedVolume {0};
    double weightedAveragePrice {0};
    bool haveNewTrades {false};
    double lastPrice {0};
    double m_priceImmediateUpdateThreshold {0.05};
};

#endif // WEIGHTEDAVERAGEPRICETRACKER_H
