#ifndef ICANDLEMODULE_H
#define ICANDLEMODULE_H

#include "CandleData.h"
#include "Timeframe.h"
#include "ICandleHistoryDigest.h"

class ICandleModule : public ICandleHistoryDigest
{
public:
    virtual ~ICandleModule(){}

    virtual QSet<Timeframe::TimeframeEnum> requiredCandleSubscriptionTimeframes() = 0;
    virtual void onNewCandle(Timeframe::TimeframeEnum timeframe, QSharedPointer<CandleData> newCandleDataReport) = 0;
    virtual void setCandleRequestCallback(std::function<void(Timeframe::TimeframeEnum,QDateTime,QDateTime)> func) = 0;
    virtual void setCandleDataRequestBatchMax(quint32 maxBatchCount) = 0;
};

#endif // ICANDLEMODULE_H
