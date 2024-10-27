#include "channelstrategy.h"
#include <QTimer>

ChannelStrategy::ChannelStrategy(QObject *parent)
    : StrategyModuleBase {parent}
{
    QTimer::singleShot(0, this, &ChannelStrategy::fetchRecentCandles);
    initialDataFetchTimer.setInterval(30000);
    QObject::connect(&initialDataFetchTimer, &QTimer::timeout, this, &ChannelStrategy::fetchRecentCandles);
    initialDataFetchTimer.start();
}

void ChannelStrategy::onNewTrade(QSharedPointer<NewTradeReport> newTrade)
{
    // calculate price from trade, and send to a function for comparison to see if we need to take action based upon it
    // that same function should be called when new candle arrives
}

QSet<TimeFrame::TimeFrameEnum> ChannelStrategy::requiredCandleSubscriptionTimeFrames()
{
    QSet<TimeFrame::TimeFrameEnum> timeFrames;
    timeFrames.insert(TimeFrame::Min1);
    return timeFrames;
}

void ChannelStrategy::onNewCandle(TimeFrame::TimeFrameEnum timeFrame, QSharedPointer<CandleData> newCandleDataReport)
{
}

void ChannelStrategy::candleHistoryDataReceived(QMap<QDateTime, CandleData> data)
{
    initialDataFetchTimer.stop();
}

void ChannelStrategy::fetchRecentCandles()
{
    auto timeFrames = requiredCandleSubscriptionTimeFrames();
    for(const auto &timeFrame : std::as_const(timeFrames))
    {
        m_broker->requestLatestCandleData(this, m_environment, m_market, CandleID {m_pair, timeFrame}, 100);
    }
}
