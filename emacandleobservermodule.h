#ifndef EMACANDLEOBSERVERMODULE_H
#define EMACANDLEOBSERVERMODULE_H

#include "ICandleObserverModule.h"

class EMACandleObserverModule : public ICandleObserverModule
{
public:
    EMACandleObserverModule();

    // ICandleObserverModule interface
public:
    CandleObserverModuleType::CandleObserverModuleTypeEnum moduleType() const;
    void setCandleSource(QMap<QDateTime, CandleData> *candleSource);
    void onNewLastCandle();
    void onFirstEntryRemoved(QDateTime candleTime, CandleData removedCandle);
};

#endif // EMACANDLEOBSERVERMODULE_H
