#include "pivotobserver.h"

PivotObserver::PivotObserver(Timeframe::TimeframeEnum timeframe, QObject *parent)
    : QObject{parent}
    , m_timeframe {timeframe}
{
    dataFetchTimer.setInterval(10000);
    QObject::connect(&dataFetchTimer, &QTimer::timeout, this, &PivotObserver::requestMissingCandleData);
    dataFetchTimer.start();
    QTimer::singleShot(0, this, [&]() {
        requestMissingCandleData();
    });
}

void PivotObserver::setCandleData(QMap<QDateTime, CandleData> data)
{
    if(data.isEmpty())
    {
        m_totalWorkingCandleCount -= m_batchFetchCandleCount;
        requestMissingCandleData();
        setIsInitialized(false);
        return;
    }
    if(m_isFirstSuccessfulFetch)
    {
        if(data.size() < m_batchFetchCandleCount)
            m_totalWorkingCandleCount -= m_batchFetchCandleCount-data.size();
        m_isFirstSuccessfulFetch = false;
    }
    for(auto i = data.cbegin(), end = data.cend(); i != end; ++i)
    {
        const auto &candleOpenTime = i.key();
        const auto &candleData = i.value();
        if(m_observerData.contains(candleOpenTime))
            continue;
        ObserverData dataToPush;
        dataToPush.pricePoint = getPricePoint(candleData, CandlePricePointCalculationMethod::Close);
        dataToPush.candleData = candleData;
        m_observerData.insert(candleOpenTime, dataToPush);
        processLastCandleData();
        if(candleData.highestPrice > m_allTimeHighInProbedCandles)
            m_allTimeHighInProbedCandles = candleData.highestPrice;
    }
    while(m_observerData.size() > m_totalWorkingCandleCount)
    {
        removeFirstEntry();
    }
    if(m_observerData.isEmpty())
        return;
    if(m_observerData.lastKey().msecsTo(QDateTime::currentDateTime()) < Timeframe::getCandleIntervalMS(m_timeframe))
    {
        lastOpenCandleValid = false;
        dataFetchTimer.stop();
        setIsInitialized(true);
        // for(auto i = resistanceLevels.cbegin(), end = resistanceLevels.cend(); i != end; ++i)
        // {
        //     const auto &priceLevel = i.key();
        //     const auto &details = i.value();
        //     qDebug() << "resistance level at:" << priceLevel;
        //     qDebug() << "last trigger time:" << details.lastCandleTime;
        //     qDebug() << "Other times:";
        //     for(const auto &triggerTime : std::as_const(details.correspondingCandleTimes))
        //         if(triggerTime != details.lastCandleTime)
        //             qDebug() << triggerTime;
        // }
        // for(auto i = supportLevels.cbegin(), end = supportLevels.cend(); i != end; ++i)
        // {
        //     const auto &priceLevel = i.key();
        //     const auto &details = i.value();
        //     qDebug() << "support level at:" << priceLevel;
        //     qDebug() << "last trigger time:" << details.lastCandleTime;
        //     qDebug() << "Other times:";
        //     for(const auto &triggerTime : std::as_const(details.correspondingCandleTimes))
        //         if(triggerTime != details.lastCandleTime)
        //             qDebug() << triggerTime;
        // }
    }
    else
    {
        requestMissingCandleData();
        setIsInitialized(false);
    }
}

