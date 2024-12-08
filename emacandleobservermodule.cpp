#include "emacandleobservermodule.h"

EMACandleObserverModule::EMACandleObserverModule() {}


CandleObserverModuleType::CandleObserverModuleTypeEnum EMACandleObserverModule::moduleType() const
{
}

void EMACandleObserverModule::setCandleSource(QMap<QDateTime, CandleData> *candleSource)
{
}

void EMACandleObserverModule::onNewLastCandle()
{
}

void EMACandleObserverModule::onFirstEntryRemoved(QDateTime candleTime, CandleData removedCandle)
{
}
