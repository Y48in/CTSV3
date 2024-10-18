#include "channelstrategy.h"

ChannelStrategy::ChannelStrategy(QObject *parent)
    : StrategyModuleBase {parent}
{
}

void ChannelStrategy::setBroker(QSharedPointer<IBroker> broker)
{
    m_broker = broker;
}

void ChannelStrategy::onNewTrade(QSharedPointer<NewTradeReport> newTrade)
{
    // calculate price from trade, and send to a function for comparison to see if we need to take action based upon it
    // that same function should be called when new candle arrives
}
