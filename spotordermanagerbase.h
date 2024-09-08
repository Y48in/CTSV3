#ifndef SPOTORDERMANAGERBASE_H
#define SPOTORDERMANAGERBASE_H

#include <QObject>

#include "TradingPair.h"

class SpotOrderManagerBase : public QObject
{
    Q_OBJECT
public:
    explicit SpotOrderManagerBase(QObject *parent = nullptr);
    virtual ~SpotOrderManagerBase() {}

    virtual void placeMarketBuyOrder(TradingPair pair, double quoteQuantity) = 0;
    virtual void placeMarketSellOrder(TradingPair pair, double baseQuantity) = 0;

signals:

public slots:
    // TODO: should store buy/hold/sell marketPolicy for each trading pair, and call placeMarketBuyOrder, do nothing, and call placeMarketSellOrder respectively whenever new free balance arrives
    //       should default the marketPolicy for currencies that arrive to hold (do nothing)
    //       or better: do nothing if the trading pair is not in the market status list. this is the best (no new enums and clear-cut strategy)

    // TODO: should react to all aspects of Balance changes
    // void onPullOut(TradingPair pair);
    // void onInvest(TradingPair pair, double quoteQuantity);
};

#endif // SPOTORDERMANAGERBASE_H
