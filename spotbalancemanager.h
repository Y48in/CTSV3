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
    double isInvestLimited(const Currency &baseCurrency);
    double investLimit(const Currency &basisQuoteCurrency, const Currency &baseCurrency);
    double investedQuantity(const Currency &currency);
    // Quantity that we can use to place orders with. means quantity of free currency subtracted by any pending block or pending consume amount
    double availableQuantity(const Currency &currency);
    double price(const Currency &baseCurrency, const Currency &quoteCurrency);

signals:
    void balanceAvailableChanged(Currency changedCurrency, double available);

public slots:

private:
    QHash<Currency, Balance> balances;
};

#endif // SPOTBALANCEMANAGER_H
