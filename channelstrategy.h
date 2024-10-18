#ifndef CHANNELSTRATEGY_H
#define CHANNELSTRATEGY_H

#include <QSharedPointer>
#include <QtGlobal>

#include "strategymodulebase.h"
#include "ITradeModule.h"

class ChannelStrategy : public StrategyModuleBase, public ITradeModule
{
    Q_OBJECT
public:
    ChannelStrategy(QObject *parent = nullptr);
    void setBroker(QSharedPointer<IBroker> broker);
    void onNewTrade(QSharedPointer<NewTradeReport> newTrade);

private:
    QSharedPointer<IBroker> m_broker;
};

#endif // CHANNELSTRATEGY_H
