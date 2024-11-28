#ifndef PIVOTOBSERVER_H
#define PIVOTOBSERVER_H

#include <QObject>
#include <QMap>
#include <QDateTime>
#include <QTimer>
#include <QSet>
#include <QHash>
#include <set>

#include "Timeframe.h"
#include "logger.h"
#include "CandleData.h"
#include "CandlePricePointCalculationMethod.h"
#include "ReliableDouble.h"

struct PivotObserverSliderConfig
{
    double identicalLevelsComparisonThreshold {0.01};
};

class PivotObserver : public QObject
{
    Q_OBJECT
public:
    struct ObserverData {
        CandleData candleData;
        double pricePoint;
    };
    explicit PivotObserver(QHash<quint32, PivotObserverSliderConfig> sliderWindowConfigs, Timeframe::TimeframeEnum timeframe, QSharedPointer<QDateTime> customCurrentDateTime = QSharedPointer<QDateTime>(), QObject *parent = nullptr);

    QSet<quint32> requiredEMAs() const;
    void setRequiredEMAs(const QSet<quint32> &newRequiredEMAs);

    QHash<quint32, QList<double> > allEMAData() const;
    QList<double> getEMAData(quint32 smoothingRange) const;

    void setCandleData(QMap<QDateTime, CandleData> data);
    bool addNewCandle(const QDateTime &candleOpenTime, const CandleData &candleData);

    quint32 totalWorkingCandleCount() const;
    void setTotalWorkingCandleCount(quint32 newTotalWorkingCandleCount);

    bool isInitialized() const;
    void setIsInitialized(bool newIsInitialized);

    bool hasUpperResistance(quint32 targetSliderWindowSize) const;
    double upperResistanceLine(quint32 targetSliderWindowSize) const;
    // CandleData upperResistanceCandle(quint32 targetSliderWindowSize) const;
    bool hasLowerSupport(quint32 targetSliderWindowSize) const;
    double lowerSupportLine(quint32 targetSliderWindowSize) const;
    // CandleData lowerSupportCandle(quint32 targetSliderWindowSize) const;

    double allTimeHighInProbedCandles() const;

    // bool isInsideSupportLevel(quint32 targetSliderWindowSize, CandleData smallerTimeframeCandle) const;
    // bool isInsideResistanceLevel(quint32 targetSliderWindowSize, CandleData smallerTimeframeCandle) const;

    bool isTrendRising(quint32 targetSliderWindowSize) const;
    bool isTrendFalling(quint32 targetSliderWindowSize) const;

    CandleData lastOpenCandleData() const;
    QDateTime lastOpenCandleTime() const;

    const QMap<QDateTime, ObserverData> & observerData() const;

    void setBatchFetchCandleCount(quint32 newBatchFetchCandleCount);

    void checkSmallerCandleClosedOnOppositeSide(const QDateTime &smallerCandleOpenTime, const CandleData &smallerCandleData);

signals:
    void initialized();
    void requestCandleData(QDateTime start, QDateTime end);
    void resistanceBroke(quint32 sliderWindowSize);
    void candleClosed(QDateTime candleOpenTime, CandleData candleData);

private slots:
    void requestMissingCandleData();

private:
    QSharedPointer<QDateTime> m_customCurrentDateTime;
    Logger *m_logger {Logger::instance()};
    inline void recordLog(const Logger::LogSeverity &severity, const Logger::LogCategory &category, const QString &message) const
    {
        m_logger->recordLog(Logger::LogDetails {QStringLiteral("ChannelObserver %1").arg(Timeframe::getStringRepresentation(m_timeframe)), severity, category, message});
    }
    Timeframe::TimeframeEnum m_timeframe;

