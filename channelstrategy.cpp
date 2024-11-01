#include "channelstrategy.h"
#include <QDebug>

ChannelStrategy::ChannelStrategy(QObject *parent)
    : StrategyModuleBase {parent}
{

    auto initializeForTimeframe = [=, this](Timeframe::TimeframeEnum timeframe) {
        m_observerPacks[timeframe].reset(new ObserverPack {timeframe});
        auto &observer = m_observerPacks[timeframe]->observer;
        auto &dataFetchTimer = m_observerPacks[timeframe]->dataFetchTimer;
        dataFetchTimer.setInterval(10000);
        // TODO: fetch data as much as the observer needs, by pagination and multiple tries if needed, instead of fetching limited recent candles only
        QObject::connect(&dataFetchTimer, &QTimer::timeout, this, [=, this]() {
            fetchRecentCandles(timeframe);
        });
        dataFetchTimer.start();
        QTimer::singleShot(0, this, [=, this]() {
            fetchRecentCandles(timeframe);
        });
        QObject::connect(&observer, &ChannelObserver::missedDataSequence, &dataFetchTimer, [=, this]() {
            m_observerPacks[timeframe]->dataFetchTimer.start();
        });
    };

    QTimer::singleShot(0, this, [=, this]() {
        QSet<quint32> requiredEMAs;
        requiredEMAs.insert(5);
        requiredEMAs.insert(15);
        auto timeframes = requiredCandleSubscriptionTimeframes();
        for(const auto &timeframe : std::as_const(timeframes))
        {
            initializeForTimeframe(timeframe);
            m_observerPacks[timeframe]->observer.setRequiredEMAs(requiredEMAs);
        }
    });
}

