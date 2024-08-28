#include "wavestrategy.h"

WaveStrategy::WaveStrategy(QObject *parent)
    : StrategyModuleBase{parent}
{
    priceUpdateTimer.setInterval(1000);
    QObject::connect(&priceUpdateTimer, &QTimer::timeout, this, &WaveStrategy::handlePriceUpdateTimerTimeout);

    QObject::connect(this, &WaveStrategy::newPrice, this, &WaveStrategy::onNewPrice);
    QObject::connect(this, &WaveStrategy::newTick, this, &WaveStrategy::onNewTick);
}

int WaveStrategy::priceUpdateIntervalMS() const
{
    return priceUpdateTimer.interval();
}

double WaveStrategy::priceImmediateUpdateThreshold() const
{
    return m_priceImmediateUpdateThreshold;
}

int WaveStrategy::tickExpireIntervalMS() const
{
    return m_tickExpireIntervalMS;
}

double WaveStrategy::tickThreshold() const
{
    return m_tickThreshold;
}

void WaveStrategy::onNewTrade(QSharedPointer<NewTradeReport> newTrade)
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
    if(!lastPriceUpdateTime.isNull() && lastPriceUpdateTime.msecsTo(newTrade->time) >= 1000)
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

void WaveStrategy::setPriceUpdateIntervalMS(int intervalMS)
{
    priceUpdateTimer.setInterval(intervalMS);
}

void WaveStrategy::setPriceImmediateUpdateThreshold(double changeRelativeToOldPrice)
{
    if(changeRelativeToOldPrice <= 0)
        return;
    m_priceImmediateUpdateThreshold = changeRelativeToOldPrice;
}

void WaveStrategy::setTickThreshold(double newTickThreshold)
{
    m_tickThreshold = newTickThreshold;
}

void WaveStrategy::setTickExpireIntervalMS(int newTickExpireIntervalMS)
{
    m_tickExpireIntervalMS = newTickExpireIntervalMS;
}

void WaveStrategy::handlePriceUpdateTimerTimeout()
{
    // stop timer if no new trades are done
    if(!haveNewTrades)
    {
        priceUpdateTimer.stop();
        return;
    }
    emit newPrice(weightedAveragePrice);
    lastPrice = weightedAveragePrice;
    weightedAveragePrice = 0;
    tradedVolume = 0;
    haveNewTrades = false;
}

void WaveStrategy::onNewPrice(double price)
{
    // if price changes more than a certain amount from the last tick price, emit tick
    if(!firstPriceFetched)
    {
        lastTickPrice = price;
        tickTookTimer.start();
        firstPriceFetched = true;
        return;
    }
    double changeRate = std::abs(price-lastTickPrice)/lastTickPrice;
    if(changeRate >= m_tickThreshold)
    {
        QSharedPointer<PriceChangeTick> tick {new PriceChangeTick {m_tickExpireIntervalMS}};
        tick->setDirection(price > lastTickPrice ? OrderSide::Buy : OrderSide::Sell);
        tick->setTickTookMS(tickTookTimer.restart());
        tick->setTickRelativeChangeRate(changeRate);
        tick->setTriggerTime(QDateTime::currentDateTime());
        tick->setTickID(getNextTickID());
        emit newTick(tick);
        lastTickPrice = price;
    }
}

void WaveStrategy::onNewTick(QSharedPointer<PriceChangeTick> tick)
{
    // always hold the last 3 ticks. remove them upon expiration. if 2 ticks are in the same direction, emit market status
    QWeakPointer<PriceChangeTick> tickWeakPtr;
    QObject::connect(tick.get(), &PriceChangeTick::expired, this, [=, this]() {
        auto tickSptr = tickWeakPtr.lock();
        if(!tickSptr)
            return;
        recentTicks.remove(tickSptr->tickID());
        // re-evaluate market status
        evaluateMarketStatus();
    });
    recentTicks.insert(tick->tickID(), tick);
    if(recentTicks.size() > 3)
        recentTicks.erase(recentTicks.constBegin());
    // evaluate market status
    evaluateMarketStatus();
}

void WaveStrategy::evaluateMarketStatus()
{
    MarketEvaluation evaluation;
    quint32 buyCounts {0};
    quint32 sellCounts {0};
    double overallChainChanges {0};
    quint64 overallTookMS {0};
    QMapIterator<quint64, QSharedPointer<PriceChangeTick> > i(recentTicks);
    while(i.hasNext())
    {
        i.next();
        const auto &tickID = i.key();
        const auto &tickSptr = i.value();
        if(tickSptr->direction() == OrderSide::Buy)
        {
            ++buyCounts;
            overallChainChanges += tickSptr->tickRelativeChangeRate();
        }
        if(tickSptr->direction() == OrderSide::Sell)
        {
            ++sellCounts;
            overallChainChanges -= tickSptr->tickRelativeChangeRate();
        }
        overallTookMS += tickSptr->tickTookMS();
    }
    if(buyCounts >= 2)
    {
        evaluation.marketStatus = MarketStatus::Rising;
    }
    else if(sellCounts >= 2)
    {
        evaluation.marketStatus = MarketStatus::Falling;
    }
    else
    {
        evaluation.marketStatus = MarketStatus::Standstill;
    }
    if(overallTookMS == 0)
        overallTookMS = 1;
    evaluation.profitabilityIndex = static_cast<double>(std::abs(overallChainChanges)/overallTookMS);
    emit newEvaluation(evaluation);
}
