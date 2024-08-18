#ifndef NEWCANDLEREPORT_H
#define NEWCANDLEREPORT_H

#include "CandleID.h"
#include "CandleData.h"

struct NewCandleReport
{
    CandleID candleID;
    CandleData candleData;
};

#endif // NEWCANDLEREPORT_H