void ChannelStrategy::onNewTrade(QSharedPointer<NewTradeReport> newTrade)
{
    for(auto i = m_observerPacks.cbegin(), end = m_observerPacks.cend(); i != end; ++i)
    {
        const auto &dataFetchTimer = i.value()->dataFetchTimer;
        if(dataFetchTimer.isActive())
            return;
    }
    if(!isInitialized())
        QTimer::singleShot(0, this, &StrategyModuleBase::initialized);
    const auto &price = newTrade->price;
    const auto &smallerTimeframeObserver = m_observerPacks[Timeframe::Min5]->observer;
    // const auto &biggerTimeframeObserver = m_observerPacks[Timeframe::Hour2]->observer;
    // qDebug() << "current price:" << price;
    // qDebug() << "is inside:" << biggerTimeframeObserver.isInsideChannel(price);
    // qDebug() << "is near top:" << biggerTimeframeObserver.isNearTop(price);
    // qDebug() << "is near bottom:" << biggerTimeframeObserver.isNearBottom(price);
    // qDebug() << "is over channel:" << biggerTimeframeObserver.isOverChannel(price);
    // qDebug() << "is under channel:" << biggerTimeframeObserver.isUnderChannel(price);
    // qDebug() << "small timeframe EMA 15 data:";
    // const auto &smallEMAData = smallerTimeframeObserver.getEMAData(15);
    // for(const auto &emaValue : smallEMAData.sliced(smallEMAData.size()-10))
    // {
    //     qDebug() << emaValue;
    // }
    // qDebug() << "big timeframe EMA 15 data:";
    // const auto &bigEMAData15 = biggerTimeframeObserver.getEMAData(15);
    // for(const auto &emaValue : bigEMAData15.sliced(bigEMAData15.size()-5))
    // {
    //     qDebug() << emaValue;
    // }
    // qDebug() << "big timeframe EMA 5 data:";
    // const auto &bigEMAData5 = biggerTimeframeObserver.getEMAData(5);
    // for(const auto &emaValue : bigEMAData5.sliced(bigEMAData5.size()-5))
    // {
    //     qDebug() << emaValue;
    // }
    // return;

    // bool ExceptionalTradingConditionMet = smallerTimeframeObserver.normalizedPriceSlope() >= m_normalizedChannelSlopeForceLongThreshold;
    bool normalTradingConditionMet = smallerTimeframeObserver.priceSlope() > 0 && smallerTimeframeObserver.normalizedChannelHeight() >= m_minimumSmallChannelNormalizedHeight;
    if(!activeProfitPlan)
    {
        if(/*ExceptionalTradingConditionMet || */normalTradingConditionMet)
        {
            createNewProfitPlan(MarketStatus::Rising, smallerTimeframeObserver.normalizedPriceSlope(), false);
            qDebug() << "Create channel";
            qDebug() << "pair" << m_pair.toString();
            qDebug() << "normalizedPriceSlope:" << smallerTimeframeObserver.normalizedPriceSlope();
            qDebug() << "priceSlope:" << smallerTimeframeObserver.priceSlope();
            qDebug() << "channelHeight():" << smallerTimeframeObserver.channelHeight();
            qDebug() << "normalizedChannelHeight:" << smallerTimeframeObserver.normalizedChannelHeight();
            qDebug() << "price:" << price;
            qDebug() << "normalizationFactor:" << smallerTimeframeObserver.normalizationFactor();
            qDebug() << "targetChannelLookbackRange:" << smallerTimeframeObserver.targetChannelLookbackRange();
            qDebug() << "upperLine.y2: " << smallerTimeframeObserver.upperLine().y2();
            qDebug() << "upperLine.y1: " << smallerTimeframeObserver.upperLine().y1();
            qDebug() << "middleLine.y2: " << smallerTimeframeObserver.middleLine().y2();
            qDebug() << "middleLine.y1: " << smallerTimeframeObserver.middleLine().y1();
            qDebug() << "lowerLine.y2: " << smallerTimeframeObserver.lowerLine().y2();
            qDebug() << "lowerLine.y1: " << smallerTimeframeObserver.lowerLine().y1();
        }
    }
    if(activeProfitPlan)
    {
        // check if current plan's stop loss is triggered
        bool hardStopLossReached = (price - m_entryPrice)/m_entryPrice < -m_normalizedStopLossThreshold;
        if(hardStopLossReached)
        {
            qDebug() << "Hard stop reached";
            qDebug() << "m_entryPrice " << m_entryPrice;
            qDebug() << "price:" << price;
            activeProfitPlan->pullOut(1);
            activeProfitPlan->finish();
        }
    }
    if(activeProfitPlan)
    {
        bool isInvested = qFuzzyCompare(activeProfitPlan->currentTotalInvestmentRate(), 1);
        bool isInBuyZone = smallerTimeframeObserver.isNearBottom(price) || smallerTimeframeObserver.isUnderChannel(price);
        bool isInSellZone = smallerTimeframeObserver.isNearTop(price) || smallerTimeframeObserver.isOverChannel(price);
        if(isInSellZone && !wasInSellZone)
            wasInSellZone = true;
        const auto &ema15DataInSmallerTimeframe = smallerTimeframeObserver.getEMAData(15);
        const auto &lastTwoEMA15InSmallerTimeframe = ema15DataInSmallerTimeframe.sliced(ema15DataInSmallerTimeframe.size()-2);
        double ema15PriceSlope = lastTwoEMA15InSmallerTimeframe[1] - lastTwoEMA15InSmallerTimeframe[0];
        const auto &ema5DataInSmallerTimeframe = smallerTimeframeObserver.getEMAData(5);
        const auto &lastTwoEMA5InSmallerTimeframe = ema5DataInSmallerTimeframe.sliced(ema5DataInSmallerTimeframe.size()-2);
        double ema5PriceSlope = lastTwoEMA5InSmallerTimeframe[1] - lastTwoEMA5InSmallerTimeframe[0];
        if(isInvested)
        {
            bool isSellConditionMet = smallerTimeframeObserver.priceSlope() < 0 || (ema15PriceSlope < smallerTimeframeObserver.priceSlope()/2 && ema5PriceSlope < 0);
            if((isInSellZone && isSellConditionMet) || (wasInSellZone && !isInSellZone))
            {
                qDebug() << "priceSlope:" << smallerTimeframeObserver.priceSlope();
                qDebug() << "normalizedChannelHeight:" << smallerTimeframeObserver.normalizedChannelHeight();
                qDebug() << "wasInSellZone:" << wasInSellZone;
                qDebug() << "isInSellZone:" << isInSellZone;
                qDebug() << "isSellConditionMet:" << isSellConditionMet;
                qDebug() << "ema15PriceSlope:" << ema15PriceSlope;
                qDebug() << "ema5PriceSlope:" << ema5PriceSlope;
                qDebug() << "price:" << price;
                activeProfitPlan->pullOut(1);
                activeProfitPlan->finish();
            }
        }
        else
        {
            if(isInBuyZone)
            {
                qDebug() << "smallerTimeframeObserver.priceSlope():" << smallerTimeframeObserver.priceSlope();
                qDebug() << "smallerTimeframeObserver.normalizedChannelHeight():" << smallerTimeframeObserver.normalizedChannelHeight();
                qDebug() << "normalTradingConditionMet:" << normalTradingConditionMet;
                qDebug() << "ema15PriceSlope:" << ema15PriceSlope;
                qDebug() << "ema5PriceSlope:" << ema5PriceSlope;
                qDebug() << "price:" << price;
                m_entryPrice = price;
                activeProfitPlan->invest(1);
            }
        }
    }

    // auto i = m_observerPacks.cend(), iBegin = m_observerPacks.cbegin();
    // if(i != iBegin)
    // {
    //     do {
    //         --i;
    //         const auto &timeframe = i.key();
    //         const auto &observerPack = i.value();
    //         const auto &observer = observerPack->observer;
    //     } while (i != iBegin);
    // }
}