    QTimer dataFetchTimer;
    QMap<QDateTime, ObserverData> m_observerData;
    inline double getPricePoint(const CandleData &candleData, CandlePricePointCalculationMethod::CandlePricePointCalculationMethodEnum calculationMethod) const;
    bool m_isInitialized {false};
    void processLastCandleData();
    bool lastOpenCandleValid {false};
    CandleData m_lastOpenCandleData;
    QDateTime m_lastOpenCandleTime;
    QDateTime fetchTime;
    quint32 m_totalWorkingCandleCount {500};
    quint32 m_batchFetchCandleCount {1000};
    struct ResistanceSupportLevelDetails {
        // for extra information only. not used in decision making
        bool isSupport;
        std::set<QDateTime> correspondingCandleTimes;
        QDateTime lastCandleTime;
        quint8 numberOfSmallerClosedCandlesOnOppositeSide {0};
        CandleData lastCandle;
    };
    class SliderTrendDetector
    {
    public:
        void newMinimum(QDateTime candleTriggerTime, CandleData candle)
        {
            if(minimums.size() == 2)
                minimums.erase(minimums.cbegin());
            minimums.insert(candleTriggerTime, candle);
        }
        void newMaximum(QDateTime candleTriggerTime, CandleData candle)
        {
            if(maximums.size() == 2)
                maximums.erase(maximums.cbegin());
            maximums.insert(candleTriggerTime, candle);
        }
        CandleData lastMinimum() const
        {
            if(minimums.isEmpty())
                return CandleData();
            return std::prev(minimums.cend(), 1).value();
        }
        bool isTrendRising() const
        {
            if(minimums.size() < 2 || maximums.size() < 2)
                return false;
            auto isRising = [&](QHash<QDateTime, CandleData>::const_iterator it) {
                double previousUpperBound = std::min(it->closePrice, it->openPrice);
                double previousLowerBound = it->lowestPrice;
                ++it;
                double newUpperBound = std::min(it->closePrice, it->openPrice);
                double newLowerBound = it->lowestPrice;
                return newLowerBound >= previousLowerBound;
            };
            bool minimumsRising = isRising(minimums.cbegin());
            bool maximumsRising = isRising(maximums.cbegin());
            return minimumsRising && maximumsRising;
        }
        bool isTrendFalling() const
        {
            if(minimums.size() < 2 || maximums.size() < 2)
                return false;
            auto isRising = [&](QHash<QDateTime, CandleData>::const_iterator it) {
                double previousUpperBound = it->highestPrice;
                double previousLowerBound = std::max(it->closePrice, it->openPrice);
                ++it;
                double newUpperBound = it->highestPrice;
                double newLowerBound = std::max(it->closePrice, it->openPrice);
                return newUpperBound >= previousUpperBound;
            };
            bool minimumsFalling = isRising(minimums.cbegin());
            bool maximumsFalling = isRising(maximums.cbegin());
            return minimumsFalling && maximumsFalling;
        }
    private:
        QHash<QDateTime, CandleData> minimums;
        QHash<QDateTime, CandleData> maximums;
    };
    struct SliderProcessor
    {
        SliderProcessor(quint32 windowSize)
            : m_sliderWindowSize(windowSize)
        {}
        quint32 m_sliderWindowSize;
        // key is the middle price of the resistance level
        QMap<ReliableDouble, ResistanceSupportLevelDetails> resistanceLevels;
        QHash<QDateTime, ReliableDouble> lastCandleTimeToResistantLevelHash;
        // key is the middle price of the support level
        QMap<ReliableDouble, ResistanceSupportLevelDetails> supportLevels;
        QHash<QDateTime, ReliableDouble> lastCandleTimeToSupportLevelHash;
        double m_identicalLevelsComparisonThreshold {0.01};
        QScopedPointer<SliderTrendDetector> trendDetector {new SliderTrendDetector};
    };
    QHash<quint32, QSharedPointer<SliderProcessor> > sliders;
    void insertLevel(const SliderProcessor &sliderData, QMap<ReliableDouble, ResistanceSupportLevelDetails> &levelsHash, QHash<QDateTime, ReliableDouble> &timeToLevelsHash, QDateTime levelLastTriggerTime, const CandleData &lastCandle, bool isSupport);
    void transferLevel(const SliderProcessor &sliderData, QMap<ReliableDouble, ResistanceSupportLevelDetails> &fromLevelHash, QHash<QDateTime, ReliableDouble> &fromTimeToLevelHash, QMap<ReliableDouble, ResistanceSupportLevelDetails>::iterator fromIt
                       , QMap<ReliableDouble, ResistanceSupportLevelDetails> &toLevelHash, QHash<QDateTime, ReliableDouble> &toTimeToLevelHash, bool isEndTargetSupport);
    inline void removeFirstEntry();
    double m_allTimeHighInProbedCandles {0};

    QList<double> m_candlePricePoints;
    QSet<quint32> m_requiredEMAs;
    QHash<quint32, QList<double> > m_allEMAData;
    QList<double> calculateEMA(const QList<double> &candlePricePoints, quint32 emaSmoothingPointCount, quint32 emaWorkingPointCount);
};

#endif // PIVOTOBSERVER_H
