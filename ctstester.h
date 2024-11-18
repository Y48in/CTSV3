#ifndef CTSTESTER_H
#define CTSTESTER_H

#include <QObject>
#include <QDebug>
#include <QtGlobal>
#include <QScopedPointer>

#include "manager.h"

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
    QScopedPointer<Manager> m_manager {new Manager};
};

#endif // CTSTESTER_H
