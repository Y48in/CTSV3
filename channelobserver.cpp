#include "channelobserver.h"
#include <ta_libc.h>

ChannelObserver::ChannelObserver(Timeframe::TimeframeEnum timeframe, QObject *parent)
    : QObject{parent}
    , m_timeframe(timeframe)
{}

quint32 ChannelObserver::requiredCandlePoints() const
{
    return m_emaSmoothingPointCount-1 + m_emaWorkingPointCount;
}

const QMap<QDateTime, CandleData> &ChannelObserver::candleData() const
{
    return m_candleData;
}

void ChannelObserver::setCandleData(const QMap<QDateTime, CandleData> &newCandleData)
{
    if(newCandleData.size() < m_emaSmoothingPointCount-1 + m_emaWorkingPointCount)
    {
        recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("In setCandleData, newCandleData has size of %1. expected %2 (m_emaSmoothingPointCount=%3, m_emaWorkingPointCount=%4)").arg(newCandleData.size()).arg(m_emaSmoothingPointCount-1 + m_emaWorkingPointCount).arg(m_emaSmoothingPointCount).arg(m_emaWorkingPointCount));
        return;
    }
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
    if(thisIntervalMS == Timeframe::getCandleIntervalMS(m_timeframe))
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
        else if(thisIntervalMS < Timeframe::getCandleIntervalMS(m_timeframe))
        {
            m_candleData.last() = candleData;
            m_candlePricePoints.last() = getPricePoint(candleData);
            processCandleDataChanged();
            return true;
        }
        // if interval is between 1 and 2 candles away, it means the previous candle has been closed. so we append this as the new open candle for the next timeframe
        else if(thisIntervalMS < 2*Timeframe::getCandleIntervalMS(m_timeframe))
        {
            m_candleData.insert(candleOpenTime, candleData);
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

double ChannelObserver::getNormalizationFactor(const QList<double> &candlePricePoints, qsizetype lookbackRange) const
{
    if(candlePricePoints.isEmpty() || candlePricePoints.size() < lookbackRange)
        return -1;
    double maxPrice = candlePricePoints.first();
    double minPrice = candlePricePoints.first();
    for(auto i = std::prev(candlePricePoints.cend(), lookbackRange); i != candlePricePoints.cend(); ++i)
    {
        const auto &price = *i;
        if(price > maxPrice)
            maxPrice = price;
        else if(price < minPrice)
            minPrice = price;
    }
    // double openPrice = candlePricePoints.first();
    double closePrice = candlePricePoints.last();
    switch (m_normalizationPricePointCalculationMethod) {
    case CandlePricePointCalculationMethod::HLC3: return (maxPrice + minPrice + closePrice)/3;
    default: return -1;
    }
}

void ChannelObserver::processCandleDataChanged()
{
    // calculate necessary things after new data
    QList<double> ema = calculateEMA(m_candlePricePoints, m_emaSmoothingPointCount, m_emaWorkingPointCount);
    if(ema.isEmpty())
        return;
    m_targetChannelLookbackRange = determineLookbackRange(ema);
    if(m_targetChannelLookbackRange <= 0)
        return;
    // qDebug() << "targetChannelLookbackRange: " << targetChannelLookbackRange;
    // calculate additional boxing coefficient for human-like slope calculation
    // scalingFactor = targetChannelLookbackRange;
    // double priceOnlyNormalizationFactor = getNormalizationFactor(m_candlePricePoints, targetChannelLookbackRange);
    // if(priceOnlyNormalizationFactor < 1)
    //     return;
    // normalizationFactor = priceOnlyNormalizationFactor;
    switch (m_normalizationPricePointCalculationMethod) {
    case CandlePricePointCalculationMethod::Open:
        m_normalizationFactor = m_candlePricePoints[m_candlePricePoints.size()-m_targetChannelLookbackRange];
        break;
    default:
        return;
    }
    // qDebug() << "normalizationFactor: " << normalizationFactor;
    // QList<double> normalizedAndScaledPricePoints;
    // for(const auto &value : std::as_const(m_candlePricePoints))
    // {
    //     normalizedAndScaledPricePoints.append(value/normalizationFactor*scalingFactor);
    // }
    // QLineF normalizedAndScaledRegressionLine = calculateRegressionLine(normalizedAndScaledPricePoints, m_targetChannelLookbackRange);
    // if(normalizedAndScaledRegressionLine.isNull())
    //     return;
    // auto lineAngle = normalizedAndScaledRegressionLine.angle();
    // // for stupid qt we have to do this.
    // m_channelSlope = lineAngle < 180 ? -lineAngle : 360-lineAngle;
    // qDebug() << "channelSlope: " << m_channelSlope;
    double standardDeviation = calculateStandardDeviation(m_candlePricePoints, m_targetChannelLookbackRange);
    if(standardDeviation < 0)
        return;
    // qDebug() << "standardDeviation: " << standardDeviation;
    m_channelHeight = 2*m_channelWidthSTDDevMultiplier*standardDeviation;
    // qDebug() << "m_channelHeight: " << m_channelHeight;
    m_normalizedChannelHeight = m_channelHeight/m_normalizationFactor;
    // qDebug() << "m_normalizedChannelHeight: " << m_normalizedChannelHeight;
    QLineF regressionLine = calculateRegressionLine(m_candlePricePoints, m_targetChannelLookbackRange);
    if(regressionLine.isNull())
        return;
    // double priceLineAngle = regressionLine.angle();
    // qDebug() << "priceLineAngle: " << priceLineAngle;
    // // for stupid qt we have to do this.
    // m_priceSlope = priceLineAngle < 180 ? -priceLineAngle : 360-priceLineAngle;

    // qDebug() << "regressionLine.y2(): " << regressionLine.y2();
    // qDebug() << "regressionLine.y1(): " << regressionLine.y1();
    // qDebug() << "regressionLine.x2(): " << regressionLine.x2();
    // qDebug() << "regressionLine.x1(): " << regressionLine.x1();
    m_priceSlope = (regressionLine.y2()-regressionLine.y1())/(regressionLine.x2()-regressionLine.x1());
    // qDebug() << "m_priceSlope: " << m_priceSlope;
    m_middleLine = regressionLine;
    // QLineF normalizedMiddleLine {m_middleLine.x1(), m_middleLine.y1()/normalizationFactor, m_middleLine.x2(), m_middleLine.y2()/normalizationFactor};
    // double normalizedPriceLineAngle = normalizedMiddleLine.angle();
    // m_normalizedPriceSlope = normalizedPriceLineAngle < 180 ? -normalizedPriceLineAngle : 360-normalizedPriceLineAngle;
    m_normalizedPriceSlope = m_priceSlope/m_normalizationFactor;
    // qDebug() << "m_normalizedPriceSlope: " << m_normalizedPriceSlope;
    m_upperLine.setLine(m_middleLine.x1(), m_middleLine.y1()+m_channelWidthSTDDevMultiplier*standardDeviation, m_middleLine.x2(), m_middleLine.y2()+m_channelWidthSTDDevMultiplier*standardDeviation);
    // qDebug() << "m_upperLine.y2: " << m_upperLine.y2();
    m_lowerLine.setLine(m_middleLine.x1(), m_middleLine.y1()-m_channelWidthSTDDevMultiplier*standardDeviation, m_middleLine.x2(), m_middleLine.y2()-m_channelWidthSTDDevMultiplier*standardDeviation);
    // qDebug() << "m_lowerLine.y2: " << m_lowerLine.y2();
    // {
    //     double nearTopThreshold = m_upperLine.y2()-m_proximityThreshold*m_channelHeight;
    //     qDebug() << "near top threshold:" << nearTopThreshold;
    //     double nearbotThreshold = m_lowerLine.y2()+m_proximityThreshold*m_channelHeight;
    //     qDebug() << "near bot threshold:" << nearbotThreshold;
    // }
    for(const auto &smoothingRange : std::as_const(m_requiredEMAs))
    {
        if(m_candlePricePoints.size() < smoothingRange)
            continue;
        calculateEMA(m_candlePricePoints, smoothingRange, m_candlePricePoints.size()-smoothingRange+1);
    }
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

QList<double> ChannelObserver::calculateEMA(const QList<double> &candlePricePoints, quint32 emaSmoothingPointCount, quint32 emaWorkingPointCount)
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
        recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("In EMA calculation at TA_EMA function, outNBElement size of %1 is less than the expected %2").arg(outNBElement).arg(m_emaWorkingPointCount));
        return QList<double>();
    }
    m_allEMAData[emaSmoothingPointCount] = outReal.sliced(0, outNBElement);
    return m_allEMAData[emaSmoothingPointCount];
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

