#include "candleobserver.h"

CandleObserver::CandleObserver(Timeframe::TimeframeEnum timeframe, QSharedPointer<QDateTime> customCurrentDateTime, QObject *parent)
    : QObject{parent}
    , m_timeframe {timeframe}
    , m_customCurrentDateTime(customCurrentDateTime)
{
    dataFetchTimer.setInterval(10000);
    QObject::connect(&dataFetchTimer, &QTimer::timeout, this, &CandleObserver::requestMissingCandleData);
    QTimer::singleShot(0, this, [=, this]() {
        fetchTime = (m_customCurrentDateTime ? *m_customCurrentDateTime : QDateTime::currentDateTime()).addMSecs(-Timeframe::getCandleIntervalMS(timeframe) * m_totalWorkingCandleCount);
        requestMissingCandleData();
    });

    QObject::connect(this, &CandleObserver::firstEntryRemoved, this, [=, this](QDateTime candleOpenTime, CandleData candleData) {
        for(auto i = candleObserverModules.cbegin(), end = candleObserverModules.cend(); i != end; ++i)
        {
            const auto &moduleType = i.key();
            auto &moduleSptr = i.value();
            moduleSptr->onFirstEntryRemoved(candleOpenTime, candleData);
        }
    });
}

void CandleObserver::setCandleData(QMap<QDateTime, CandleData> data)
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
        if(m_sourceCandles.contains(candleOpenTime))
            continue;
        m_sourceCandles.insert(candleOpenTime, candleData);
        processLastCandleData();
    }
    while(m_sourceCandles.size() > m_totalWorkingCandleCount)
    {
        removeFirstEntry();
    }
    if(std::abs(m_sourceCandles.lastKey().msecsTo(m_customCurrentDateTime ? *m_customCurrentDateTime : QDateTime::currentDateTime())) < Timeframe::getCandleIntervalMS(m_timeframe))
    {
        lastOpenCandleValid = false;
        dataFetchTimer.stop();
        setIsInitialized(true);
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

bool CandleObserver::addNewCandle(const QDateTime &candleOpenTime, const CandleData &candleData)
{
    if(!isInitialized())
        return false;

    const auto &lastDateTime = m_sourceCandles.lastKey();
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
            // lastOpenCandleValid = true;
            m_sourceCandles.insert(m_lastOpenCandleTime, m_lastOpenCandleData);
            if(m_sourceCandles.size() > m_totalWorkingCandleCount)
                removeFirstEntry();
            processLastCandleData();
        }
    }
    else if(thisIntervalMS < 2.5*Timeframe::getCandleIntervalMS(m_timeframe))
    {
        if(!lastOpenCandleValid)
        {
            requestMissingCandleData();
            setIsInitialized(false);
            return false;
        }
        else
        {
            m_sourceCandles.insert(m_lastOpenCandleTime, m_lastOpenCandleData);
            if(m_sourceCandles.size() > m_totalWorkingCandleCount)
                removeFirstEntry();
            processLastCandleData();
            m_lastOpenCandleData = candleData;
            m_lastOpenCandleTime = candleOpenTime;
        }
    }
    // if interval is 3 candles or more away, it means that a candle is missed in between. fetch data again
    else
    {
        requestMissingCandleData();
        setIsInitialized(false);
        return false;
    }
    return true;
}

quint32 CandleObserver::totalWorkingCandleCount() const
{
    return m_totalWorkingCandleCount;
}

void CandleObserver::setTotalWorkingCandleCount(quint32 newTotalWorkingCandleCount)
{
    m_totalWorkingCandleCount = newTotalWorkingCandleCount;
}

void CandleObserver::setBatchFetchCandleCount(quint32 newBatchFetchCandleCount)
{
    m_batchFetchCandleCount = newBatchFetchCandleCount;
}

bool CandleObserver::isInitialized() const
{
    return m_isInitialized;
}

const QMap<QDateTime, CandleData> &CandleObserver::sourceCandles() const
{
    return m_sourceCandles;
}

QSharedPointer<ICandleObserverModule> CandleObserver::getObserverModule(CandleObserverModuleType::CandleObserverModuleTypeEnum moduleType) const
{
    if(!candleObserverModules.contains(moduleType))
        return QSharedPointer<ICandleObserverModule>();
    return candleObserverModules[moduleType];
}

void CandleObserver::setObserverModule(CandleObserverModuleType::CandleObserverModuleTypeEnum moduleType, QSharedPointer<ICandleObserverModule> moduleSptr)
{
    moduleSptr->setCandleSource(&m_sourceCandles);
    candleObserverModules[moduleType] = moduleSptr;
}

void CandleObserver::requestMissingCandleData()
{
    QDateTime startTime;
    QDateTime endTime;
    const auto &intervalMS = Timeframe::getCandleIntervalMS(m_timeframe);
    if(!m_sourceCandles.isEmpty())
    {
        fetchTime  = m_sourceCandles.lastKey();
    }
    startTime = fetchTime;
    endTime = std::min(m_customCurrentDateTime ? *m_customCurrentDateTime : QDateTime::currentDateTime(), startTime.addMSecs(intervalMS * m_batchFetchCandleCount));
    emit requestCandleData(startTime, endTime);
    dataFetchTimer.start();
}

void CandleObserver::processLastCandleData()
{
    for(auto i = candleObserverModules.cbegin(), end = candleObserverModules.cend(); i != end; ++i)
    {
        const auto &moduleType = i.key();
        auto &moduleSptr = i.value();
        moduleSptr->onNewLastCandle();
    }
    emit candleClosed(m_sourceCandles.lastKey(), m_sourceCandles.last());
}

void CandleObserver::setIsInitialized(bool newIsInitialized)
{
    if(m_isInitialized == newIsInitialized)
        return;
    m_isInitialized = newIsInitialized;
    if(m_isInitialized)
        emit initialized();
}

void CandleObserver::removeFirstEntry()
{
    const auto candleToRemoveTime = m_sourceCandles.firstKey();
    const auto candleToRemoveData = m_sourceCandles.first();
    m_sourceCandles.erase(m_sourceCandles.cbegin());
    emit firstEntryRemoved(candleToRemoveTime, candleToRemoveData);

}
