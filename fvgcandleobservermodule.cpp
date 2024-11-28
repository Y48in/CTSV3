#include "fvgcandleobservermodule.h"

FVGCandleObserverModule::FVGCandleObserverModule() {}


CandleObserverModuleType::CandleObserverModuleTypeEnum FVGCandleObserverModule::moduleType() const
{
    return CandleObserverModuleType::FVG;
}

void FVGCandleObserverModule::setCandleSource(QMap<QDateTime, CandleData> *candleSource)
{
    m_candleSource = candleSource;
    findAllFVGsInSource();
}

void FVGCandleObserverModule::onNewLastCandle()
{
    if(m_candleSource->size() < 3)
        return;
    auto i = std::prev(m_candleSource->cend(), 1);
    const auto &thirdCandleTime = i.key();
    const auto &thirdCandle = i.value();

    const auto &secondCandle = *std::prev(i, 1);
    const auto &firstCandle = *std::prev(i, 2);

    if(thirdCandle.lowestPrice > firstCandle.highestPrice)
    {
        m_greenLevels.insert(firstCandle.highestPrice, FVGLevel {firstCandle.highestPrice, thirdCandle.lowestPrice});
    }
    if(thirdCandle.highestPrice < firstCandle.lowestPrice)
    {
        m_redLevels.insert(firstCandle.lowestPrice, FVGLevel {thirdCandle.highestPrice, firstCandle.lowestPrice});
    }

    while(!m_greenLevels.isEmpty() && thirdCandle.closePrice < m_greenLevels.lastKey())
    {
        m_greenLevels.erase(std::prev(m_greenLevels.cend(), 1));
    }
    while(!m_redLevels.isEmpty() && thirdCandle.closePrice > m_redLevels.firstKey())
    {
        m_redLevels.erase(m_redLevels.cbegin());
    }
}

void FVGCandleObserverModule::onFirstEntryRemoved(QDateTime candleTime, CandleData removedCandle)
{
}

const QMap<ReliableDouble, FVGCandleObserverModule::FVGLevel> &FVGCandleObserverModule::greenLevels() const
{
    return m_greenLevels;
}

const QMap<ReliableDouble, FVGCandleObserverModule::FVGLevel> &FVGCandleObserverModule::redLevels() const
{
    return m_redLevels;
}

void FVGCandleObserverModule::findAllFVGsInSource()
{
    if(m_candleSource->size() < 3)
        return;
    for(auto i = std::next(m_candleSource->cbegin(), 2), end = m_candleSource->cend(); i != end; ++i)
    {
        const auto &thirdCandleTime = i.key();
        const auto &thirdCandle = i.value();

        const auto &secondCandle = *std::prev(i, 1);
        const auto &firstCandle = *std::prev(i, 2);

        if(thirdCandle.lowestPrice > firstCandle.highestPrice)
        {
            m_greenLevels.insert(firstCandle.highestPrice, FVGLevel {firstCandle.highestPrice, thirdCandle.lowestPrice});
        }
        if(thirdCandle.highestPrice < firstCandle.lowestPrice)
        {
            m_redLevels.insert(firstCandle.lowestPrice, FVGLevel {thirdCandle.highestPrice, firstCandle.lowestPrice});
        }

        while(!m_greenLevels.isEmpty() && thirdCandle.closePrice < m_greenLevels.lastKey())
        {
            m_greenLevels.erase(std::prev(m_greenLevels.cend(), 1));
        }
        while(!m_redLevels.isEmpty() && thirdCandle.closePrice > m_redLevels.firstKey())
        {
            m_redLevels.erase(m_redLevels.cbegin());
        }
    }
}