qsizetype ChannelObserver::targetChannelLookbackRange() const
{
    return m_targetChannelLookbackRange;
}

double ChannelObserver::normalizationFactor() const
{
    return m_normalizationFactor;
}

QLineF ChannelObserver::calculateRegressionLine(const QList<double> &candlePricePoints, qsizetype lookbackRange)
{
    if(lookbackRange < 2 || candlePricePoints.size() < lookbackRange)
    {
        recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Failed calculateRegressionLine because candlePricePoints size of %1 and lookbackRange of %2 don't add up").arg(candlePricePoints.size()).arg(lookbackRange));
        return QLineF();
    }
    // qDebug() << "input:";
    // for(const auto &value : candlePricePoints.sliced(candlePricePoints.size()-lookbackRange))
    // {
    //     qDebug() << value;
    // }
    QList<double> resultArray;
    resultArray.resize(candlePricePoints.size());
    int outBegIdx, outNBElement;
    auto retCode = TA_LINEARREG_SLOPE(candlePricePoints.size() - 1 - lookbackRange + 1,
                                candlePricePoints.size() - 1,
                                candlePricePoints.constData(),
                                static_cast<int>(lookbackRange),
                                &outBegIdx,
                                &outNBElement,
                                resultArray.data());
    // qDebug() << "slope:";
    // for(const auto &value : resultArray)
    // {
    //     qDebug() << value;
    // }
    if(retCode != TA_SUCCESS)
    {
        recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Failed RegressionLine Slope calculation at TA_LINEARREG_SLOPE function with retCode %1").arg(retCode));
        return QLineF();
    }
    double regressionSlope = resultArray[lookbackRange-1];

    retCode = TA_LINEARREG_INTERCEPT(candlePricePoints.size() - 1 - lookbackRange + 1,
                                      candlePricePoints.size() - 1,
                                      candlePricePoints.constData(),
                                      static_cast<int>(lookbackRange),
                                      &outBegIdx,
                                      &outNBElement,
                                      resultArray.data());
    // qDebug() << "Intercept:";
    // for(const auto &value : resultArray)
    // {
    //     qDebug() << value;
    // }
    if(retCode != TA_SUCCESS)
    {
        recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Failed RegressionLine Intercept calculation at TA_LINEARREG_INTERCEPT function with retCode %1").arg(retCode));
        return QLineF();
    }
    double regressionIntercept = resultArray[lookbackRange-1];
    return QLineF {static_cast<double>(candlePricePoints.size() - 1 - lookbackRange + 1), regressionIntercept, static_cast<double>(candlePricePoints.size()-1), regressionSlope*(lookbackRange-1)+regressionIntercept};
}

