#ifndef USERACCOUNT_H
#define USERACCOUNT_H

#include <QObject>
#include <QHash>
#include <QHashIterator>

#include "UserAccountCredentials.h"
#include "pricetracker.h"
#include "strategyrouter.h"
#include "marketselector.h"
#include "IBroker.h"
#include "brokeraccountmanager.h"

class UserAccount : public QObject
{
    Q_OBJECT
public:
    explicit UserAccount(QObject *parent = nullptr);

    void setBrokersPtr(QHash<BrokerType::BrokerTypeEnum, QSharedPointer<IBroker> > *brokersSptr);
    void setPriceTrackersPtr(QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QSharedPointer<PriceTracker> > > > *priceTrackersPtr);

    UserAccountCredentials credentials() const;
    void setCredentials(const UserAccountCredentials &newCredentials);

    StrategyRouter &strategyRouter();
    MarketSelector &marketSelector();

    void addBrokerAccount(BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials);
    QSharedPointer<BrokerAccountManager> brokerAccount(BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials);

signals:
    void brokerAccountAdded(BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials);

private:
    UserAccountCredentials m_credentials;
    StrategyRouter m_strategyRouter;
    MarketSelector m_marketSelector;

    QHash<BrokerType::BrokerTypeEnum, QSharedPointer<IBroker> > *m_brokers;
    QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<MarketType::MarketTypeEnum, QSharedPointer<PriceTracker> > > > *m_priceTrackers;
    QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<BrokerAccountCredentials, QSharedPointer<BrokerAccountManager> > > > brokerAccounts;
};

#endif // USERACCOUNT_H
