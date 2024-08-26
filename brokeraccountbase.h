#ifndef BROKERACCOUNTBASE_H
#define BROKERACCOUNTBASE_H

#include "BrokerAccountCredentials.h"
#include "BrokerType.h"
#include "BrokerEnvironment.h"
#include "MarketType.h"
#include "TradingPair.h"
#include "MarketEvaluation.h"
#include "IBroker.h"

class BrokerAccountBase
{
public:
    explicit BrokerAccountBase();
    virtual ~BrokerAccountBase() {}

    BrokerAccountCredentials credentials() const;
    void setCredentials(const BrokerAccountCredentials &newCredentials);

    BrokerType::BrokerTypeEnum brokerType() const;
    void setBrokerType(const BrokerType::BrokerTypeEnum &newBrokerType);

    BrokerEnvironment::BrokerEnvironmentEnum environment() const;
    void setEnvironment(const BrokerEnvironment::BrokerEnvironmentEnum &newEnvironment);

    virtual void setBrokerObject(QSharedPointer<IBroker> brokerSptr) = 0;
    virtual void onMarketPairEvaluationSet(MarketType::MarketTypeEnum market, TradingPair pair, MarketEvaluation evaluation) = 0;

signals:

private:
    BrokerAccountCredentials m_credentials;
    BrokerType::BrokerTypeEnum m_brokerType;
    BrokerEnvironment::BrokerEnvironmentEnum m_environment;
};

#endif // BROKERACCOUNTBASE_H
