#ifndef ICANDLEMODULE_H
#define ICANDLEMODULE_H

#include "CandleData.h"
#include "TimeFrame.h"

class ICandleModule
{
public:
    virtual ~ICandleModule(){}

    virtual QSet<TimeFrame::TimeFrameEnum> requiredCandleSubscriptionTimeFrames() = 0;
    virtual void onNewCandle(TimeFrame::TimeFrameEnum timeFrame, QSharedPointer<CandleData> newCandleDataReport) = 0;
};

#endif // ICANDLEMODULE_H
