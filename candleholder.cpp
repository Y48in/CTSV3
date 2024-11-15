#include "candleholder.h"

CandleHolder::CandleHolder(Timeframe::TimeframeEnum timeframe, QObject *parent)
    : QObject{parent}
    , m_timeframe {timeframe}
{
    dataFetchTimer.setInterval(10000);
    QObject::connect(&dataFetchTimer, &QTimer::timeout, this, &CandleHolder::requestMissingCandleData);
    dataFetchTimer.start();
    QTimer::singleShot(0, this, [&]() {
        requestMissingCandleData();
    });
}

void CandleHolder::setCandleData(QMap<QDateTime, CandleData> data)
{
    for(auto i = data.cbegin(), end = data.cend(); i != end; ++i)
    {
        const auto &candleOpenTime = i.key();
        const auto &candleData = i.value();
        if(m_candleData.contains(candleOpenTime))
            continue;
        m_candleData.insert(candleOpenTime, candleData);
    }
    while(m_candleData.size() > m_totalWorkingCandleCount)
    {
        m_candleData.erase(m_candleData.cbegin());
    }
    if(m_candleData.isEmpty())
        return;
    if(m_candleData.lastKey().msecsTo(QDateTime::currentDateTime()) < Timeframe::getCandleIntervalMS(m_timeframe))
    {
        lastOpenCandleValid = false;
        dataFetchTimer.stop();
        setIsInitialized(true);
    }
    else
    {
        requestMissingCandleData();
        setIsInitialized(false);
    }
}

bool CandleHolder::addNewCandle(const QDateTime &candleOpenTime, const CandleData &candleData)
{
    if(!isInitialized())
        return false;

    const auto &lastDateTime = m_candleData.lastKey();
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
            m_candleData.insert(lastOpenCandleTime, lastOpenCandleData);
            m_candleData.erase(m_candleData.cbegin());
            emit candleClosed();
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

bool CandleHolder::isInitialized() const
{
    return m_isInitialized;
}

void CandleHolder::setIsInitialized(bool newIsInitialized)
{
    if(m_isInitialized == newIsInitialized)
        return;
    m_isInitialized = newIsInitialized;
    if(m_isInitialized)
        emit initialized();
}

quint32 CandleHolder::totalWorkingCandleCount() const
{
    return m_totalWorkingCandleCount;
}

void CandleHolder::setTotalWorkingCandleCount(quint32 newTotalWorkingCandleCount)
{
    m_totalWorkingCandleCount = newTotalWorkingCandleCount;
}

const QMap<QDateTime, CandleData> &CandleHolder::candleData() const
{
    return m_candleData;
}

void CandleHolder::requestMissingCandleData()
{
    QDateTime startTime;
    QDateTime endTime;
    const auto &intervalMS = Timeframe::getCandleIntervalMS(m_timeframe);
    if(m_candleData.isEmpty())
    {
        startTime = QDateTime::currentDateTime().addMSecs(-intervalMS * m_totalWorkingCandleCount);
        endTime = startTime.addMSecs(intervalMS * m_batchFetchCandleCount);
    }
    else
    {
        startTime = m_candleData.lastKey();
        endTime = std::min(QDateTime::currentDateTime(), m_candleData.lastKey().addMSecs(m_batchFetchCandleCount * Timeframe::getCandleIntervalMS(m_timeframe)));
    }
    emit requestCandleData(startTime, endTime);
}
