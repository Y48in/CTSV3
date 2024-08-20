#ifndef MANAGER_H
#define MANAGER_H

#include <QObject>
#include <QHash>
#include <QSharedPointer>

#include "BrokerType.h"
#include "BrokerEnvironment.h"
#include "MarketType.h"
#include "IBroker.h"
#include "bingx.h"
#include "TradingPair.h"
#include "wavestrategy.h"
#include "ITradeModule.h"
#include <QHashIterator>

class Manager : public QObject
{
    Q_OBJECT
public:
    explicit Manager(QObject *parent = nullptr);

signals:

public slots:
    void enableWaveStrategy(BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair);

private slots:
    // void handleBrokerNewTrade(BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, QSharedPointer<NewTradeReport> newTradeReport);

private:
    void initializeBrokers();
    QHash<BrokerType::BrokerTypeEnum, QSharedPointer<IBroker> > brokers;
    QSharedPointer<BingX> bingX;
    QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QHash<TradingPair, QSharedPointer<WaveStrategy> > > > > activeWaveStrategies;
    QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QHash<TradingPair, QSet<QWeakPointer<ITradeModule> > > > > > tradeSubscriptions;
};

#endif // MANAGER_H
