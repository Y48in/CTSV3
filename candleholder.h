#ifndef CANDLEHOLDER_H
#define CANDLEHOLDER_H

#include <QObject>
#include <QMap>
#include <QDateTime>
#include <QTimer>

#include "logger.h"
#include "Timeframe.h"
#include "CandleData.h"

class CandleHolder : public QObject
{
    Q_OBJECT
public:
    explicit CandleHolder(Timeframe::TimeframeEnum timeframe, QObject *parent = nullptr);

    void setCandleData(QMap<QDateTime, CandleData> data);
    bool addNewCandle(const QDateTime &candleOpenTime, const CandleData &candleData);

    bool isInitialized() const;
    void setIsInitialized(bool newIsInitialized);

    quint32 totalWorkingCandleCount() const;
    void setTotalWorkingCandleCount(quint32 newTotalWorkingCandleCount);

    const QMap<QDateTime, CandleData> & candleData() const;

signals:
    void initialized();
    void requestCandleData(QDateTime start, QDateTime end);
    void candleClosed();

private slots:
    void requestMissingCandleData();

private:
    Logger *m_logger {Logger::instance()};
    inline void recordLog(const Logger::LogSeverity &severity, const Logger::LogCategory &category, const QString &message) const
    {
        m_logger->recordLog(Logger::LogDetails {QStringLiteral("ChannelObserver %1").arg(Timeframe::getStringRepresentation(m_timeframe)), severity, category, message});
    }
    Timeframe::TimeframeEnum m_timeframe;
    QTimer dataFetchTimer;
    QMap<QDateTime, CandleData> m_candleData;
    bool m_isInitialized {false};
    bool lastOpenCandleValid {false};
    CandleData lastOpenCandleData;
    QDateTime lastOpenCandleTime;
    quint32 m_totalWorkingCandleCount {4};
    quint32 m_batchFetchCandleCount {4};
};

#endif // CANDLEHOLDER_H
