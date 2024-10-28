#ifndef CANDLEID_H
#define CANDLEID_H

#include "TradingPair.h"
#include "Timeframe.h"
#include <QHash>

struct CandleID
{
    TradingPair tradingPair;
    Timeframe::TimeframeEnum timeframe;

    bool operator==(const CandleID &other) const
    {
        return tradingPair == other.tradingPair
               && timeframe == other.timeframe;
    }
};
inline size_t qHash(const CandleID &key, size_t seed)
{
    return qHashMulti(seed, key.tradingPair, key.timeframe);
}

#endif // CANDLEID_H
