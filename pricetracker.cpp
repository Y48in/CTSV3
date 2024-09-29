#include "pricetracker.h"

PriceTracker::PriceTracker(QObject *parent)
    : QObject{parent}
{}

void PriceTracker::setNewPrice(const TradingPair &pair, double price)
{
    if(!newPrices.contains(pair))
    {
        newPrices.insert(pair, price);
        emit newPriceAdded(pair);
        emit newPriceSet(pair, price);
    }
    else
    {
        oldPrices[pair] = newPrices[pair];
        newPrices[pair] = price;
        emit newPriceSet(pair, price);
    }
}

bool PriceTracker::hasPrice(const TradingPair &pair) const
{
    return newPrices.contains(pair);
}

double PriceTracker::price(const TradingPair &pair) const
{
    return newPrices[pair];
}

double PriceTracker::oldPrice(const TradingPair &pair) const
{
    return oldPrices[pair];
}
