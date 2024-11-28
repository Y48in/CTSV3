#ifndef CANDLEOBSERVER_H
#define CANDLEOBSERVER_H

#include <QObject>
#include <QMap>
#include <QDateTime>
#include <QTimer>
#include <QSet>
#include <QHash>
#include <QSharedPointer>

#include "Timeframe.h"
#include "logger.h"
#include "CandleData.h"
#include "ICandleObserverModule.h"

class CandleObserver : public QObject
{
    Q_OBJECT
public:
    explicit CandleObserver(Timeframe::TimeframeEnum timeframe, QSharedPointer<QDateTime> customCurrentDateTime = QSharedPointer<QDateTime>(), QObject *parent = nullptr);

    void setCandleData(QMap<QDateTime, CandleData> data);
    bool addNewCandle(const QDateTime &candleOpenTime, const CandleData &candleData);

    quint32 totalWorkingCandleCount() const;
    void setTotalWorkingCandleCount(quint32 newTotalWorkingCandleCount);
    void setBatchFetchCandleCount(quint32 newBatchFetchCandleCount);
    bool isInitialized() const;
    const QMap<QDateTime, CandleData> & sourceCandles() const;
    QSharedPointer<ICandleObserverModule> getObserverModule(CandleObserverModuleType::CandleObserverModuleTypeEnum moduleType) const;
    void setObserverModule(CandleObserverModuleType::CandleObserverModuleTypeEnum moduleType, QSharedPointer<ICandleObserverModule> moduleSptr);

signals:
    void initialized();
    void requestCandleData(QDateTime start, QDateTime end);
    void candleClosed(QDateTime candleOpenTime, CandleData candleData);

    void firstEntryRemoved(QDateTime candleOpenTime, CandleData candleData);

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
    QMap<QDateTime, CandleData> m_sourceCandles;
    bool m_isInitialized {false};
    void processLastCandleData();
    bool lastOpenCandleValid {false};
    CandleData m_lastOpenCandleData;
    QDateTime m_lastOpenCandleTime;
    QDateTime fetchTime;
    quint32 m_totalWorkingCandleCount {500};
    quint32 m_batchFetchCandleCount {1000};
    void setIsInitialized(bool newIsInitialized);
    inline void removeFirstEntry();

    QHash<CandleObserverModuleType::CandleObserverModuleTypeEnum, QSharedPointer<ICandleObserverModule> > candleObserverModules;
};

#endif // CANDLEOBSERVER_H
