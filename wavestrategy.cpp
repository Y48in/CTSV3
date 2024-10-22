#include "wavestrategy.h"

WaveStrategy::WaveStrategy(QObject *parent)
    : StrategyModuleBase{parent}
{
    priceUpdateTimer.setInterval(1000);
    QObject::connect(&priceUpdateTimer, &QTimer::timeout, this, [&]() {
        handlePriceUpdateTimerTimeout(QDateTime::currentDateTime());
    });
    QObject::connect(this, &WaveStrategy::newPrice, this, &WaveStrategy::onNewPrice);

    // lastEvaluation.priority = 2;
    // lastEvaluation.marketStatus = MarketStatus::Standstill;
    // lastEvaluation.profitabilityIndex = 0;
    // lastEvaluation.investOpportunityOpen = false;

    sDeleteExpiredTicksTimer.setInterval(1000);
    QObject::connect(&sDeleteExpiredTicksTimer, &QTimer::timeout, this, [&]() {
        handleSDeleteExpiredTicksTimerTimeout(QDateTime::currentDateTime());
    });
    sDeleteExpiredTicksTimer.start();
}

void WaveStrategy::setBroker(QSharedPointer<IBroker> broker)
{
    m_broker = broker;
}
void WaveStrategy::setEnvironment(BrokerEnvironment::BrokerEnvironmentEnum environment)
{
    m_environment = environment;
}

void WaveStrategy::setMarket(MarketType::MarketTypeEnum market)
{
    m_market = market;
}

void WaveStrategy::setPair(TradingPair pair)
{
    m_pair = pair;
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
    if(lastPriceUpdateTime.msecsTo(newTrade->time) >= priceUpdateTimer.interval())
    {
        handlePriceUpdateTimerTimeout(newTrade->time);
        priceUpdateTimer.start();
    }
    else if(std::abs(weightedAveragePrice-lastPrice)/lastPrice > m_priceImmediateUpdateThreshold)
    {
        handlePriceUpdateTimerTimeout(newTrade->time);
        priceUpdateTimer.start();
    }
    else
    {
        if(!priceUpdateTimer.isActive())
            priceUpdateTimer.start();
    }
}

void WaveStrategy::handlePriceUpdateTimerTimeout(QDateTime updateTime)
{
    // stop timer if no new trades are done
    if(!haveNewTrades)
    {
        priceUpdateTimer.stop();
        return;
    }
    lastPrice = weightedAveragePrice;
    lastPriceUpdateTime = updateTime;
    emit newPrice(lastPriceUpdateTime, weightedAveragePrice);
    weightedAveragePrice = 0;
    tradedVolume = 0;
    haveNewTrades = false;
}

void WaveStrategy::handleSDeleteExpiredTicksTimerTimeout(QDateTime updateTime)
{
    lastSDeleteExpiredTicksTime = updateTime;
    QDateTime currentDateTime = QDateTime::currentDateTime();
    QList<PriceTick *> ticksToRemove;
    for(auto i = sTickByIDMap.cbegin(), end = sTickByIDMap.cend(); i != end; ++i)
    {
        const auto &tickID = i.key();
        const auto &tick = i.value();
        if(tick->registerTime().msecsTo(currentDateTime) > sTimeFrameMS)
            ticksToRemove.append(tick);
    }
    for(const auto &tick : std::as_const(ticksToRemove))
    {
        sTickByPriceMap[tick->price()].remove(tick->id());
        if(sTickByPriceMap[tick->price()].isEmpty())
            sTickByPriceMap.remove(tick->price());
        sTickByIDMap.remove(tick->id());
        tick->deleteLater();
    }
}

// void WaveStrategy::updateEvaluation(MarketEvaluation evaluation)
// {
    // if(evaluation == lastEvaluation)
    //     return;
    // lastEvaluation = evaluation;
    // qDebug() << "wave strategy new evaluation emitted";
    // emit newEvaluation(evaluation);
// }

void WaveStrategy::updateInvestableOnly(bool isInvestable)
{
    // if(isInvestable == lastEvaluation.investOpportunityOpen)
    //     return;
    // lastEvaluation.investOpportunityOpen = isInvestable;
    // emit newEvaluation(lastEvaluation);
}

