#include "pivotobserver.h"
#include <ta_libc.h>

PivotObserver::PivotObserver(QHash<quint32, PivotObserverSliderConfig> sliderWindowConfigs, Timeframe::TimeframeEnum timeframe, QSharedPointer<QDateTime> customCurrentDateTime, QObject *parent)
    : QObject{parent}
    , m_timeframe {timeframe}
    , m_customCurrentDateTime(customCurrentDateTime)
{
    dataFetchTimer.setInterval(10000);
    QObject::connect(&dataFetchTimer, &QTimer::timeout, this, &PivotObserver::requestMissingCandleData);
    // dataFetchTimer.start();
    QTimer::singleShot(0, this, [=, this]() {
        fetchTime = (m_customCurrentDateTime ? *m_customCurrentDateTime : QDateTime::currentDateTime()).addMSecs(-Timeframe::getCandleIntervalMS(timeframe) * m_totalWorkingCandleCount);
        requestMissingCandleData();
    });

    for(auto i = sliderWindowConfigs.cbegin(), end = sliderWindowConfigs.cend(); i != end; ++i)
    {
        const auto &windowSize = i.key();
        const auto &sliderConfig = i.value();
        auto slider = QSharedPointer<SliderProcessor>::create(windowSize);
        slider->m_identicalLevelsComparisonThreshold = sliderConfig.identicalLevelsComparisonThreshold;
        sliders.insert(windowSize, slider);
    }
}

QSet<quint32> PivotObserver::requiredEMAs() const
{
    return m_requiredEMAs;
}

void PivotObserver::setRequiredEMAs(const QSet<quint32> &newRequiredEMAs)
{
    m_requiredEMAs = newRequiredEMAs;
}

QHash<quint32, QList<double> > PivotObserver::allEMAData() const
{
    return m_allEMAData;
}

QList<double> PivotObserver::getEMAData(quint32 smoothingRange) const
{
    if(!m_allEMAData.contains(smoothingRange))
        return QList<double>();
    return m_allEMAData[smoothingRange];
}

