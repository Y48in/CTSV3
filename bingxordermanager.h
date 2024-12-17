#ifndef BINGXORDERMANAGER_H
#define BINGXORDERMANAGER_H

#include <QObject>

#include "bingx.h"
#include "ordermanagerbase.h"

class BingXOrderManager : public OrderManagerBase
{
    Q_OBJECT
    Q_INTERFACES(OrderManagerBase)
public:
    explicit BingXOrderManager(QObject *parent = nullptr);

    // void setBroker(QSharedPointer<IBroker> broker);

    void placeMarketBuyOrder(BrokerEnvironment::BrokerEnvironmentEnum environment, const BrokerAccountCredentials &credentials, const TradingPair &pair, double quoteQuantity);
    void placeMarketSellOrder(BrokerEnvironment::BrokerEnvironmentEnum environment, const BrokerAccountCredentials &credentials, const TradingPair &pair, double baseQuantity);

signals:

private:
    QSharedPointer<BingX> m_broker {BingX::instance()};
};

#endif // BINGXORDERMANAGER_H
