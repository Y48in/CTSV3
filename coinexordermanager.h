#ifndef COINEXORDERMANAGER_H
#define COINEXORDERMANAGER_H

#include "coinex.h"
#include "ordermanagerbase.h"

class CoinExOrderManager : public OrderManagerBase
{
    Q_OBJECT
    Q_INTERFACES(OrderManagerBase)
public:
    explicit CoinExOrderManager(QObject *parent = nullptr);

    void placeMarketBuyOrder(BrokerEnvironment::BrokerEnvironmentEnum environment, const BrokerAccountCredentials &credentials, const TradingPair &pair, double quoteQuantity);
    void placeMarketSellOrder(BrokerEnvironment::BrokerEnvironmentEnum environment, const BrokerAccountCredentials &credentials, const TradingPair &pair, double baseQuantity);

signals:

private:
    QSharedPointer<CoinEx> m_broker {CoinEx::instance()};
};

#endif // COINEXORDERMANAGER_H