void WaveStrategy::newPriceTick(QDateTime priceTime, double price)
{
    PriceTick *priceTick = new PriceTick {priceTime, price, getPriceUniqueID()};
    tickByPriceMap[priceTick->price()].insert(priceTick->id(), priceTick);
    tickByIDMap.insert(priceTick->id(), priceTick);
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

void WaveStrategy::sNewPriceTick(QDateTime priceTime, double price)
{
    PriceTick *priceTick = new PriceTick {priceTime, price, sGetPriceUniqueID()};
    sTickByPriceMap[priceTick->price()].insert(priceTick->id(), priceTick);
    sTickByIDMap.insert(priceTick->id(), priceTick);
}

void WaveStrategy::clearSlopeTicks()
{
    PriceTick *lastTick = sTickByIDMap.last();
    for(auto i = sTickByIDMap.cbegin(), end = sTickByIDMap.constFind(lastTick->id()); i != end; ++i)
    {
        i.value()->deleteLater();
    }
    sTickByIDMap.clear();
    sTickByPriceMap.clear();
    sTickByIDMap.insert(lastTick->id(), lastTick);
    sTickByPriceMap[lastTick->price()].insert(lastTick->id(), lastTick);
}

void WaveStrategy::onNewPrice(QDateTime priceTime, double price)
{
    // newPriceTick(priceTime, price);
    // sNewPriceTick(priceTime, price);
    // if(lastSDeleteExpiredTicksTime.isNull())
    //     lastSDeleteExpiredTicksTime = priceTime;
    // if(lastSDeleteExpiredTicksTime.msecsTo(priceTime) >= sDeleteExpiredTicksTimer.interval())
    // {
    //     handleSDeleteExpiredTicksTimerTimeout(priceTime);
    //     sDeleteExpiredTicksTimer.start();
    // }
    // double sLowestTimeFramePrice = sTickByPriceMap.firstKey();
    // double sHighestTimeFramePrice = sTickByPriceMap.lastKey();
    // double sChangeRateFromLowest = (price - sLowestTimeFramePrice)/sLowestTimeFramePrice;
    // double sChangeRateFromHighest = (price - sHighestTimeFramePrice)/sHighestTimeFramePrice;
    // qDebug() << "";
    // qDebug() << "price:" << price;
    // qDebug() << "priceTime:" << priceTime.toString("hh:mm:ss.z");
    // qDebug() << "sTicks count:" << sTickByIDMap.size();
    // qDebug() << "sChangeRateFromHighest:" <<  QStringLiteral("%1").arg(sChangeRateFromHighest, 0, 'f', 4);
    // qDebug() << "sChangeRateFromLowest:" << QStringLiteral("%1").arg(sChangeRateFromLowest, 0, 'f', 4);
    // if(sChangeRateFromLowest >= sChangeThreshold)
    // {
    //     cutFromLastLowestPrice();
    //     MarketEvaluation evaluation;
    //     evaluation.priority = 1;
    //     evaluation.marketStatus = MarketStatus::Rising;
    //     evaluation.investOpportunityOpen = true;
    //     evaluation.profitabilityIndex = sChangeRateFromLowest/(sTickByIDMap.first()->elapsedHour(sTickByIDMap.last()->registerTime()));
    //     updateEvaluation(evaluation);
    //     clearSlopeTicks();
    // }
    // else if(sChangeRateFromHighest <= -sChangeThreshold)
    // {
    //     cutFromLastHighestPrice();
    //     MarketEvaluation evaluation;
    //     evaluation.priority = 1;
    //     evaluation.marketStatus = MarketStatus::Falling;
    //     evaluation.investOpportunityOpen = true;
    //     evaluation.profitabilityIndex = sChangeRateFromHighest/(sTickByIDMap.first()->elapsedHour(sTickByIDMap.last()->registerTime()));
    //     updateEvaluation(evaluation);
    //     clearSlopeTicks();
    // }

    // double lowestChannelPrice = tickByPriceMap.firstKey();
    // double highestChannelPrice = tickByPriceMap.lastKey();
    // qDebug() << "ticks count:" << tickByIDMap.size();
    // qDebug() << "highestChannelPrice:" << highestChannelPrice;
    // qDebug() << "lowestChannelPrice:" << lowestChannelPrice;
    // double channelHeight = highestChannelPrice - lowestChannelPrice;
    // double channelMedian = (highestChannelPrice + lowestChannelPrice)/2;
    // double normalizedChannelHeight = channelHeight/channelMedian;
    // if(lastEvaluation.marketStatus == MarketStatus::Rising)
    // {
    //     if(price < lowestChannelPrice*(1-normalizedStopLoss))
    //     {
    //         MarketEvaluation evaluation;
    //         evaluation.priority = 2;
    //         evaluation.marketStatus = MarketStatus::Falling;
    //         evaluation.profitabilityIndex = 0;
    //         evaluation.investOpportunityOpen = true;
    //         updateEvaluation(evaluation);
    //     }
    //     else if(lastEvaluation.priority == 2 && price > lowestChannelPrice*(1+normalizedInvestableDistanceFromEdges))
    //     {
    //         updateInvestableOnly(false);
    //     }
    // }
    // else if(lastEvaluation.marketStatus == MarketStatus::Falling)
    // {
    //     if(price > highestChannelPrice*(1+normalizedStopLoss))
    //     {
    //         MarketEvaluation evaluation;
    //         evaluation.priority = 2;
    //         evaluation.marketStatus = MarketStatus::Rising;
    //         evaluation.profitabilityIndex = 0;
    //         evaluation.investOpportunityOpen = true;
    //         updateEvaluation(evaluation);
    //     }
    //     else if(lastEvaluation.priority == 2 && price < highestChannelPrice*(1-normalizedInvestableDistanceFromEdges))
    //     {
    //         updateInvestableOnly(false);
    //     }
    // }
    // qDebug() << "normalizedChannelHeight:" << QStringLiteral("%1").arg(normalizedChannelHeight, 0, 'f', 4);
    // if(normalizedChannelHeight < minimumNormalizedChannelHeight)
    // {
    //     return;
    // }
    // qDebug() << "high trigger price:" << highestChannelPrice*(1-normalizedTriggerHeight);
    // qDebug() << "low trigger price:" << lowestChannelPrice*(1+normalizedTriggerHeight);
    // if(lastEvaluation.marketStatus == MarketStatus::Rising)
    // {
    //     if(price < highestChannelPrice*(1-normalizedTriggerHeight))
    //     {
    //         cutFromLastHighestPrice();
    //         MarketEvaluation evaluation;
    //         evaluation.priority = 2;
    //         evaluation.marketStatus = MarketStatus::Falling;
    //         const auto &oldestTick = tickByIDMap.first();
    //         evaluation.profitabilityIndex = normalizedChannelHeight/std::max(oldestTick->elapsedHour(priceTime), 1.0);
    //         if(price < highestChannelPrice*(1-normalizedInvestableDistanceFromEdges))
    //             evaluation.investOpportunityOpen = false;
    //         else
    //             evaluation.investOpportunityOpen = true;
    //         updateEvaluation(evaluation);
    //     }
    // }
    // else if(lastEvaluation.marketStatus == MarketStatus::Falling)
    // {
    //     if(price > lowestChannelPrice*(1+normalizedTriggerHeight))
    //     {
    //         cutFromLastLowestPrice();
    //         MarketEvaluation evaluation;
    //         evaluation.priority = 2;
    //         evaluation.marketStatus = MarketStatus::Rising;
    //         const auto &oldestTick = tickByIDMap.first();
    //         evaluation.profitabilityIndex = normalizedChannelHeight/std::max(oldestTick->elapsedHour(priceTime), 1.0);
    //         if(price > lowestChannelPrice*(1+normalizedInvestableDistanceFromEdges))
    //             evaluation.investOpportunityOpen = false;
    //         else
    //             evaluation.investOpportunityOpen = true;
    //         updateEvaluation(evaluation);
    //     }
    // }
    // else
    // {
    //     if(price > channelMedian)
    //         lastEvaluation.marketStatus = MarketStatus::Rising;
    //     else
    //         lastEvaluation.marketStatus = MarketStatus::Falling;
    // }
}
