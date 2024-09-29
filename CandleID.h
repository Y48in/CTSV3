#ifndef CANDLEID_H
#define CANDLEID_H

#include "TradingPair.h"
#include "TimeFrame.h"
#include <QHash>

struct CandleID
{
    TradingPair tradingPair;
    TimeFrame::TimeFrameEnum timeFrame;

    bool operator==(const CandleID &other) const
    {
        return tradingPair == other.tradingPair
               && timeFrame == other.timeFrame;
    }
};
inline size_t qHash(const CandleID &key, size_t seed)
{
    return qHashMulti(seed, key.tradingPair, key.timeFrame);
}

#endif // CANDLEID_H
