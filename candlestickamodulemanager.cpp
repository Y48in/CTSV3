#include "candlestickamodulemanager.h"

CandleStickaModuleManager::CandleStickaModuleManager() {}


CandleObserverModuleType::CandleObserverModuleTypeEnum CandleStickaModuleManager::moduleType() const
{
    return CandleObserverModuleType::CandleStickaModuleManager;
}

void CandleStickaModuleManager::setCandleSource(QMap<QDateTime, CandleData> *candleSource)
{
    m_candleSource = candleSource;
}

void CandleStickaModuleManager::onNewLastCandle()
{
    for(auto i = m_modules.cbegin(), end = m_modules.cend(); i != end; ++i)
    {
        const auto &moduleType = i.key();
        auto &moduleSptr = i.value();
        moduleSptr->checkPattern(*m_candleSource);
    }
}

void CandleStickaModuleManager::onFirstEntryRemoved(QDateTime candleTime, CandleData removedCandle)
{
    for(auto i = m_modules.cbegin(), end = m_modules.cend(); i != end; ++i)
    {
        const auto &moduleType = i.key();
        auto &moduleSptr = i.value();
        moduleSptr->checkPattern(*m_candleSource);
    }
}

void CandleStickaModuleManager::setModule(CandleStickaModuleType::CandleStickaModuleTypeEnum moduleType, QSharedPointer<ICandleStickaModule> moduleSptr)
{
    m_modules[moduleType] = moduleSptr;
}

QSharedPointer<ICandleStickaModule> CandleStickaModuleManager::getModule(CandleStickaModuleType::CandleStickaModuleTypeEnum moduleType) const
{
    return m_modules[moduleType];
}
