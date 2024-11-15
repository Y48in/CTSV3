#ifndef BROKERACCOUNTMANAGER_H
#define BROKERACCOUNTMANAGER_H

#include <QObject>
#include <QSharedPointer>
#include <QMap>
#include <QMutableMapIterator>
#include <QHash>
#include <QSharedPointer>
#include <QList>
#include <QSet>

#include "BrokerAccountCredentials.h"
#include "BrokerType.h"
#include "BrokerEnvironment.h"
#include "MarketType.h"
#include "TradingPair.h"
#include "IBroker.h"
#include "ordermanagerbase.h"
#include "pricetracker.h"
#include "spotbalancemanager.h"
#include "spotmarketmanager.h"
#include "StrategyType.h"
#include "profitplan.h"

// every currency that is input to this MUST have a USDT pair with it first, and only then it can also pair with other currencies
class BrokerAccountManager : public QObject
{
    Q_OBJECT
public:
    explicit BrokerAccountManager(QObject *parent = nullptr);
    virtual ~BrokerAccountManager() {}

    BrokerAccountCredentials credentials() const;
    void setCredentials(const BrokerAccountCredentials &newCredentials);

    BrokerType::BrokerTypeEnum brokerType() const;
    void setBrokerType(const BrokerType::BrokerTypeEnum &newBrokerType);

    BrokerEnvironment::BrokerEnvironmentEnum environment() const;
    void setEnvironment(const BrokerEnvironment::BrokerEnvironmentEnum &newEnvironment);

    void setBrokerObject(QSharedPointer<IBroker> brokerSptr);
    void setPriceTrackers(QHash<MarketType::MarketTypeEnum, QSharedPointer<PriceTracker> > priceTrackers);

    SpotMarketManager *spotMarketManager();
    SpotBalanceManager *spotBalanceManager();

    void onMarketPairProfitPlanSet(StrategyType::StrategyTypeEnum strategyType, MarketType::MarketTypeEnum market, TradingPair pair, QSharedPointer<ProfitPlan> profitPlan);
    void onStrategySubscriptionStatusChanged(StrategyType::StrategyTypeEnum strategyType, MarketType::MarketTypeEnum market, TradingPair pair, bool subscribed);
    void onStrategyInitializationStatusChanged(StrategyType::StrategyTypeEnum strategyType, MarketType::MarketTypeEnum market, TradingPair pair, bool strategyInitialized);
    void onSpotBalanceChanged(Currency currency, SpotCurrencyBalanceStatus newBalance);
    void onSpotBalancesFetched(QHash<Currency, SpotCurrencyBalanceStatus> balances);

signals:

protected:
    QSharedPointer<IBroker> broker;
    QHash<MarketType::MarketTypeEnum, QSharedPointer<PriceTracker> > m_priceTrackers;

private:
    BrokerAccountCredentials m_credentials;
    BrokerType::BrokerTypeEnum m_brokerType;
    BrokerEnvironment::BrokerEnvironmentEnum m_environment;
    // --------------------------------------------------------------------------------------------------------------------------------------------------------------------------
    SpotBalanceManager m_spotBalanceManager;
    SpotMarketManager m_spotMarketManager {m_spotBalanceManager};
    QSharedPointer<OrderManagerBase> orderManager;
};

#endif // BROKERACCOUNTMANAGER_H
