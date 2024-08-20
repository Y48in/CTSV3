#ifndef CANDLEDATA_H
#define CANDLEDATA_H

#include <QDateTime>

struct CandleData
{
    // start time of candle. we omit end time because by contract, the end time is the moment before the next candle time in the current timeframe
    QDateTime candleOpenTime;
    double openPrice;
    double closePrice;
    double highestPrice;
    double lowestPrice;
    // base currency traded volume during this candle
    double baseVolume;
    double quoteVolume;
};

#endif // CANDLEDATA_H