QLineF ChannelObserver::lowerLine() const
{
    return m_lowerLine;
}

QLineF ChannelObserver::upperLine() const
{
    return m_upperLine;
}

QLineF ChannelObserver::middleLine() const
{
    return m_middleLine;
}

double ChannelObserver::priceSlope() const
{
    return m_priceSlope;
}

double ChannelObserver::normalizedPriceSlope() const
{
    return m_normalizedPriceSlope;
}

double ChannelObserver::calculateStandardDeviation(const QList<double> &candlePricePoints, qsizetype lookbackRange)
{
    if(lookbackRange < 2 || candlePricePoints.size() < lookbackRange)
    {
        recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Failed calculateStandardDeviation because candlePricePoints size of %1 and lookbackRange of %2 don't add up").arg(candlePricePoints.size()).arg(lookbackRange));
        return -1;
    }
    QList<double> resultArray;
    resultArray.resize(candlePricePoints.size());
    int outBegIdx, outNBElement;
    // qDebug() << "input:";
    // for(const auto &value : candlePricePoints.sliced(candlePricePoints.size()-lookbackRange))
    // {
    //     qDebug() << value;
    // }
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
    // qDebug() << "stddev:";
    // qDebug() << "lookbackRange" << lookbackRange;
    // qDebug() << "outBegIdx" << outBegIdx;
    // qDebug() << "outNBElement" << outNBElement;
    // for(const auto &value : resultArray)
    // {
    //     qDebug() << value;
    // }
    // qDebug() << "result: " << resultArray[lookbackRange-1];
    return resultArray[lookbackRange-1];
}

double ChannelObserver::channelHeight() const
{
    return m_channelHeight;
}

double ChannelObserver::normalizedChannelHeight() const
{
    return m_normalizedChannelHeight;
}

bool ChannelObserver::isInsideChannel(double pricePoint) const
{
    return pricePoint <= m_upperLine.y2() && pricePoint >= m_lowerLine.y2();
}

bool ChannelObserver::isOverChannel(double pricePoint) const
{
    return pricePoint > m_upperLine.y2();
}

bool ChannelObserver::isUnderChannel(double pricePoint) const
{
    return pricePoint < m_lowerLine.y2();
}

bool ChannelObserver::isNearTop(double pricePoint) const
{
    double distanceFromTopLine = std::abs(pricePoint - m_upperLine.y2());
    return distanceFromTopLine/m_channelHeight <= m_proximityThreshold;
}

bool ChannelObserver::isNearBottom(double pricePoint) const
{
    double distanceFromBottomLine = std::abs(pricePoint - m_lowerLine.y2());
    return distanceFromBottomLine/m_channelHeight <= m_proximityThreshold;
}

QSet<quint32> ChannelObserver::requiredEMAs() const
{
    return m_requiredEMAs;
}

void ChannelObserver::setRequiredEMAs(const QSet<quint32> &newRequiredEMAs)
{
    m_requiredEMAs = newRequiredEMAs;
}

QHash<quint32, QList<double> > ChannelObserver::allEMAData() const
{
    return m_allEMAData;
}

QList<double> ChannelObserver::getEMAData(quint32 smoothingRange) const
{
    if(!m_allEMAData.contains(smoothingRange))
        return QList<double>();
    return m_allEMAData[smoothingRange];
}

double ChannelObserver::channelWidthSTDDevMultiplier() const
{
    return m_channelWidthSTDDevMultiplier;
}

void ChannelObserver::setChannelWidthSTDDevMultiplier(double newChannelWidthSTDDevMultiplier)
{
    m_channelWidthSTDDevMultiplier = newChannelWidthSTDDevMultiplier;
}

double ChannelObserver::proximityThreshold() const
{
    return m_proximityThreshold;
}

void ChannelObserver::setProximityThreshold(double newProximityThreshold)
{
    m_proximityThreshold = newProximityThreshold;
}
