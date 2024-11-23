#ifndef ICANDLEHISTORYDIGEST_H
#define ICANDLEHISTORYDIGEST_H

#include <QMap>
#include <QDateTime>

#include "CandleID.h"
#include "CandleData.h"

class ICandleHistoryDigest
{
public:
    virtual ~ICandleHistoryDigest() {}
    virtual void candleHistoryDataReceived(CandleID candleID, QMap<QDateTime, CandleData> data) = 0;
};

#endif // ICANDLEHISTORYDIGEST_H