void PivotObserver::setCandleData(QMap<QDateTime, CandleData> data)
{
    if(data.isEmpty())
    {
        fetchTime = std::min(m_customCurrentDateTime ? *m_customCurrentDateTime : QDateTime::currentDateTime(), fetchTime.addMSecs(Timeframe::getCandleIntervalMS(m_timeframe) * m_batchFetchCandleCount));
        requestMissingCandleData();
        setIsInitialized(false);
        return;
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
    if(std::abs(m_observerData.lastKey().msecsTo(m_customCurrentDateTime ? *m_customCurrentDateTime : QDateTime::currentDateTime())) < Timeframe::getCandleIntervalMS(m_timeframe))
    {
        lastOpenCandleValid = false;
        dataFetchTimer.stop();
        setIsInitialized(true);
        // for(auto i = sliders.begin(), end = sliders.end(); i != end; ++i)
        // {
        //     const auto &sliderWindowSize = i.key();
        //     auto &sliderData = *i.value();
        //     qDebug() << "For sliding window size " << sliderWindowSize;
        //     for(auto i = sliderData.resistanceLevels.cbegin(), end = sliderData.resistanceLevels.cend(); i != end; ++i)
        //     {
        //         const auto &priceLevel = i.key();
        //         const auto &details = i.value();
        //         qDebug() << "resistance level:" << priceLevel;
        //         qDebug() << "resistance upper:" << details.lastCandle.highestPrice;
        //         qDebug() << "resistance lower:" << std::max(details.lastCandle.closePrice, details.lastCandle.openPrice);
        //         qDebug() << "last trigger time:" << details.lastCandleTime;
        //         qDebug() << "Other times:";
        //         for(const auto &triggerTime : std::as_const(details.correspondingCandleTimes))
        //             if(triggerTime != details.lastCandleTime)
        //                 qDebug() << triggerTime;
        //     }
        //     for(auto i = sliderData.supportLevels.cbegin(), end = sliderData.supportLevels.cend(); i != end; ++i)
        //     {
        //         const auto &priceLevel = i.key();
        //         const auto &details = i.value();
        //         qDebug() << "support level:" << priceLevel;
        //         qDebug() << "support upper:" << std::min(details.lastCandle.closePrice, details.lastCandle.openPrice);;
        //         qDebug() << "support lower:" << details.lastCandle.lowestPrice;
        //         qDebug() << "last trigger time:" << details.lastCandleTime;
        //         qDebug() << "Other times:";
        //         for(const auto &triggerTime : std::as_const(details.correspondingCandleTimes))
        //             if(triggerTime != details.lastCandleTime)
        //                 qDebug() << triggerTime;
        //     }
        // }
    }
    else
    {
        dataFetchTimer.start();
        QTimer::singleShot(400, this, [=, this]() {
            requestMissingCandleData();
        });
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
        m_lastOpenCandleData = candleData;
        if(!lastOpenCandleValid)
        {
            m_lastOpenCandleTime = candleOpenTime;
            lastOpenCandleValid = true;
        }
    }
    else if(thisIntervalMS < 2.5*Timeframe::getCandleIntervalMS(m_timeframe))
    {
        if(!lastOpenCandleValid)
        {
            // dataFetchTimer.start();
            requestMissingCandleData();
            setIsInitialized(false);
            return false;
        }
        else
        {
            ObserverData dataToPush;
            dataToPush.pricePoint = getPricePoint(m_lastOpenCandleData, CandlePricePointCalculationMethod::Close);
            dataToPush.candleData = m_lastOpenCandleData;
            m_observerData.insert(m_lastOpenCandleTime, dataToPush);
            if(m_observerData.size() > m_totalWorkingCandleCount)
                removeFirstEntry();
            processLastCandleData();
            m_lastOpenCandleData = candleData;
            m_lastOpenCandleTime = candleOpenTime;
        }
    }
    // if interval is 3 candles or more away, it means that a candle is missed in between. fetch data again
    else
    {
        // dataFetchTimer.start();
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

bool PivotObserver::hasUpperResistance(quint32 targetSliderWindowSize) const
{
    return !sliders[targetSliderWindowSize]->resistanceLevels.isEmpty();
}

double PivotObserver::upperResistanceLine(quint32 targetSliderWindowSize) const
{
    if(sliders[targetSliderWindowSize]->resistanceLevels.isEmpty())
        return -1;
    const auto &targetMap = sliders[targetSliderWindowSize]->resistanceLevels.first();
    return targetMap.isSupport ? targetMap.lastCandle.lowestPrice : targetMap.lastCandle.highestPrice;
}

// CandleData PivotObserver::upperResistanceCandle(quint32 targetSliderWindowSize) const
// {
//     if(sliders[targetSliderWindowSize]->resistanceLevels.isEmpty())
//         return CandleData();
//     return sliders[targetSliderWindowSize]->resistanceLevels.first().lastCandle;
// }

bool PivotObserver::hasLowerSupport(quint32 targetSliderWindowSize) const
{
    return !sliders[targetSliderWindowSize]->supportLevels.isEmpty();
}

double PivotObserver::lowerSupportLine(quint32 targetSliderWindowSize) const
{
    if(sliders[targetSliderWindowSize]->supportLevels.isEmpty())
        return -1;
    const auto &targetMap = sliders[targetSliderWindowSize]->supportLevels.last();
    return targetMap.isSupport ? targetMap.lastCandle.lowestPrice : targetMap.lastCandle.highestPrice;
}

// CandleData PivotObserver::lowerSupportCandle(quint32 targetSliderWindowSize) const
// {
//     if(sliders[targetSliderWindowSize]->supportLevels.isEmpty())
//         return CandleData();
//     return sliders[targetSliderWindowSize]->supportLevels.last().lastCandle;
// }

void PivotObserver::requestMissingCandleData()
{
    QDateTime startTime;
    QDateTime endTime;
    const auto &intervalMS = Timeframe::getCandleIntervalMS(m_timeframe);
    if(!m_observerData.isEmpty())
    {
        fetchTime  = m_observerData.lastKey();
    }
    startTime = fetchTime;
    endTime = std::min(m_customCurrentDateTime ? *m_customCurrentDateTime : QDateTime::currentDateTime(), startTime.addMSecs(intervalMS * m_batchFetchCandleCount));
    emit requestCandleData(startTime, endTime);
    dataFetchTimer.start();
}

const QMap<QDateTime, PivotObserver::ObserverData> & PivotObserver::observerData() const
{
    return m_observerData;
}

void PivotObserver::processLastCandleData()
{
    while(m_candlePricePoints.size() >= m_observerData.size())
        m_candlePricePoints.erase(std::prev(m_candlePricePoints.cend(), 1));
    m_candlePricePoints.append(m_observerData.last().candleData.closePrice);
    for(auto i = sliders.begin(), end = sliders.end(); i != end; ++i)
    {
        const auto &sliderWindowSize = i.key();
        auto &sliderData = *i.value();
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
        if(m_observerData.size() >= 2*sliderWindowSize - 1)
        {
            const auto &targetElementIterator = std::prev(m_observerData.cend(), sliderWindowSize);
            auto entryMinMaxPair = calculateMinMax(std::prev(targetElementIterator, sliderWindowSize - 1), targetElementIterator);
            auto exitMinMaxPair = calculateMinMax(targetElementIterator, std::prev(m_observerData.cend(), 1));
            ReliableDouble targetElementLowestPrice = targetElementIterator->candleData.lowestPrice;
            ReliableDouble targetElementHighestPrice = targetElementIterator->candleData.highestPrice;
            if(targetElementLowestPrice == entryMinMaxPair.first && targetElementLowestPrice == exitMinMaxPair.first)
            {
                insertLevel(sliderData, sliderData.supportLevels, sliderData.lastCandleTimeToSupportLevelHash, targetElementIterator.key(), targetElementIterator->candleData, true);
            }
            else if(targetElementHighestPrice == entryMinMaxPair.second && targetElementHighestPrice == exitMinMaxPair.second)
            {
                insertLevel(sliderData, sliderData.resistanceLevels, sliderData.lastCandleTimeToResistantLevelHash, targetElementIterator.key(), targetElementIterator->candleData, false);
            }
        }
        // check for level direction changes
        const auto &newCandleClosePrice = m_observerData.last().candleData.closePrice;
        auto nextHigherSupportIterator = sliderData.supportLevels.upperBound(newCandleClosePrice);
        while(nextHigherSupportIterator != sliderData.supportLevels.end())
        {
            transferLevel(sliderData, sliderData.supportLevels, sliderData.lastCandleTimeToSupportLevelHash, nextHigherSupportIterator, sliderData.resistanceLevels, sliderData.lastCandleTimeToResistantLevelHash, nextHigherSupportIterator->isSupport);
            nextHigherSupportIterator = sliderData.supportLevels.upperBound(newCandleClosePrice);
            // ++(nextHigherSupportIterator->numberOfSmallerClosedCandlesOnOppositeSide);
            // if(nextHigherSupportIterator->numberOfSmallerClosedCandlesOnOppositeSide >= 1)
            // {
            //     transferLevel(sliderData.supportLevels, sliderData.lastCandleTimeToSupportLevelHash, nextHigherSupportIterator, sliderData.resistanceLevels, sliderData.lastCandleTimeToResistantLevelHash, nextHigherSupportIterator->isSupport);
            //     nextHigherSupportIterator = sliderData.supportLevels.upperBound(newCandleClosePrice);
            //     continue;
            // }
            // ++nextHigherSupportIterator;
        }

        auto nextLowerResistanceIterator = sliderData.resistanceLevels.upperBound(newCandleClosePrice);
        while (nextLowerResistanceIterator != sliderData.resistanceLevels.begin()) {
            --nextLowerResistanceIterator;
            if(nextLowerResistanceIterator->lastCandle.highestPrice < newCandleClosePrice)
            {
                transferLevel(sliderData, sliderData.resistanceLevels, sliderData.lastCandleTimeToResistantLevelHash, nextLowerResistanceIterator, sliderData.supportLevels, sliderData.lastCandleTimeToSupportLevelHash, nextLowerResistanceIterator->isSupport);
                emit resistanceBroke(sliderWindowSize);
                nextLowerResistanceIterator = sliderData.resistanceLevels.upperBound(newCandleClosePrice);
                // ++(nextLowerResistanceIterator->numberOfSmallerClosedCandlesOnOppositeSide);
                // if(nextLowerResistanceIterator->numberOfSmallerClosedCandlesOnOppositeSide >= 1)
                // {
                //     transferLevel(sliderData.resistanceLevels, sliderData.lastCandleTimeToResistantLevelHash, nextLowerResistanceIterator, sliderData.supportLevels, sliderData.lastCandleTimeToSupportLevelHash, nextLowerResistanceIterator->isSupport);
                //     emit resistanceBroke(sliderWindowSize);
                //     nextLowerResistanceIterator = sliderData.resistanceLevels.upperBound(newCandleClosePrice);
                //     continue;
                // }
            }
        };
    }
    for(const auto &smoothingRange : std::as_const(m_requiredEMAs))
    {
        if(m_candlePricePoints.size() < smoothingRange)
            continue;
        calculateEMA(m_candlePricePoints, smoothingRange, 1);
    }
    emit candleClosed(m_observerData.lastKey(), m_observerData.last().candleData);
}

void PivotObserver::insertLevel(const SliderProcessor &sliderData, QMap<ReliableDouble, ResistanceSupportLevelDetails> &levelsHash, QHash<QDateTime, ReliableDouble> &timeToLevelsHash, QDateTime levelLastTriggerTime, const CandleData &lastCandle, bool isSupport)
{
    ReliableDouble levelLastPrice;
    if(isSupport)
    {
        levelLastPrice = lastCandle.lowestPrice;
        sliderData.trendDetector->newMinimum(levelLastTriggerTime, lastCandle);
    }
    else
    {
        levelLastPrice = lastCandle.highestPrice;
        sliderData.trendDetector->newMaximum(levelLastTriggerTime, lastCandle);
    }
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
        // TODO: do not grow set indefinitely
        newLevelHashEntryRef.correspondingCandleTimes = std::move(it->correspondingCandleTimes);
        while(newLevelHashEntryRef.correspondingCandleTimes.size() > 100)
            newLevelHashEntryRef.correspondingCandleTimes.erase(newLevelHashEntryRef.correspondingCandleTimes.cbegin());
        newLevelHashEntryRef.isSupport = isSupport;
        newLevelHashEntryRef.lastCandle = lastCandle;
        newLevelHashEntryRef.lastCandleTime = levelLastTriggerTime;
        newLevelHashEntryRef.correspondingCandleTimes.insert(levelLastTriggerTime);
        levelsHash.remove(it.key());
        timeToLevelsHash.insert(levelLastTriggerTime, levelLastPrice);
    };
    bool inserted {false};
    auto checkUpdateEntry = [&](QMap<ReliableDouble, ResistanceSupportLevelDetails>::iterator it) {
        double previousLevel = it->isSupport ? it->lastCandle.lowestPrice : it->lastCandle.highestPrice;
        double newLevel = isSupport ? lastCandle.lowestPrice : lastCandle.highestPrice;
        if(std::abs(newLevel-previousLevel)/previousLevel < sliderData.m_identicalLevelsComparisonThreshold)
        {
            updateEntry(it);
            inserted = true;
        }
        // double previousUpperBound;
        // double previousLowerBound;
        // if(it->isSupport)
        // {
        //     previousUpperBound = std::min(it->lastCandle.closePrice, it->lastCandle.openPrice);
        //     previousLowerBound = it->lastCandle.lowestPrice;
        // }
        // else
        // {
        //     previousUpperBound = it->lastCandle.highestPrice;
        //     previousLowerBound = std::max(it->lastCandle.closePrice, it->lastCandle.openPrice);
        // }
        // double newUpperBound;
        // double newLowerBound;
        // if(isSupport)
        // {
        //     newUpperBound = std::min(lastCandle.closePrice, lastCandle.openPrice);
        //     newLowerBound = lastCandle.lowestPrice;
        // }
        // else
        // {
        //     newUpperBound = lastCandle.highestPrice;
        //     newLowerBound = std::max(lastCandle.closePrice, lastCandle.openPrice);
        // }
        // if((newLowerBound < previousUpperBound && newLowerBound > previousLowerBound)
        //     || (newUpperBound < previousUpperBound && newUpperBound > previousLowerBound)
        //     || (std::abs(newUpperBound-previousLowerBound)/previousLowerBound < sliderData.m_identicalLevelsComparisonThreshold || std::abs(newLowerBound-previousUpperBound)/previousUpperBound < sliderData.m_identicalLevelsComparisonThreshold)
        //     || (newLowerBound < previousLowerBound && newUpperBound > previousUpperBound))
        // {
        //     updateEntry(it);
        //     inserted = true;
        // }
    };
    auto upperElementIterator = levelsHash.upperBound(levelLastPrice);
    if(upperElementIterator != levelsHash.end())
    {
        checkUpdateEntry(upperElementIterator);
    }
    upperElementIterator = levelsHash.upperBound(levelLastPrice);
    if(upperElementIterator == levelsHash.begin())
    {
        // this means there is no previous element. insert normally and return
        insertNormally();
        return;
    }
    auto previousElementIterator = std::prev(upperElementIterator, 1);
    if(inserted)
    {
        if(previousElementIterator == levelsHash.begin())
            return;
        previousElementIterator = std::prev(previousElementIterator, 1);
        checkUpdateEntry(previousElementIterator);
    }
    else
    {
        checkUpdateEntry(previousElementIterator);
    }
    if(!inserted)
        insertNormally();
}

void PivotObserver::transferLevel(const SliderProcessor &sliderData, QMap<ReliableDouble, ResistanceSupportLevelDetails> &fromLevelHash, QHash<QDateTime, ReliableDouble> &fromTimeToLevelHash, QMap<ReliableDouble, ResistanceSupportLevelDetails>::iterator fromIt, QMap<ReliableDouble, ResistanceSupportLevelDetails> &toLevelHash, QHash<QDateTime, ReliableDouble> &toTimeToLevelHash, bool isEndTargetSupport)
{
    const auto &targetCandleTime = fromIt->lastCandleTime;
    const auto &targetLastCandle = fromIt->lastCandle;
    insertLevel(sliderData, toLevelHash, toTimeToLevelHash, targetCandleTime, fromIt->lastCandle, isEndTargetSupport);
    ReliableDouble targetLevelPricePoint = isEndTargetSupport ? targetLastCandle.lowestPrice : targetLastCandle.highestPrice;
    toLevelHash[targetLevelPricePoint].correspondingCandleTimes.merge(fromIt->correspondingCandleTimes);
    fromTimeToLevelHash.remove(targetCandleTime);
    fromLevelHash.remove(fromIt.key());
}

void PivotObserver::setBatchFetchCandleCount(quint32 newBatchFetchCandleCount)
{
    m_batchFetchCandleCount = newBatchFetchCandleCount;
}

void PivotObserver::checkSmallerCandleClosedOnOppositeSide(const QDateTime &smallerCandleOpenTime, const CandleData &smallerCandleData)
{
    for(auto i = sliders.cbegin(), end = sliders.cend(); i != end; ++i)
    {
        const auto &sliderWindowSize = i.key();
        auto &sliderData = *i.value();

        const auto &newCandleClosePrice = smallerCandleData.closePrice;
        auto nextHigherSupportIterator = sliderData.supportLevels.upperBound(newCandleClosePrice);
        while(nextHigherSupportIterator != sliderData.supportLevels.end())
        {
            ++(nextHigherSupportIterator->numberOfSmallerClosedCandlesOnOppositeSide);
            if(nextHigherSupportIterator->numberOfSmallerClosedCandlesOnOppositeSide >= 3)
            {
                transferLevel(sliderData, sliderData.supportLevels, sliderData.lastCandleTimeToSupportLevelHash, nextHigherSupportIterator, sliderData.resistanceLevels, sliderData.lastCandleTimeToResistantLevelHash, nextHigherSupportIterator->isSupport);
                nextHigherSupportIterator = sliderData.supportLevels.upperBound(newCandleClosePrice);
                continue;
            }
            ++nextHigherSupportIterator;
        }

        auto nextLowerResistanceIterator = sliderData.resistanceLevels.upperBound(newCandleClosePrice);
        while (nextLowerResistanceIterator != sliderData.resistanceLevels.begin()) {
            --nextLowerResistanceIterator;
            if(nextLowerResistanceIterator->lastCandle.highestPrice < newCandleClosePrice)
            {
                ++(nextLowerResistanceIterator->numberOfSmallerClosedCandlesOnOppositeSide);
                if(nextLowerResistanceIterator->numberOfSmallerClosedCandlesOnOppositeSide >= 3)
                {
                    transferLevel(sliderData, sliderData.resistanceLevels, sliderData.lastCandleTimeToResistantLevelHash, nextLowerResistanceIterator, sliderData.supportLevels, sliderData.lastCandleTimeToSupportLevelHash, nextLowerResistanceIterator->isSupport);
                    emit resistanceBroke(sliderWindowSize);
                    nextLowerResistanceIterator = sliderData.resistanceLevels.upperBound(newCandleClosePrice);
                    continue;
                }
            }
        };
    }
}

CandleData PivotObserver::lastOpenCandleData() const
{
    return m_lastOpenCandleData;
}

QDateTime PivotObserver::lastOpenCandleTime() const
{
    return m_lastOpenCandleTime;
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
    for(auto i = sliders.begin(), end = sliders.end(); i != end; ++i)
    {
        const auto &sliderWindowSize = i.key();
        auto &sliderData = *i.value();
        removeLevel(sliderData.supportLevels, sliderData.lastCandleTimeToSupportLevelHash);
        removeLevel(sliderData.resistanceLevels, sliderData.lastCandleTimeToResistantLevelHash);
    }
    m_observerData.erase(m_observerData.cbegin());
}

QList<double> PivotObserver::calculateEMA(const QList<double> &candlePricePoints, quint32 emaSmoothingPointCount, quint32 emaWorkingPointCount)
{
    if(candlePricePoints.size() < emaSmoothingPointCount-1 + emaWorkingPointCount)
    {
        recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("In EMA calculation candlePricePoints of size %1 is less than the required minimum %2 (emaSmoothingPointCount=%3, emaWorkingPointCount=%4)").arg(candlePricePoints.size()).arg(emaSmoothingPointCount-1 + emaWorkingPointCount).arg(emaSmoothingPointCount).arg(emaWorkingPointCount));
        return QList<double>();
    }
    QList<double> outReal;
    outReal.resize(candlePricePoints.size());
    int outBegIdx, outNBElement;
    auto retCode = TA_EMA(0,
                          candlePricePoints.size() - 1,
                          candlePricePoints.constData(),
                          static_cast<int>(emaSmoothingPointCount),
                          &outBegIdx,
                          &outNBElement,
                          outReal.data());
    if(retCode != TA_SUCCESS)
    {
        recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Failed EMA calculation at TA_EMA function with retCode %1").arg(retCode));
        return QList<double>();
    }
    if(outNBElement < emaWorkingPointCount)
    {
        recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("In EMA calculation at TA_EMA function, outNBElement size of %1 is less than the expected %2").arg(outNBElement).arg(emaWorkingPointCount));
        return QList<double>();
    }
    m_allEMAData[emaSmoothingPointCount] = outReal.sliced(0, outNBElement);
    return m_allEMAData[emaSmoothingPointCount];
}

