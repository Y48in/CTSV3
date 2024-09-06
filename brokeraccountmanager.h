#ifndef BROKERACCOUNTMANAGER_H
#define BROKERACCOUNTMANAGER_H

#include <QObject>
#include <QWeakPointer>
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
#include "MarketEvaluation.h"
#include "IBroker.h"
#include "spotbalancemanager.h"
#include "spotmarketmanager.h"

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

    SpotMarketManager *spotMarketManager();

    void onNewPrice(MarketType::MarketTypeEnum market, TradingPair pair, double price);

    void onMarketPairEvaluationSet(MarketType::MarketTypeEnum market, TradingPair pair, MarketEvaluation evaluation);
    void onBalanceChanged(MarketType::MarketTypeEnum market, Currency currency, double freeQuantity, double lockedQuantity);

signals:

protected:
    QWeakPointer<IBroker> broker;

private:
    BrokerAccountCredentials m_credentials;
    BrokerType::BrokerTypeEnum m_brokerType;
    BrokerEnvironment::BrokerEnvironmentEnum m_environment;
    // --------------------------------------------------------------------------------------------------------------------------------------------------------------------------
    SpotBalanceManager spotBalanceManager;
    SpotMarketManager m_spotMarketManager {spotBalanceManager};
};

#endif // BROKERACCOUNTMANAGER_H
