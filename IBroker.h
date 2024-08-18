#ifndef IBROKER_H
#define IBROKER_H

#include <QObject>

#include "BrokerType.h"
#include "BrokerEnvironment.h"
#include "MarketType.h"
#include "BrokerAccountCredentials.h"
#include "Currency.h"
#include "NewCandleReport.h"
#include "NewTradeReport.h"

class IBroker : public QObject
{
    Q_OBJECT
public:
    explicit IBroker(QObject *parent)
        : QObject{parent}
    {}
    virtual ~IBroker(){}

    virtual BrokerType::BrokerTypeEnum brokerType() const = 0;

signals:
    void spotBalanceChanged(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, Currency currency, double freeQuantity, double lockedQuantity);
    void newCandle(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, NewCandleReport newCandleReport);
    void newTrade(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, NewTradeReport newTradeReport);

public slots:
    virtual void openPrivateStream(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, MarketType::MarketTypeEnum market) = 0;
    virtual void subscribeTrades(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair) = 0;
    virtual void subscribeCandles(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID) = 0;
};

#endif // IBROKER_H
