#ifndef CHANNELSTRATEGY_H
#define CHANNELSTRATEGY_H

#include <QSharedPointer>
#include <QtGlobal>

#include "strategymodulebase.h"
#include "ITradeModule.h"
#include "ICandleModule.h"

class ChannelStrategy : public StrategyModuleBase, public ITradeModule, public ICandleModule, public ICandleHistoryDigest
{
    Q_OBJECT
public:
    ChannelStrategy(QObject *parent = nullptr);
    void setBroker(QSharedPointer<IBroker> broker);
    void setEnvironment(BrokerEnvironment::BrokerEnvironmentEnum environment);
    void setMarket(MarketType::MarketTypeEnum market);
    void setPair(TradingPair pair);

    void onNewTrade(QSharedPointer<NewTradeReport> newTrade);
    QSet<TimeFrame::TimeFrameEnum> requiredTimeFrames();
    void onNewCandle(TimeFrame::TimeFrameEnum timeFrame, QSharedPointer<CandleData> newCandleDataReport);
    void candleHistoryDataReceived(QMap<QDateTime, CandleData> data);

private:
    QSharedPointer<IBroker> m_broker;
    BrokerEnvironment::BrokerEnvironmentEnum m_environment;
    MarketType::MarketTypeEnum m_market;
    TradingPair m_pair;
};

#endif // CHANNELSTRATEGY_H
