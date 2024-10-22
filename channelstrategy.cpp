#include "channelstrategy.h"
#include <QTimer>

ChannelStrategy::ChannelStrategy(QObject *parent)
    : StrategyModuleBase {parent}
{
    // QTimer::singleShot(0, this, [&]() {
    //     auto timeFrames = requiredTimeFrames();
    //     for(const auto &timeFrame : std::as_const(timeFrames))
    //     {
    //         m_broker->requestLatestCandleData(this, m_environment, m_market, CandleID {m_pair, timeFrame}, 100);
    //     }
    // });
}

void ChannelStrategy::setBroker(QSharedPointer<IBroker> broker)
{
    m_broker = broker;
}

void ChannelStrategy::setEnvironment(BrokerEnvironment::BrokerEnvironmentEnum environment)
{
    m_environment = environment;
}

void ChannelStrategy::setMarket(MarketType::MarketTypeEnum market)
{
    m_market = market;
}

void ChannelStrategy::setPair(TradingPair pair)
{
    m_pair = pair;
}

void ChannelStrategy::onNewTrade(QSharedPointer<NewTradeReport> newTrade)
{
    // calculate price from trade, and send to a function for comparison to see if we need to take action based upon it
    // that same function should be called when new candle arrives
}

QSet<TimeFrame::TimeFrameEnum> ChannelStrategy::requiredTimeFrames()
{
    QSet<TimeFrame::TimeFrameEnum> timeFrames;
    timeFrames.insert(TimeFrame::Min1);
    return timeFrames;
}

void ChannelStrategy::onNewCandle(TimeFrame::TimeFrameEnum timeFrame, QSharedPointer<CandleData> newCandleDataReport)
{
    // qDebug() << "new candle:";
    // qDebug() << newCandleDataReport->candleOpenTime;
    // qDebug() << newCandleDataReport->openPrice;
    // qDebug() << newCandleDataReport->closePrice;
    // qDebug() << newCandleDataReport->highestPrice;
    // qDebug() << newCandleDataReport->lowestPrice;
    // qDebug() << newCandleDataReport->baseVolume;
    // qDebug() << newCandleDataReport->quoteVolume;
}

void ChannelStrategy::candleHistoryDataReceived(QMap<QDateTime, CandleData> data)
{
    // qDebug() << "candleHistoryDataReceived";
    // for(auto i = data.cbegin(), end = data.cend(); i != end; ++i)
    // {
    //     const auto &candleOpenTime = i.key();
    //     const auto &candleData = i.value();
    //     qDebug() << candleData.candleOpenTime;
    //     qDebug() << candleData.openPrice;
    //     qDebug() << candleData.closePrice;
    //     qDebug() << candleData.highestPrice;
    //     qDebug() << candleData.lowestPrice;
    //     qDebug() << candleData.baseVolume;
    //     qDebug() << candleData.quoteVolume;
    // }
}