bool PivotObserver::addNewCandle(const QDateTime &candleOpenTime, const CandleData &candleData)
{
    if(!isInitialized())
        return false;

    const auto &lastDateTime = m_observerData.lastKey();
    qint64 thisIntervalMS = lastDateTime.msecsTo(candleOpenTime);
    if(thisIntervalMS < 0)
    {
        // do not touch older closed candles
    }
    else if(thisIntervalMS < 0.5*Timeframe::getCandleIntervalMS(m_timeframe))
    {
        // we only insert closed candles, so the last candle is also assumed to be an older closed candle for us and we do not touch it
    }
    else if(thisIntervalMS < 1.5*Timeframe::getCandleIntervalMS(m_timeframe))
    {
        lastOpenCandleData = candleData;
        if(!lastOpenCandleValid)
        {
            lastOpenCandleTime = candleOpenTime;
            lastOpenCandleValid = true;
        }
    }
    else if(thisIntervalMS < 2.5*Timeframe::getCandleIntervalMS(m_timeframe))
    {
        if(!lastOpenCandleValid)
        {
            dataFetchTimer.start();
            requestMissingCandleData();
            setIsInitialized(false);
            return false;
        }
        else
        {
            ObserverData dataToPush;
            dataToPush.pricePoint = getPricePoint(lastOpenCandleData, CandlePricePointCalculationMethod::Close);
            dataToPush.candleData = lastOpenCandleData;
            m_observerData.insert(lastOpenCandleTime, dataToPush);
            removeFirstEntry();
            processLastCandleData();
            lastOpenCandleData = candleData;
            lastOpenCandleTime = candleOpenTime;
        }
    }
    // if interval is 3 candles or more away, it means that a candle is missed in between. fetch data again
    else
    {
        dataFetchTimer.start();
        requestMissingCandleData();
        setIsInitialized(false);
        return false;
    }
    return true;
}

double PivotObserver::getPricePoint(const CandleData &candleData, CandlePricePointCalculationMethod::CandlePricePointCalculationMethodEnum calculationMethod) const
{
    switch (calculationMethod) {
    case CandlePricePointCalculationMethod::Open: return candleData.openPrice;
    case CandlePricePointCalculationMethod::Close: return candleData.closePrice;
    case CandlePricePointCalculationMethod::HLC3: return (candleData.highestPrice + candleData.lowestPrice + candleData.closePrice)/3;
    default: return 0;
    }
}

bool PivotObserver::isInitialized() const
{
    return m_isInitialized;
}

void PivotObserver::setIsInitialized(bool newIsInitialized)
{
    if(m_isInitialized == newIsInitialized)
        return;
    m_isInitialized = newIsInitialized;
    if(m_isInitialized)
        emit initialized();
}

bool PivotObserver::hasUpperResistance() const
{
    return !resistanceLevels.isEmpty();
}

double PivotObserver::upperResistanceMiddleValue() const
{
    if(resistanceLevels.isEmpty())
        return 0;
    return resistanceLevels.firstKey();
}

bool PivotObserver::hasLowerSupport() const
{
    return !supportLevels.isEmpty();
}

double PivotObserver::lowerSupportMiddleValue() const
{
    if(supportLevels.isEmpty())
        return 0;
    return supportLevels.lastKey();
}

void PivotObserver::requestMissingCandleData()
{
    QDateTime startTime;
    QDateTime endTime;
    const auto &intervalMS = Timeframe::getCandleIntervalMS(m_timeframe);
    if(m_observerData.isEmpty())
    {
        startTime = QDateTime::currentDateTime().addMSecs(-intervalMS * m_totalWorkingCandleCount);
        endTime = startTime.addMSecs(intervalMS * m_batchFetchCandleCount);
    }
    else
    {
        startTime = m_observerData.lastKey();
        endTime = std::min(QDateTime::currentDateTime(), m_observerData.lastKey().addMSecs(m_batchFetchCandleCount * Timeframe::getCandleIntervalMS(m_timeframe)));
    }
    emit requestCandleData(startTime, endTime);
}

