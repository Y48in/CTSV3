#ifndef MANAGER_H
#define MANAGER_H

#include <QObject>
#include <QHash>
#include <QSharedPointer>
#include <QHashIterator>
#include <QWeakPointer>

#include "BrokerType.h"
#include "BrokerEnvironment.h"
#include "IPriceModule.h"
#include "ICandleModule.h"
#include "MarketType.h"
#include "TradingPair.h"
#include "StrategyType.h"
#include "pricetracker.h"
#include "strategymodulebase.h"
#include "IBroker.h"
#include "bingx.h"
#include "ITradeModule.h"
#include "strategyplug.h"
#include "UserAccountCredentials.h"
#include "useraccount.h"
#include "weightedaveragepricetracker.h"

class Manager : public QObject
{
    Q_OBJECT
public:
    explicit Manager(QObject *parent = nullptr);

    QHash<UserAccountCredentials, QSharedPointer<UserAccount> > &userAccounts();
    QSharedPointer<UserAccount> userAccount(UserAccountCredentials credentials);

signals:

public slots:
    void enableStrategy(StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair);
    void removeStrategy(StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair);
    void addUserAccount(UserAccountCredentials credentials);
    void addUserStrategySubscription(UserAccountCredentials credentials, StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair);
    void removeUserStrategySubscription(UserAccountCredentials credentials, StrategyType::StrategyTypeEnum strategyType, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair);
    void enableTradeBasedPriceModule(BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair);

private slots:

private:
    void initializeBrokers();
    QSharedPointer<BingX> bingX {BingX::instance()};

    QHash<BrokerType::BrokerTypeEnum, QSharedPointer<IBroker> > brokers;
    QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QHash<TradingPair, QSet<ITradeModule *> > > > > tradeSubscriptions;
    QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QHash<TradingPair, QHash<Timeframe::TimeframeEnum, QSet<ICandleModule *> > > > > > candleSubscriptions;

    QHash<StrategyType::StrategyTypeEnum, QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QHash<TradingPair, QSharedPointer<StrategyModuleBase> > > > > > activeStrategies;
    QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QHash<TradingPair, QSet<IPriceModule *> > > > > priceSubscriptions;
    QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QHash<TradingPair, QSharedPointer<WeightedAveragePriceTracker> > > > > tradeBasedPriceModules;
    QHash<StrategyType::StrategyTypeEnum, QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QHash<TradingPair, QSharedPointer<StrategyPlug> > > > > > strategyPlugs;

    QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<BrokerAccountCredentials, UserAccountCredentials> > > brokerAccountToUserAccountHash;
    QHash<UserAccountCredentials, QSharedPointer<UserAccount> > m_userAccounts;
    QHash<StrategyType::StrategyTypeEnum, QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QHash<TradingPair, QSet<UserAccountCredentials> > > > > > plugResultSubscriptions;

    void initializePriceTrackers();
    QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QSharedPointer<PriceTracker> > > > priceTrackers;
};

#endif // MANAGER_H
