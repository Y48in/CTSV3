#ifndef ICANDLEMODULE_H
#define ICANDLEMODULE_H

#include "CandleData.h"
#include "Timeframe.h"

class ICandleModule
{
public:
    virtual ~ICandleModule(){}

    virtual QSet<Timeframe::TimeframeEnum> requiredCandleSubscriptionTimeframes() = 0;
    virtual void onNewCandle(Timeframe::TimeframeEnum timeframe, QSharedPointer<CandleData> newCandleDataReport) = 0;
};

#endif // ICANDLEMODULE_H
