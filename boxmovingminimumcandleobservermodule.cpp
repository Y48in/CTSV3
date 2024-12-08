#include "boxmovingminimumcandleobservermodule.h"

BoxMovingMinimumCandleObserverModule::BoxMovingMinimumCandleObserverModule() {}


CandleObserverModuleType::CandleObserverModuleTypeEnum BoxMovingMinimumCandleObserverModule::moduleType() const
{
    return CandleObserverModuleType::BoxMovingMinimum;
}

void BoxMovingMinimumCandleObserverModule::setCandleSource(QMap<QDateTime, CandleData> *candleSource)
{
    m_candleSource = candleSource;
}

void BoxMovingMinimumCandleObserverModule::onNewLastCandle()
{
    for(auto i = m_boxes.begin(), end = m_boxes.end(); i != end; ++i)
    {
        const auto &boxLength = i.key();
        auto &boxData = i.value();
        if(m_candleSource->size() < 2*boxLength-1)
            continue;
        double minValue;
        double maxValue;
        auto calculateMinMax = [&](QMap<QDateTime, CandleData>::const_iterator it, QMap<QDateTime, CandleData>::const_iterator end) {
            minValue = end->lowestPrice;
            maxValue = end->highestPrice;
            while(it != end)
            {
                if(it->highestPrice > maxValue)
                    maxValue = it->highestPrice;
                if(it->lowestPrice < minValue)
                    minValue = it->lowestPrice;
                ++it;
            }
            return QPair<ReliableDouble, ReliableDouble>(minValue, maxValue);
        };
        auto minMax = calculateMinMax(std::prev(m_candleSource->cend(), 2*boxLength-1), std::prev(m_candleSource->cend(), 1));
        const auto &minimumValue = minMax.first;
        const auto &targetCandle = std::prev(m_candleSource->cend(), boxLength);
        if(qFuzzyCompare(targetCandle->lowestPrice, minimumValue))
            boxData.levels.insert(targetCandle->lowestPrice);
        while(boxData.levels.size() > boxData.maxLevels)
            boxData.levels.erase(boxData.levels.cbegin());
    }
}

void BoxMovingMinimumCandleObserverModule::onFirstEntryRemoved(QDateTime candleTime, CandleData removedCandle)
{
}

void BoxMovingMinimumCandleObserverModule::addBox(quint32 boxLength)
{
    m_boxes.insert(boxLength, BoxBox{});
}

void BoxMovingMinimumCandleObserverModule::removeBox(quint32 boxLength)
{
    m_boxes.remove(boxLength);
}

void BoxMovingMinimumCandleObserverModule::clearLevels(quint32 boxLength)
{
    if(!m_boxes.contains(boxLength))
        return;
    m_boxes[boxLength].levels.clear();
}

std::set<ReliableDouble> BoxMovingMinimumCandleObserverModule::levels(quint32 boxLength) const
{
    if(!m_boxes.contains(boxLength))
        return std::set<ReliableDouble>();
    return m_boxes[boxLength].levels;
}

bool BoxMovingMinimumCandleObserverModule::hasLevels(quint32 boxLength) const
{
    if(!m_boxes.contains(boxLength))
        return false;
    return !m_boxes[boxLength].levels.empty();
}

double BoxMovingMinimumCandleObserverModule::lastLevel(quint32 boxLength) const
{
    if(!hasLevels(boxLength))
        return 0;
    return *std::prev(m_boxes[boxLength].levels.cend(), 1);
}