void PivotObserver::processLastCandleData()
{
    auto calculateMinMax = [&](QMap<QDateTime, ObserverData>::const_iterator it, QMap<QDateTime, ObserverData>::const_iterator end) {
        double minValue = end->candleData.lowestPrice;
        double maxValue = end->candleData.highestPrice;
        while(it != end)
        {
            if(it->candleData.highestPrice > maxValue)
                maxValue = it->candleData.highestPrice;
            if(it->candleData.lowestPrice < minValue)
                minValue = it->candleData.lowestPrice;
            ++it;
        }
        return QPair<ReliableDouble, ReliableDouble>(minValue, maxValue);
    };
    auto insertLevel = [&](QMap<ReliableDouble, ResistanceSupportLevelDetails> &levelsHash, QHash<QDateTime, ReliableDouble> &timeToLevelsHash, QDateTime levelLastTriggerTime, const CandleData &lastCandle, bool isSupport) {
        ReliableDouble levelLastPrice;
        if(isSupport)
            levelLastPrice = (lastCandle.closePrice + lastCandle.lowestPrice)/2;
        else
            levelLastPrice = (lastCandle.closePrice + lastCandle.highestPrice)/2;
        auto insertNormally = [&]() {
            levelsHash[levelLastPrice].isSupport = isSupport;
            levelsHash[levelLastPrice].lastCandle = lastCandle;
            levelsHash[levelLastPrice].lastCandleTime = levelLastTriggerTime;
            levelsHash[levelLastPrice].correspondingCandleTimes.insert(levelLastTriggerTime);
            timeToLevelsHash.insert(levelLastTriggerTime, levelLastPrice);
        };
        if(levelsHash.isEmpty())
        {
            insertNormally();
            return;
        }
        // check if this level price is close enough to the nearest levels
        auto updateEntry = [&](QMap<ReliableDouble, ResistanceSupportLevelDetails>::iterator it) {
            // update old level with new one
            const auto &previousLastCandleTime = it->lastCandleTime;
            timeToLevelsHash.remove(previousLastCandleTime);
            auto &newLevelHashEntryRef = levelsHash[levelLastPrice];
            newLevelHashEntryRef.correspondingCandleTimes.unite(it->correspondingCandleTimes);
            newLevelHashEntryRef.isSupport = isSupport;
            newLevelHashEntryRef.lastCandle = lastCandle;
            newLevelHashEntryRef.lastCandleTime = levelLastTriggerTime;
            newLevelHashEntryRef.correspondingCandleTimes.insert(levelLastTriggerTime);
            levelsHash.remove(it.key());
            timeToLevelsHash.insert(levelLastTriggerTime, levelLastPrice);
        };
        auto upperElementIterator = levelsHash.upperBound(levelLastPrice);
        bool inserted {false};
        if(upperElementIterator != levelsHash.end())
        {
            // if(std::abs(levelLastPrice - upperElementIterator.key())/upperElementIterator.key() < m_identicalLevelsComparisonThreshold)
            // {
            //     updateEntry(upperElementIterator);
            //     inserted = true;
            // }
            if(isSupport)
            {
                if((lastCandle.lowestPrice < upperElementIterator->lastCandle.closePrice && lastCandle.lowestPrice > upperElementIterator->lastCandle.lowestPrice)
                    || (lastCandle.closePrice < upperElementIterator->lastCandle.closePrice && lastCandle.closePrice > upperElementIterator->lastCandle.lowestPrice)
                    || (lastCandle.lowestPrice < upperElementIterator->lastCandle.lowestPrice && lastCandle.closePrice > upperElementIterator->lastCandle.closePrice)
                    || std::abs(lastCandle.lowestPrice - upperElementIterator->lastCandle.lowestPrice)/upperElementIterator->lastCandle.lowestPrice < m_identicalLevelsComparisonThreshold
                    || std::abs(lastCandle.closePrice - upperElementIterator->lastCandle.closePrice)/upperElementIterator->lastCandle.closePrice < m_identicalLevelsComparisonThreshold)
                {
                    updateEntry(upperElementIterator);
                    inserted = true;
                }
            }
            else
            {
                if((lastCandle.highestPrice > upperElementIterator->lastCandle.closePrice && lastCandle.highestPrice < upperElementIterator->lastCandle.highestPrice)
                    || (lastCandle.closePrice > upperElementIterator->lastCandle.closePrice && lastCandle.closePrice < upperElementIterator->lastCandle.highestPrice)
                    || (lastCandle.highestPrice > upperElementIterator->lastCandle.highestPrice && lastCandle.closePrice < upperElementIterator->lastCandle.closePrice)
                    || std::abs(lastCandle.highestPrice - upperElementIterator->lastCandle.highestPrice)/upperElementIterator->lastCandle.highestPrice < m_identicalLevelsComparisonThreshold
                    || std::abs(lastCandle.closePrice - upperElementIterator->lastCandle.closePrice)/upperElementIterator->lastCandle.closePrice < m_identicalLevelsComparisonThreshold)
                {
                    updateEntry(upperElementIterator);
                    inserted = true;
                }
            }
        }
        upperElementIterator = levelsHash.upperBound(levelLastPrice);
        // this means there is no previous element. insert normally and return
        if(upperElementIterator == levelsHash.begin())
        {
            insertNormally();
            return;
        }
        auto previousElementIterator = std::prev(upperElementIterator, 1);
        if(std::abs(levelLastPrice - previousElementIterator.key())/previousElementIterator.key() < m_identicalLevelsComparisonThreshold)
        {
            updateEntry(previousElementIterator);
            inserted = true;
        }
        if(!inserted)
            insertNormally();
    };
    if(m_observerData.size() >= 2*m_slidingWindowSize - 1)
    {
        const auto &targetElementIterator = std::prev(m_observerData.cend(), m_slidingWindowSize);
        auto entryMinMaxPair = calculateMinMax(std::prev(targetElementIterator, m_slidingWindowSize - 1), targetElementIterator);
        auto exitMinMaxPair = calculateMinMax(targetElementIterator, std::prev(m_observerData.cend(), 1));
        ReliableDouble targetElementLowestPrice = targetElementIterator->candleData.lowestPrice;
        ReliableDouble targetElementHighestPrice = targetElementIterator->candleData.highestPrice;
        if(targetElementLowestPrice == entryMinMaxPair.first && targetElementLowestPrice == exitMinMaxPair.first)
        {
            insertLevel(supportLevels, lastCandleTimeToSupportLevelHash, targetElementIterator.key(), targetElementIterator->candleData, true);
        }
        else if(targetElementHighestPrice == entryMinMaxPair.second && targetElementHighestPrice == exitMinMaxPair.second)
        {
            insertLevel(resistanceLevels, lastCandleTimeToResistantLevelHash, targetElementIterator.key(), targetElementIterator->candleData, false);
        }
    }
    // check for level direction changes
    auto transferLevel = [&](QMap<ReliableDouble, ResistanceSupportLevelDetails> &fromLevelHash, QHash<QDateTime, ReliableDouble> &fromTimeToLevelHash, QMap<ReliableDouble, ResistanceSupportLevelDetails>::iterator fromIt
                             , QMap<ReliableDouble, ResistanceSupportLevelDetails> &toLevelHash, QHash<QDateTime, ReliableDouble> &toTimeToLevelHash, bool isEndTargetSupport)
    {
        const auto &targetCandleTime = fromIt->lastCandleTime;
        const auto &targetLevelPricePoint = fromIt.key();
        insertLevel(toLevelHash, toTimeToLevelHash, targetCandleTime, fromIt->lastCandle, isEndTargetSupport);
        toLevelHash[targetLevelPricePoint].correspondingCandleTimes.unite(fromIt->correspondingCandleTimes);
        fromTimeToLevelHash.remove(targetCandleTime);
        fromLevelHash.remove(targetLevelPricePoint);
    };
    const auto &newCandleClosePrice = m_observerData.last().candleData.closePrice;
    auto nextHigherSupportIterator = supportLevels.upperBound(newCandleClosePrice);
    while(nextHigherSupportIterator != supportLevels.end())
    {
        ++(nextHigherSupportIterator->numberOfClosedCandlesOnOppositeSide);
        if(nextHigherSupportIterator->numberOfClosedCandlesOnOppositeSide >= 1)
        {
            transferLevel(supportLevels, lastCandleTimeToSupportLevelHash, nextHigherSupportIterator, resistanceLevels, lastCandleTimeToResistantLevelHash, false);
            nextHigherSupportIterator = supportLevels.upperBound(newCandleClosePrice);
            continue;
        }
        ++nextHigherSupportIterator;
    }

    auto nextLowerResistanceIterator = resistanceLevels.upperBound(newCandleClosePrice);
    while (nextLowerResistanceIterator != resistanceLevels.begin()) {
        --nextLowerResistanceIterator;
        ++(nextLowerResistanceIterator->numberOfClosedCandlesOnOppositeSide);
        if(nextLowerResistanceIterator->numberOfClosedCandlesOnOppositeSide >= 1)
        {
            transferLevel(resistanceLevels, lastCandleTimeToResistantLevelHash, nextLowerResistanceIterator, supportLevels, lastCandleTimeToSupportLevelHash, true);
            emit resistanceBroke();
            nextLowerResistanceIterator = resistanceLevels.upperBound(newCandleClosePrice);
            continue;
        }
    };
}

