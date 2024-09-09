#include "wavestrategy.h"

WaveStrategy::WaveStrategy(QObject *parent)
    : StrategyModuleBase{parent}
{
    priceUpdateTimer.setInterval(1000);
    QObject::connect(&priceUpdateTimer, &QTimer::timeout, this, &WaveStrategy::handlePriceUpdateTimerTimeout);

    lastEvaluation.marketStatus = MarketStatus::Standstill;
    lastEvaluation.profitabilityIndex = 0;
    lastEvaluation.investOpportunityOpen = false;
}

int WaveStrategy::priceUpdateIntervalMS() const
{
    return priceUpdateTimer.interval();
}

double WaveStrategy::priceImmediateUpdateThreshold() const
{
    return m_priceImmediateUpdateThreshold;
}

void WaveStrategy::setPriceUpdateIntervalMS(int intervalMS)
{
    priceUpdateTimer.setInterval(intervalMS);
    priceUpdateTimer.start();

}

void WaveStrategy::setPriceImmediateUpdateThreshold(double changeRelativeToOldPrice)
{
    if(changeRelativeToOldPrice <= 0)
        return;
    m_priceImmediateUpdateThreshold = changeRelativeToOldPrice;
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

void WaveStrategy::updateEvaluation(MarketEvaluation evaluation)
{
    if(evaluation == lastEvaluation)
        return;
    lastEvaluation = evaluation;
    emit newEvaluation(evaluation);
}

void WaveStrategy::removePriceTick(PriceTick *tick)
{
    tickByPriceMap[tick->price()].remove(tick->id());
    if(tickByPriceMap[tick->price()].isEmpty())
        tickByPriceMap.remove(tick->price());
    tickByIDMap.remove(tick->id());
    tick->deleteLater();
}

void WaveStrategy::cutFromLastHighestPrice()
{
    QList<PriceTick *> ticksToRemove;
    const auto &highestPriceTicksMap = tickByPriceMap.last();
    PriceTick *lastTickAtThisPrice = highestPriceTicksMap.last();
    for(auto i = tickByIDMap.cbegin(), end = tickByIDMap.constFind(lastTickAtThisPrice->id()); i != end; ++i)
    {
        ticksToRemove.append(i.value());
    }
    for(const auto &tick : std::as_const(ticksToRemove))
    {
        removePriceTick(tick);
    }
}

void WaveStrategy::cutFromLastLowestPrice()
{
    QList<PriceTick *> ticksToRemove;
    const auto &lowestPriceTicksMap = tickByPriceMap.first();
    PriceTick *lastTickAtThisPrice = lowestPriceTicksMap.last();
    for(auto i = tickByIDMap.cbegin(), end = tickByIDMap.constFind(lastTickAtThisPrice->id()); i != end; ++i)
    {
        ticksToRemove.append(i.value());
    }
    for(const auto &tick : std::as_const(ticksToRemove))
    {
        removePriceTick(tick);
    }
}

void WaveStrategy::onNewPrice(QDateTime priceTime, double price)
{
    PriceTick *priceTick = new PriceTick {priceTime, price, getPriceUniqueID()};
    tickByPriceMap[price].insert(priceTick->id(), priceTick);
    tickByIDMap.insert(priceTick->id(), priceTick);
    double lowestChannelPrice = tickByPriceMap.firstKey();
    double highestChannelPrice = tickByPriceMap.lastKey();
    double channelHeight = highestChannelPrice - lowestChannelPrice;
    double channelMedian = (highestChannelPrice + lowestChannelPrice)/2;
    double normalizedChannelHeight = channelHeight/channelMedian;
    if(lastEvaluation.marketStatus == MarketStatus::Rising)
    {
        if(price < lowestChannelPrice*(1-normalizedStopLoss))
        {
            MarketEvaluation evaluation;
            evaluation.marketStatus = MarketStatus::Standstill;
            evaluation.profitabilityIndex = 0;
            evaluation.investOpportunityOpen = false;
            updateEvaluation(evaluation);
        }
        else if(price > lowestChannelPrice*(1+normalizedInvestableDistanceFromEdges))
        {
            lastEvaluation.investOpportunityOpen = false;
            emit newEvaluation(lastEvaluation);
        }
    }
    else if(lastEvaluation.marketStatus == MarketStatus::Falling)
    {
        if(price > highestChannelPrice*(1+normalizedStopLoss))
        {
            MarketEvaluation evaluation;
            evaluation.marketStatus = MarketStatus::Standstill;
            evaluation.profitabilityIndex = 0;
            evaluation.investOpportunityOpen = false;
            updateEvaluation(evaluation);
        }
        else if(price < highestChannelPrice*(1-normalizedInvestableDistanceFromEdges))
        {
            lastEvaluation.investOpportunityOpen = false;
            emit newEvaluation(lastEvaluation);
        }
    }
    if(normalizedChannelHeight < minimumNormalizedChannelHeight)
    {
        return;
    }
    if(lastEvaluation.marketStatus == MarketStatus::Rising)
    {
        if(price < highestChannelPrice*(1-normalizedTriggerHeight))
        {
            cutFromLastHighestPrice();
            MarketEvaluation evaluation;
            evaluation.marketStatus = MarketStatus::Falling;
            const auto &oldestTick = tickByIDMap.first();
            evaluation.profitabilityIndex = normalizedChannelHeight/std::max(oldestTick->elapsedHour(priceTime), 1.0);
            if(price < highestChannelPrice*(1-normalizedInvestableDistanceFromEdges))
                evaluation.investOpportunityOpen = false;
            else
                evaluation.investOpportunityOpen = true;
            updateEvaluation(evaluation);
        }
    }
    else if(lastEvaluation.marketStatus == MarketStatus::Falling)
    {
        if(price > lowestChannelPrice*(1+normalizedTriggerHeight))
        {
            cutFromLastLowestPrice();
            MarketEvaluation evaluation;
            evaluation.marketStatus = MarketStatus::Rising;
            const auto &oldestTick = tickByIDMap.first();
            evaluation.profitabilityIndex = normalizedChannelHeight/std::max(oldestTick->elapsedHour(priceTime), 1.0);
            if(price > lowestChannelPrice*(1+normalizedInvestableDistanceFromEdges))
                evaluation.investOpportunityOpen = false;
            else
                evaluation.investOpportunityOpen = true;
            updateEvaluation(evaluation);
        }
    }
    else
    {
        if(price > channelMedian)
            lastEvaluation.marketStatus = MarketStatus::Rising;
        else
            lastEvaluation.marketStatus = MarketStatus::Falling;
    }
}
