#include "channelobserver.h"
#include <ta_libc.h>

ChannelObserver::ChannelObserver(TimeFrame::TimeFrameEnum timeframe, QObject *parent)
    : QObject{parent}
    , m_timeframe(timeframe)
{}

quint32 ChannelObserver::requiredCandlePoints() const
{
    return m_emaSmoothingPointCount-1 + m_emaWorkingPointCount;
}

QMap<QDateTime, CandleData> ChannelObserver::candleData() const
{
    return m_candleData;
}

void ChannelObserver::setCandleData(const QMap<QDateTime, CandleData> &newCandleData)
{
    if(newCandleData.size() < m_emaSmoothingPointCount-1 + m_emaWorkingPointCount)
        return;
    m_candleData.clear();
    m_candlePricePoints.clear();
    auto i = newCandleData.cbegin();
    std::advance(i, newCandleData.size() - (m_emaSmoothingPointCount-1 + m_emaWorkingPointCount));
    for(auto end = newCandleData.cend(); i != end; ++i)
    {
        const auto &candleOpenTime = i.key();
        const auto &candleData = i.value();
        m_candleData.insert(candleOpenTime, candleData);
        m_candlePricePoints.push_back(getPricePoint(candleData));
    }
    processCandleDataChanged();
}

bool ChannelObserver::addNewCandle(const QDateTime &candleOpenTime, const CandleData &candleData)
{
    if(m_candleData.size() < std::max(m_emaSmoothingPointCount-1 + m_emaWorkingPointCount, static_cast<quint32>(2)))
        return false;

    const auto &lastDateTime = m_candleData.lastKey();
    qint64 thisIntervalMS = lastDateTime.msecsTo(candleOpenTime);
    if(thisIntervalMS == TimeFrame::getCandleIntervalMS(m_timeframe))
    {
        m_candleData.insert(candleOpenTime, candleData);
        m_candleData.erase(m_candleData.cbegin());
        // append price point
        m_candlePricePoints.push_back(getPricePoint(candleData));
        m_candlePricePoints.erase(m_candlePricePoints.cbegin());
        processCandleDataChanged();
        return true;
    }
    else
    {
        if(thisIntervalMS < 0)
        {
            // do not touch older closed candles
            return false;
        }
        // if thisIntervalMS is less than a full candle interval, it means we should update the last candle because this is a update to it
        else if(thisIntervalMS < TimeFrame::getCandleIntervalMS(m_timeframe))
        {
            m_candleData.last() = candleData;
            m_candlePricePoints.last() = getPricePoint(candleData);
            return true;
        }
        // if interval is between 1 and 2 candles away, it means the previous candle has been closed. so we append this as the new open candle for the next timeframe
        else if(thisIntervalMS < 2*TimeFrame::getCandleIntervalMS(m_timeframe))
        {
            m_candleData.insert(lastDateTime.addMSecs(TimeFrame::getCandleIntervalMS(m_timeframe)), candleData);
            m_candleData.erase(m_candleData.cbegin());
            // append price point
            m_candlePricePoints.push_back(getPricePoint(m_candleData.last()));
            m_candlePricePoints.erase(m_candlePricePoints.cbegin());
            processCandleDataChanged();
            return true;
        }
        // if interval is 2 candles or more away, it means that a candle is missed in between. fetch data again to make sure it was not because of disconnection
        else
        {
            emit missedDataSequence();
            return false;
        }
    }
}

double ChannelObserver::getPricePoint(const CandleData &candleData) const
{
    switch (m_candlePricePointCalculationMethod) {
    case CandlePricePointCalculationMethod::HLC3: return (candleData.highestPrice + candleData.lowestPrice + candleData.closePrice)/3;
    default: return 0;
    }
}

double ChannelObserver::getNormalizationFactor() const
{
    if(m_candlePricePoints.isEmpty())
        return -1;
    double maxPrice = m_candlePricePoints.first();
    double minPrice = m_candlePricePoints.first();
    for(const auto &price : std::as_const(m_candlePricePoints))
    {
        if(price > maxPrice)
            maxPrice = price;
        else if(price < minPrice)
            minPrice = price;
    }
    // double openPrice = m_candlePricePoints.first();
    double closePrice = m_candlePricePoints.last();
    switch (m_normalizationPricePointCalculationMethod) {
    case CandlePricePointCalculationMethod::HLC3: return (maxPrice + minPrice + closePrice)/3;
    default: return -1;
    }
}

