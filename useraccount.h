#ifndef USERACCOUNT_H
#define USERACCOUNT_H

#include <QObject>
#include <QHash>
#include <QHashIterator>

#include "UserAccountCredentials.h"
#include "strategyrouter.h"
#include "marketselector.h"
#include "IBroker.h"
#include "brokeraccountbase.h"

class UserAccount : public QObject
{
    Q_OBJECT
public:
    explicit UserAccount(QObject *parent = nullptr);

    void setBrokersSptr(QSharedPointer<QHash<BrokerType::BrokerTypeEnum, QSharedPointer<IBroker> > > brokersSptr);

    UserAccountCredentials credentials() const;
    void setCredentials(const UserAccountCredentials &newCredentials);

    QSharedPointer<StrategyRouter> strategyRouter();
    QSharedPointer<MarketSelector> marketSelector();

    void addBrokerAccount(BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials);
    QSharedPointer<BrokerAccountBase> brokerAccount(BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials);

signals:

private:
    UserAccountCredentials m_credentials;
    QSharedPointer<StrategyRouter> m_strategyRouter {new StrategyRouter};
    QSharedPointer<MarketSelector> m_marketSelector {new MarketSelector};

    QWeakPointer<QHash<BrokerType::BrokerTypeEnum, QSharedPointer<IBroker> > > m_brokers;
    QHash<BrokerType::BrokerTypeEnum, QHash<BrokerEnvironment::BrokerEnvironmentEnum, QHash<BrokerAccountCredentials, QSharedPointer<BrokerAccountBase> > > > brokerAccounts;
};

#endif // USERACCOUNT_H
