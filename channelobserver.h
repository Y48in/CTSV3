#ifndef CHANNELOBSERVER_H
#define CHANNELOBSERVER_H

#include <QObject>
#include <QMap>
#include <QDateTime>
#include <QList>
#include <QtGlobal>
#include <QLineF>

#include "logger.h"
#include "Timeframe.h"
#include "CandleData.h"

class CandlePricePointCalculationMethod : public QObject
{
    Q_OBJECT
public:
    enum CandlePricePointCalculationMethodEnum {
        Open,
        HLC3
    };
    Q_ENUM(CandlePricePointCalculationMethodEnum)
};

class ChannelObserver : public QObject
{
    Q_OBJECT
public:
    explicit ChannelObserver(Timeframe::TimeframeEnum timeframe, QObject *parent = nullptr);

    quint32 requiredCandlePoints() const;
    const QMap<QDateTime, CandleData> &candleData() const;
    void setCandleData(const QMap<QDateTime, CandleData> &newCandleData);
    // whenever this returns false, we should wait and first call setCandleData, then we can call this again normally
    bool addNewCandle(const QDateTime &candleOpenTime, const CandleData &candleData);

    quint32 emaSmoothingPointCount() const;
    void setEmaSmoothingPointCount(quint32 newEmaSmoothingPointCount);

    quint32 emaWorkingPointCount() const;
    void setEmaWorkingPointCount(quint32 newEmaWorkingPointCount);

    double targetEMARegionFraction() const;
    void setTargetEMARegionFraction(double newTargetEMARegionFraction);

    double channelWidthSTDDevMultiplier() const;
    void setChannelWidthSTDDevMultiplier(double newChannelWidthSTDDevMultiplier);

    double proximityThreshold() const;
    void setProximityThreshold(double newProximityThreshold);

    double priceSlope() const;
    double normalizedPriceSlope() const;
    double channelHeight() const;
    double normalizedChannelHeight() const;
    // whether the target price point is inside channel. assumed the price point is after last closed candle (assume the last candle is always open)
    bool isInsideChannel(double pricePoint) const;
    bool isOverChannel(double pricePoint) const;
    bool isUnderChannel(double pricePoint) const;
    bool isNearTop(double pricePoint) const;
    bool isNearBottom(double pricePoint) const;

    QSet<quint32> requiredEMAs() const;
    void setRequiredEMAs(const QSet<quint32> &newRequiredEMAs);

    QHash<quint32, QList<double> > allEMAData() const;
    QList<double> getEMAData(quint32 smoothingRange) const;

    QLineF middleLine() const;
    QLineF upperLine() const;
    QLineF lowerLine() const;
    qsizetype targetChannelLookbackRange() const;
    double normalizationFactor() const;

signals:
    // emitted if the new candle open time is not what we expected. will not be emitted again at the moment that we replace all candle data
    void missedDataSequence();

private:
    Logger *m_logger {Logger::instance()};
    inline void recordLog(const Logger::LogSeverity &severity, const Logger::LogCategory &category, const QString &message) const
    {
        m_logger->recordLog(Logger::LogDetails {QStringLiteral("ChannelObserver %1").arg(Timeframe::getStringRepresentation(m_timeframe)), severity, category, message});
    }
    Timeframe::TimeframeEnum m_timeframe;
    QSet<quint32> m_requiredEMAs;
    // key is smoothing range
    QHash<quint32, QList<double> > m_allEMAData;
    QMap<QDateTime, CandleData> m_candleData;
    CandlePricePointCalculationMethod::CandlePricePointCalculationMethodEnum m_candlePricePointCalculationMethod {CandlePricePointCalculationMethod::HLC3};
    inline double getPricePoint(const CandleData &candleData) const;
    CandlePricePointCalculationMethod::CandlePricePointCalculationMethodEnum m_normalizationPricePointCalculationMethod {CandlePricePointCalculationMethod::Open};
    inline double getNormalizationFactor(const QList<double> &candlePricePoints, qsizetype lookbackRange) const;
    QList<double> m_candlePricePoints;
    void processCandleDataChanged();
    quint32 m_emaWorkingPointCount {200};
    quint32 m_emaSmoothingPointCount {200};
    QList<double> calculateEMA(const QList<double> &candlePricePoints, quint32 emaSmoothingPointCount, quint32 emaWorkingPointCount);
    double m_targetEMARegionFraction {0.3};
    // return how many of the last data points we need
    qsizetype determineLookbackRange(const QList<double> &ema);
    qsizetype m_targetChannelLookbackRange {0};
    double m_normalizationFactor;
    // qsizetype scalingFactor;
    QLineF calculateRegressionLine(const QList<double> &candlePricePoints, qsizetype lookbackRange);
    QLineF m_middleLine;
    double m_priceSlope;
    double m_normalizedPriceSlope;
    QLineF m_upperLine;
    QLineF m_lowerLine;
    double calculateStandardDeviation(const QList<double> &candlePricePoints, qsizetype lookbackRange);
    double m_channelWidthSTDDevMultiplier {2};
    double m_channelHeight;
    double m_normalizedChannelHeight;
    double m_proximityThreshold {0.1};
    // double distanceToLine(const QPointF &point, const QPointF &linePoint1, const QPointF &linePoint2) {
    //     // Calculate A, B, and C for the line equation Ax + By + C = 0
    //     double A = linePoint2.y() - linePoint1.y();
    //     double B = linePoint1.x() - linePoint2.x();
    //     double C = linePoint2.x() * linePoint1.y() - linePoint1.x() * linePoint2.y();

    //     // Calculate the distance from the point to the line
    //     double numerator = qAbs(A * point.x() + B * point.y() + C);
    //     double denominator = qSqrt(A * A + B * B);

    //     return numerator / denominator;
    // }
};

#endif // CHANNELOBSERVER_H