void ChannelObserver::processCandleDataChanged()
{
    // calculate necessary things after new data
    QList<double> ema = calculateEMA(m_candlePricePoints);
    if(ema.isEmpty())
        return;
    qsizetype targetChannelLookbackRange = determineLookbackRange(ema);
    if(targetChannelLookbackRange == 0)
        return;
    scalingFactor = targetChannelLookbackRange;
    double priceOnlyNormalizationFactor = getNormalizationFactor();
    if(priceOnlyNormalizationFactor < 1)
        return;
    // calculate additional boxing coefficient for human-like slope calculation
    normalizationFactor = priceOnlyNormalizationFactor;
    QList<double> normalizedPricePoints;
    QList<double> normalizedAndScaledPricePoints;
    for(const auto &value : std::as_const(m_candlePricePoints))
    {
        normalizedPricePoints.append(value/normalizationFactor);
        normalizedAndScaledPricePoints.append(value/normalizationFactor*scalingFactor);
    }
    QLineF normalizedAndScaledRegressionLine = calculateRegressionLine(normalizedAndScaledPricePoints, targetChannelLookbackRange);
    if(normalizedAndScaledRegressionLine.isNull())
        return;
    auto lineAngle = normalizedAndScaledRegressionLine.angle();
    // for stupid qt we have to do this.
    m_channelSlope = lineAngle < 180 ? -lineAngle : 360-lineAngle;
    double standardDeviation = calculateStandardDeviation(m_candlePricePoints, targetChannelLookbackRange);
    double normalizedStandardDeviation = calculateStandardDeviation(normalizedPricePoints, targetChannelLookbackRange);
    if(standardDeviation < 0 || normalizedStandardDeviation < 0)
        return;
    m_normalizedChannelHeight = 2*m_channelWidthSTDDevMultiplier*normalizedStandardDeviation;
    QLineF regressionLine = calculateRegressionLine(m_candlePricePoints, targetChannelLookbackRange);
    if(regressionLine.isNull())
        return;
    m_middleLine = regressionLine;
    m_upperLine.setLine(m_middleLine.x1(), m_middleLine.y1()+m_channelWidthSTDDevMultiplier*standardDeviation, m_middleLine.x2(), m_middleLine.y2()+m_channelWidthSTDDevMultiplier*standardDeviation);
    m_lowerLine.setLine(m_middleLine.x1(), m_middleLine.y1()-m_channelWidthSTDDevMultiplier*standardDeviation, m_middleLine.x2(), m_middleLine.y2()-m_channelWidthSTDDevMultiplier*standardDeviation);
}

quint32 ChannelObserver::emaWorkingPointCount() const
{
    return m_emaWorkingPointCount;
}

void ChannelObserver::setEmaWorkingPointCount(quint32 newEmaWorkingPointCount)
{
    m_emaWorkingPointCount = newEmaWorkingPointCount;
}

quint32 ChannelObserver::emaSmoothingPointCount() const
{
    return m_emaSmoothingPointCount;
}

void ChannelObserver::setEmaSmoothingPointCount(quint32 newEmaSmoothingPointCount)
{
    m_emaSmoothingPointCount = newEmaSmoothingPointCount;
}

QList<double> ChannelObserver::calculateEMA(const QList<double> &candlePricePoints)
{
    QList<double> outReal;
    outReal.resize(candlePricePoints.size());
    int outBegIdx, outNBElement;
    auto retCode = TA_EMA(0,
                          candlePricePoints.size() - 1,
                          candlePricePoints.constData(),
                          static_cast<int>(m_emaSmoothingPointCount),
                          &outBegIdx,
                          &outNBElement,
                          outReal.data());
    if(retCode != TA_SUCCESS)
    {
        recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Failed EMA calculation at TA_EMA function with retCode %1").arg(retCode));
        return QList<double>();
    }
    if(outNBElement < m_emaWorkingPointCount)
    {
        recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("In EMA calculation at TA_EMA function, outNBElement size of %1 is less than the expected %2").arg(outNBElement).arg(m_emaWorkingPointCount));
        return QList<double>();
    }
    return outReal.sliced(0, outNBElement);
}

double ChannelObserver::targetEMARegionFraction() const
{
    return m_targetEMARegionFraction;
}

void ChannelObserver::setTargetEMARegionFraction(double newTargetEMARegionFraction)
{
    m_targetEMARegionFraction = newTargetEMARegionFraction;
}

