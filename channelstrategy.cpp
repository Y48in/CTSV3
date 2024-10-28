#include "channelstrategy.h"
#include <QTimer>

ChannelStrategy::ChannelStrategy(QObject *parent)
    : StrategyModuleBase {parent}
{

    auto initializeForTimeframe = [=, this](Timeframe::TimeframeEnum timeframe) {
        m_observerPacks[timeframe].reset(new ObserverPack {timeframe});
        auto &observer = m_observerPacks[timeframe]->observer;
        auto &dataFetchTimer = m_observerPacks[timeframe]->dataFetchTimer;
        dataFetchTimer.setInterval(30000);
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
        auto timeframes = requiredCandleSubscriptionTimeframes();
        for(const auto &timeframe : std::as_const(timeframes))
            initializeForTimeframe(timeframe);
        QSet<quint32> requiredEMAs;
        requiredEMAs.insert(5);
        requiredEMAs.insert(15);
        m_observerPacks[Timeframe::Min5]->observer.setRequiredEMAs(requiredEMAs);
    });
}

void ChannelStrategy::onNewTrade(QSharedPointer<NewTradeReport> newTrade)
{
    const auto &price = newTrade->price;
    const auto &smallerTimeframeObserver = m_observerPacks[Timeframe::Min5]->observer;
    const auto &biggerTimeframeObserver = m_observerPacks[Timeframe::Hour2]->observer;

    if(!activeProfitPlan)
    {
        if((smallerTimeframeObserver.isInsideChannel(price) && smallerTimeframeObserver.isNearBottom(price)) || smallerTimeframeObserver.isUnderChannel(price))
        {
            createNewProfitPlan(MarketStatus::Rising, 1);
            // wait until ema15 and ema5 become positive in the shortest timeframe
        }
    }
    else
    {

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
    timeframes.insert(Timeframe::Hour2);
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

void ChannelStrategy::createNewProfitPlan(MarketStatus::MarketStatusEnum marketStatus, ReliableDouble profitabilityIndex)
{
    activeProfitPlan.reset(new ProfitPlan);
    activeProfitPlan->setMarketStatus(marketStatus);
    activeProfitPlan->setProfitabilityIndex(profitabilityIndex);
    QObject::connect(activeProfitPlan.get(), &ProfitPlan::planFinished, this, [=, this]() {
        reset();
        activeProfitPlan.clear();
    });
    emit newProfitPlan(activeProfitPlan);
}

void ChannelStrategy::reset()
{

}
