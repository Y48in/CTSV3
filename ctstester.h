#ifndef CTSTESTER_H
#define CTSTESTER_H

#include <QObject>
#include <QDebug>

#include "spotbalancemanager.h"
#include "spotmarketmanager.h"

class CTSTester : public QObject
{
    Q_OBJECT
public:
    explicit CTSTester(QObject *parent = nullptr);

    void testSpotMarketManagerMultiPairSamePriorityAllInAllOut();

signals:

private:
    QSharedPointer<PriceTracker> priceTracker {new PriceTracker};
    SpotBalanceManager spotBalanceManager;
    SpotMarketManager spotMarketManager {spotBalanceManager};
};

#endif // CTSTESTER_H
