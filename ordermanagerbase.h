#ifndef ORDERMANAGERBASE_H
#define ORDERMANAGERBASE_H

#include <QObject>

// #include "IBroker.h"
#include "BrokerEnvironment.h"
#include "BrokerAccountCredentials.h"
#include "TradingPair.h"

class OrderManagerBase : public QObject
{
    Q_OBJECT
public:
    explicit OrderManagerBase(QObject *parent = nullptr);

    // virtual void setBroker(QSharedPointer<IBroker> broker) = 0;

    virtual void placeMarketBuyOrder(BrokerEnvironment::BrokerEnvironmentEnum environment, const BrokerAccountCredentials &credentials, const TradingPair &pair, double quoteQuantity) = 0;
    virtual void placeMarketSellOrder(BrokerEnvironment::BrokerEnvironmentEnum environment, const BrokerAccountCredentials &credentials, const TradingPair &pair, double baseQuantity) = 0;

signals:
};
Q_DECLARE_INTERFACE(OrderManagerBase, "OrderManagerBase")

#endif // ORDERMANAGERBASE_H
