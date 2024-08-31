#ifndef SPOTBALANCEMANAGER_H
#define SPOTBALANCEMANAGER_H

#include <QObject>
#include <QHash>

#include "Currency.h"
#include "Balance.h"

class SpotBalanceManager : public QObject
{
    Q_OBJECT
public:
    explicit SpotBalanceManager(QObject *parent = nullptr);
    // return value is the permitted quote currency amount to be invested in the base currency's market
    // this class should consider all Balance fields to calculate limit
    // pending fields are calculated for both ends as invested amount
    double investLimitTotal(const Currency &basisQuoteCurrency, const Currency &baseCurrency);
    double investLimitPerAttempt(const Currency &basisQuoteCurrency, const Currency &baseCurrency);
    double investedQuantity(const Currency &basisQuoteCurrency, const Currency &baseCurrency);
    // quantity of free currency
    double availableQuantity(const Currency &currency);

signals:

public slots:

private:
    QHash<Currency, Balance> balances;
};

#endif // SPOTBALANCEMANAGER_H
