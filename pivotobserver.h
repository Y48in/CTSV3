#ifndef PIVOTOBSERVER_H
#define PIVOTOBSERVER_H

#include <QObject>
#include <QMap>
#include <QDateTime>
#include <QTimer>
#include <QSet>

#include "Timeframe.h"
#include "logger.h"
#include "CandleData.h"
#include "CandlePricePointCalculationMethod.h"
#include "ReliableDouble.h"

class PivotObserver : public QObject
{
    Q_OBJECT
public:
    explicit PivotObserver(Timeframe::TimeframeEnum timeframe, QObject *parent = nullptr);

    void setCandleData(QMap<QDateTime, CandleData> data);
    bool addNewCandle(const QDateTime &candleOpenTime, const CandleData &candleData);

    quint32 totalWorkingCandleCount() const;
    void setTotalWorkingCandleCount(quint32 newTotalWorkingCandleCount);

    bool isInitialized() const;
    void setIsInitialized(bool newIsInitialized);

    bool hasUpperResistance() const;
    double upperResistanceMiddleValue() const;
    bool hasLowerSupport() const;
    double lowerSupportMiddleValue() const;

    double allTimeHighInProbedCandles() const;

    bool isInsideSupportLevel(CandleData smallerTimeframeCandle) const;
    bool isInsideResistanceLevel(CandleData smallerTimeframeCandle) const;

signals:
    void initialized();
    void requestCandleData(QDateTime start, QDateTime end);
    void resistanceBroke();

private slots:
    void requestMissingCandleData();

private:
    Logger *m_logger {Logger::instance()};
    inline void recordLog(const Logger::LogSeverity &severity, const Logger::LogCategory &category, const QString &message) const
    {
        m_logger->recordLog(Logger::LogDetails {QStringLiteral("ChannelObserver %1").arg(Timeframe::getStringRepresentation(m_timeframe)), severity, category, message});
    }
    Timeframe::TimeframeEnum m_timeframe;

    struct ObserverData {
        CandleData candleData;
        double pricePoint;
    };
    QTimer dataFetchTimer;
    QMap<QDateTime, ObserverData> m_observerData;
    inline double getPricePoint(const CandleData &candleData, CandlePricePointCalculationMethod::CandlePricePointCalculationMethodEnum calculationMethod) const;
    bool m_isInitialized {false};
    void processLastCandleData();
    bool lastOpenCandleValid {false};
    CandleData lastOpenCandleData;
    QDateTime lastOpenCandleTime;
    quint32 m_totalWorkingCandleCount {4000};
    bool m_isFirstSuccessfulFetch {true};
    quint32 m_batchFetchCandleCount {1000};
    quint32 m_slidingWindowSize {50};
    struct ResistanceSupportLevelDetails {
        // for extra information only. not used in decision making
        bool isSupport;
        QSet<QDateTime> correspondingCandleTimes;
        QDateTime lastCandleTime;
        quint8 numberOfClosedCandlesOnOppositeSide {0};
        CandleData lastCandle;
    };
    // key is the middle price of the resistance level
    QMap<ReliableDouble, ResistanceSupportLevelDetails> resistanceLevels;
    QHash<QDateTime, ReliableDouble> lastCandleTimeToResistantLevelHash;
    // key is the middle price of the support level
    QMap<ReliableDouble, ResistanceSupportLevelDetails> supportLevels;
    QHash<QDateTime, ReliableDouble> lastCandleTimeToSupportLevelHash;
    inline void removeFirstEntry();
    double m_identicalLevelsComparisonThreshold {0.03};
    double m_allTimeHighInProbedCandles {0};
};

#endif // PIVOTOBSERVER_H
