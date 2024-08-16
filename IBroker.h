#ifndef IBROKER_H
#define IBROKER_H

#include <QObject>

#include "BrokerType.h"
#include "BrokerEnvironment.h"
#include "BrokerAccountCredentials.h"
#include "MarketType.h"
#include "Currency.h"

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

public slots:
    virtual void openPrivateStream(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, MarketType::MarketTypeEnum market) = 0;
};

#endif // IBROKER_H
