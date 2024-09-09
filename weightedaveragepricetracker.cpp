#include "weightedaveragepricetracker.h"

WeightedAveragePriceTracker::WeightedAveragePriceTracker(QObject *parent)
    : QObject{parent}
{
    priceUpdateTimer.setInterval(1000);
    QObject::connect(&priceUpdateTimer, &QTimer::timeout, this, &WeightedAveragePriceTracker::handlePriceUpdateTimerTimeout);
}

int WeightedAveragePriceTracker::priceUpdateIntervalMS() const
{
    return priceUpdateTimer.interval();
}

double WeightedAveragePriceTracker::priceImmediateUpdateThreshold() const
{
    return m_priceImmediateUpdateThreshold;
}

void WeightedAveragePriceTracker::onNewTrade(QSharedPointer<NewTradeReport> newTrade)
{
    // get the weighted average of price over a specified time period. emit the new price via fixed interval timer.
    // if price changes more than a specified %, emit the new price instantly and restart timer.
    if(newTrade->volume <= 0)
        return;
    if(Q_UNLIKELY(newTrade->price < 0))
        return;
    weightedAveragePrice = (tradedVolume*weightedAveragePrice + newTrade->volume*newTrade->price)/(tradedVolume+newTrade->volume);
    tradedVolume += newTrade->volume;
    haveNewTrades = true;
    if(lastPriceUpdateTime.isNull())
        lastPriceUpdateTime = newTrade->time;
    if(!lastPriceUpdateTime.isNull() && lastPriceUpdateTime.msecsTo(newTrade->time) >= priceUpdateTimer.interval())
    {
        lastPriceUpdateTime = newTrade->time;
        handlePriceUpdateTimerTimeout();
        priceUpdateTimer.start();
    }
    else if(std::abs(weightedAveragePrice-lastPrice)/lastPrice > m_priceImmediateUpdateThreshold)
    {
        lastPriceUpdateTime = newTrade->time;
        handlePriceUpdateTimerTimeout();
        priceUpdateTimer.start();
    }
    else
    {
        if(!priceUpdateTimer.isActive())
            priceUpdateTimer.start();
    }
}

void WeightedAveragePriceTracker::setPriceUpdateIntervalMS(int intervalMS)
{
    priceUpdateTimer.setInterval(intervalMS);
    priceUpdateTimer.start();
}

void WeightedAveragePriceTracker::setPriceImmediateUpdateThreshold(double changeRelativeToOldPrice)
{
    if(changeRelativeToOldPrice <= 0)
        return;
    m_priceImmediateUpdateThreshold = changeRelativeToOldPrice;
}

void WeightedAveragePriceTracker::handlePriceUpdateTimerTimeout()
{
    // stop timer if no new trades are done
    if(!haveNewTrades)
    {
        priceUpdateTimer.stop();
        return;
    }
    emit newPrice(lastPriceUpdateTime, weightedAveragePrice);
    lastPrice = weightedAveragePrice;
    weightedAveragePrice = 0;
    tradedVolume = 0;
    haveNewTrades = false;
}