double PivotObserver::allTimeHighInProbedCandles() const
{
    return m_allTimeHighInProbedCandles;
}

// bool PivotObserver::isInsideSupportLevel(quint32 targetSliderWindowSize, CandleData smallerTimeframeCandle) const
// {
//     if(!hasLowerSupport(targetSliderWindowSize))
//         return false;
//     const auto &targetSlider = *sliders[targetSliderWindowSize];
//     const auto &targetSupportLevel = targetSlider.supportLevels.last();
//     return (smallerTimeframeCandle.openPrice < targetSupportLevel.lastCandle.closePrice && smallerTimeframeCandle.openPrice > targetSupportLevel.lastCandle.lowestPrice)
//            || (smallerTimeframeCandle.closePrice < targetSupportLevel.lastCandle.closePrice && smallerTimeframeCandle.closePrice > targetSupportLevel.lastCandle.lowestPrice)
//            || (smallerTimeframeCandle.openPrice < targetSupportLevel.lastCandle.lowestPrice && smallerTimeframeCandle.closePrice > targetSupportLevel.lastCandle.closePrice);
// }

// bool PivotObserver::isInsideResistanceLevel(quint32 targetSliderWindowSize, CandleData smallerTimeframeCandle) const
// {
//     if(!hasUpperResistance(targetSliderWindowSize))
//         return false;
//     const auto &targetSlider = *sliders[targetSliderWindowSize];
//     const auto &resistanceLevel = targetSlider.resistanceLevels.first();
//     return (smallerTimeframeCandle.openPrice > resistanceLevel.lastCandle.closePrice && smallerTimeframeCandle.openPrice < resistanceLevel.lastCandle.highestPrice)
//            || (smallerTimeframeCandle.closePrice > resistanceLevel.lastCandle.closePrice && smallerTimeframeCandle.closePrice < resistanceLevel.lastCandle.highestPrice)
//            || (smallerTimeframeCandle.openPrice > resistanceLevel.lastCandle.highestPrice && smallerTimeframeCandle.closePrice < resistanceLevel.lastCandle.closePrice);
// }

bool PivotObserver::isTrendRising(quint32 targetSliderWindowSize) const
{
    return sliders[targetSliderWindowSize]->trendDetector->isTrendRising();
}

bool PivotObserver::isTrendFalling(quint32 targetSliderWindowSize) const
{
    return sliders[targetSliderWindowSize]->trendDetector->isTrendFalling();
}

quint32 PivotObserver::totalWorkingCandleCount() const
{
    return m_totalWorkingCandleCount;
}

void PivotObserver::setTotalWorkingCandleCount(quint32 newTotalWorkingCandleCount)
{
    m_totalWorkingCandleCount = newTotalWorkingCandleCount;
}