QSet<Timeframe::TimeframeEnum> ChannelStrategy::requiredCandleSubscriptionTimeframes()
{
    QSet<Timeframe::TimeframeEnum> timeframes;
    timeframes.insert(Timeframe::Min5);
    // timeframes.insert(Timeframe::Hour2);
    return timeframes;
}

void ChannelStrategy::onNewCandle(Timeframe::TimeframeEnum timeframe, QSharedPointer<CandleData> newCandleDataReport)
{
    if(!m_observerPacks.contains(timeframe))
        return;
    auto &observerPackObj = m_observerPacks[timeframe];
    auto &dataFetchTimer = observerPackObj->dataFetchTimer;
    if(dataFetchTimer.isActive())
        return;
    auto &channelObserver = observerPackObj->observer;
    bool success = channelObserver.addNewCandle(newCandleDataReport->candleOpenTime, *newCandleDataReport);
    if(!success)
    {
        m_observerPacks[timeframe]->dataFetchTimer.start();
    }
}

void ChannelStrategy::candleHistoryDataReceived(CandleID candleID, QMap<QDateTime, CandleData> data)
{
    Timeframe::TimeframeEnum timeframe = candleID.timeframe;
    if(!m_observerPacks.contains(timeframe))
        return;
    m_observerPacks[timeframe]->dataFetchTimer.stop();
    auto &channelObserver = m_observerPacks[timeframe]->observer;
    channelObserver.setCandleData(data);
}

void ChannelStrategy::fetchRecentCandles(Timeframe::TimeframeEnum timeframe)
{
    m_broker->requestLatestCandleData(this, m_environment, m_market, CandleID {m_pair, timeframe}, 0);
}

void ChannelStrategy::createNewProfitPlan(MarketStatus::MarketStatusEnum marketStatus, ReliableDouble profitabilityIndex, bool investOpportunityOpen)
{
    activeProfitPlan.reset(new ProfitPlan);
    activeProfitPlan->setMarketStatus(marketStatus);
    activeProfitPlan->setProfitabilityIndex(profitabilityIndex);
    activeProfitPlan->setInvestOpportunityOpen(investOpportunityOpen);
    QObject::connect(activeProfitPlan.get(), &ProfitPlan::planFinished, this, [=, this]() {
        reset();
        activeProfitPlan.clear();
    });
    emit newProfitPlan(activeProfitPlan);
}

void ChannelStrategy::reset()
{
    wasInSellZone = false;
}

bool ChannelStrategy::checkBuy(double currentPrice)
{
    const auto &smallerTimeframeObserver = m_observerPacks[Timeframe::Min5]->observer;
}
