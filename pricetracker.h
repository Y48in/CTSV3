#ifndef PRICETRACKER_H
#define PRICETRACKER_H

#include <QObject>
#include <QHash>

#include "TradingPair.h"

class PriceTracker : public QObject
{
    Q_OBJECT
public:
    explicit PriceTracker(QObject *parent = nullptr);

    void setNewPrice(const TradingPair &pair, double price);
    bool hasPrice(const TradingPair &pair) const;
    double price(const TradingPair &pair) const;
    double oldPrice(const TradingPair &pair) const;

signals:
    void newPriceSet(const TradingPair &pair, double price);
    void newPriceAdded(const TradingPair &pair);

private:
    QHash<TradingPair, double> newPrices;
    QHash<TradingPair, double> oldPrices;
};

#endif // PRICETRACKER_H
