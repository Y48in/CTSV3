#ifndef CANDLESTICKAMODULEMANAGER_H
#define CANDLESTICKAMODULEMANAGER_H

#include "ICandleObserverModule.h"
#include "ICandleStickaModule.h"

class CandleStickaModuleManager : public ICandleObserverModule
{
public:
    CandleStickaModuleManager();

    // ICandleObserverModule interface
public:
    CandleObserverModuleType::CandleObserverModuleTypeEnum moduleType() const;
    void setCandleSource(QMap<QDateTime, CandleData> *candleSource);
    void onNewLastCandle();
    void onFirstEntryRemoved(QDateTime candleTime, CandleData removedCandle);

    void setModule(CandleStickaModuleType::CandleStickaModuleTypeEnum moduleType, QSharedPointer<ICandleStickaModule> moduleSptr);
    QSharedPointer<ICandleStickaModule> getModule(CandleStickaModuleType::CandleStickaModuleTypeEnum moduleType) const;

private:
    QMap<QDateTime, CandleData> *m_candleSource;

    QHash<CandleStickaModuleType::CandleStickaModuleTypeEnum, QSharedPointer<ICandleStickaModule> > m_modules;
};

#endif // CANDLESTICKAMODULEMANAGER_H