void PivotObserver::removeFirstEntry()
{
    const auto candleToRemoveTime = m_observerData.firstKey();
    auto removeLevel = [&](QMap<ReliableDouble, ResistanceSupportLevelDetails> &levelsHash, QHash<QDateTime, ReliableDouble> &timeToLevelsHash) {
        if(timeToLevelsHash.contains(candleToRemoveTime))
        {
            const auto &levelPricePoint = timeToLevelsHash[candleToRemoveTime];
            levelsHash.remove(levelPricePoint);
            timeToLevelsHash.remove(candleToRemoveTime);
        }
    };
    removeLevel(supportLevels, lastCandleTimeToSupportLevelHash);
    removeLevel(resistanceLevels, lastCandleTimeToResistantLevelHash);
    m_observerData.erase(m_observerData.cbegin());
}

double PivotObserver::allTimeHighInProbedCandles() const
{
    return m_allTimeHighInProbedCandles;
}

bool PivotObserver::isInsideSupportLevel(CandleData smallerTimeframeCandle) const
{
    if(!hasLowerSupport())
        return false;
    const auto &targetSupportLevel = supportLevels.last();
    return (smallerTimeframeCandle.openPrice < targetSupportLevel.lastCandle.closePrice && smallerTimeframeCandle.openPrice > targetSupportLevel.lastCandle.lowestPrice)
           || (smallerTimeframeCandle.closePrice < targetSupportLevel.lastCandle.closePrice && smallerTimeframeCandle.closePrice > targetSupportLevel.lastCandle.lowestPrice)
           || (smallerTimeframeCandle.openPrice < targetSupportLevel.lastCandle.lowestPrice && smallerTimeframeCandle.closePrice > targetSupportLevel.lastCandle.closePrice);
}

bool PivotObserver::isInsideResistanceLevel(CandleData smallerTimeframeCandle) const
{
    if(!hasUpperResistance())
        return false;
    const auto &resistanceLevel = resistanceLevels.first();
    return (smallerTimeframeCandle.openPrice > resistanceLevel.lastCandle.closePrice && smallerTimeframeCandle.openPrice < resistanceLevel.lastCandle.highestPrice)
           || (smallerTimeframeCandle.closePrice > resistanceLevel.lastCandle.closePrice && smallerTimeframeCandle.closePrice < resistanceLevel.lastCandle.highestPrice)
           || (smallerTimeframeCandle.openPrice > resistanceLevel.lastCandle.highestPrice && smallerTimeframeCandle.closePrice < resistanceLevel.lastCandle.closePrice);
}

quint32 PivotObserver::totalWorkingCandleCount() const
{
    return m_totalWorkingCandleCount;
}

void PivotObserver::setTotalWorkingCandleCount(quint32 newTotalWorkingCandleCount)
{
    m_totalWorkingCandleCount = newTotalWorkingCandleCount;
}
