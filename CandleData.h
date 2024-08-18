#ifndef CANDLEDATA_H
#define CANDLEDATA_H

#include <QDateTime>

struct CandleData
{
    QDateTime candleOpenTime; // start time of candle. we omit end time because by contract, the end time is the moment before the next candle time in the current timeframe
    double openPrice;
    double closePrice;
    double highestPrice;
    double lowestPrice;
};

#endif // CANDLEDATA_H