qsizetype ChannelObserver::determineLookbackRange(const QList<double> &ema)
{
    if(ema.isEmpty())
        return 0;
    double maxEMAValue {ema.first()};
    double minEMAValue {ema.first()};
    for(const auto &emaPointValue : std::as_const(ema))
    {
        if(emaPointValue > maxEMAValue)
            maxEMAValue = emaPointValue;
        else if(emaPointValue < minEMAValue)
            minEMAValue = emaPointValue;
    }
    double totalEMARange = maxEMAValue - minEMAValue;
    double targetEMARange = m_targetEMARegionFraction * totalEMARange;
    double lastPrice = ema.last();
    qsizetype count {0};
    for(auto i = ema.cend(), begin = ema.cbegin(); i != begin;)
    {
        --i;
        const auto &emaPricePoint = *i;
        if(std::abs(emaPricePoint - lastPrice) > targetEMARange)
            break;
        ++count;
    }
    return count;
}

QLineF ChannelObserver::calculateRegressionLine(const QList<double> &candlePricePoints, qsizetype lookbackRange)
{
    if(lookbackRange < 2 || candlePricePoints.size() < lookbackRange)
    {
        recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Failed calculateRegressionLine because candlePricePoints size of %1 and lookbackRange of %2 don't add up").arg(candlePricePoints.size()).arg(lookbackRange));
        return QLineF();
    }
    QList<double> resultArray;
    resultArray.resize(1);
    int outBegIdx, outNBElement;
    auto retCode = TA_LINEARREG_SLOPE(candlePricePoints.size() - 1 - lookbackRange + 1,
                                candlePricePoints.size() - 1,
                                candlePricePoints.constData(),
                                static_cast<int>(lookbackRange),
                                &outBegIdx,
                                &outNBElement,
                                resultArray.data());
    if(retCode != TA_SUCCESS)
    {
        recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Failed RegressionLine Slope calculation at TA_LINEARREG_SLOPE function with retCode %1").arg(retCode));
        return QLineF();
    }
    double regressionSlope = resultArray.first();

    retCode = TA_LINEARREG_INTERCEPT(candlePricePoints.size() - 1 - lookbackRange + 1,
                                      candlePricePoints.size() - 1,
                                      candlePricePoints.constData(),
                                      static_cast<int>(lookbackRange),
                                      &outBegIdx,
                                      &outNBElement,
                                      resultArray.data());
    if(retCode != TA_SUCCESS)
    {
        recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Failed RegressionLine Intercept calculation at TA_LINEARREG_INTERCEPT function with retCode %1").arg(retCode));
        return QLineF();
    }
    double regressionIntercept = resultArray.first();
    return QLineF {static_cast<double>(candlePricePoints.size() - 1 - lookbackRange + 1), regressionIntercept, static_cast<double>(candlePricePoints.size()-1), regressionSlope*(lookbackRange-1)+regressionIntercept};
}

double ChannelObserver::channelSlope() const
{
    return m_channelSlope;
}

double ChannelObserver::calculateStandardDeviation(const QList<double> &candlePricePoints, qsizetype lookbackRange)
{
    if(lookbackRange < 2 || candlePricePoints.size() < lookbackRange)
    {
        recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Failed calculateStandardDeviation because candlePricePoints size of %1 and lookbackRange of %2 don't add up").arg(candlePricePoints.size()).arg(lookbackRange));
        return -1;
    }
    QList<double> resultArray;
    resultArray.resize(1);
    int outBegIdx, outNBElement;
    auto retCode = TA_STDDEV(candlePricePoints.size() - 1 - lookbackRange + 1,
                             candlePricePoints.size() - 1,
                             candlePricePoints.constData(),
                             static_cast<int>(lookbackRange),
                             1,
                             &outBegIdx,
                             &outNBElement,
                             resultArray.data());
    if(retCode != TA_SUCCESS)
    {
        recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Failed calculateStandardDeviation calculation at TA_STDDEV function with retCode %1").arg(retCode));
        return -1;
    }
    return resultArray.first();
}

double ChannelObserver::normalizedChannelHeight() const
{
    return m_normalizedChannelHeight;
}

double ChannelObserver::channelWidthSTDDevMultiplier() const
{
    return m_channelWidthSTDDevMultiplier;
}

void ChannelObserver::setChannelWidthSTDDevMultiplier(double newChannelWidthSTDDevMultiplier)
{
    m_channelWidthSTDDevMultiplier = newChannelWidthSTDDevMultiplier;
}
