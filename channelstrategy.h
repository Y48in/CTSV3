#ifndef CHANNELSTRATEGY_H
#define CHANNELSTRATEGY_H

#include <QSharedPointer>
#include <QtGlobal>
#include <QTimer>
#include <QMap>
#include <QDateTime>

#include "strategymodulebase.h"
#include "ITradeModule.h"
#include "ICandleModule.h"


class ChannelStrategy : public StrategyModuleBase, public ITradeModule, public ICandleModule, public ICandleHistoryDigest
{
    Q_OBJECT
public:
    ChannelStrategy(QObject *parent = nullptr);

    void onNewTrade(QSharedPointer<NewTradeReport> newTrade);
    QSet<TimeFrame::TimeFrameEnum> requiredCandleSubscriptionTimeFrames();
    void onNewCandle(TimeFrame::TimeFrameEnum timeFrame, QSharedPointer<CandleData> newCandleDataReport);
    void candleHistoryDataReceived(QMap<QDateTime, CandleData> data);

    // void set

private slots:
    void fetchRecentCandles();

private:
    void checkAndFillRequiredCandles();
    QTimer initialDataFetchTimer {this};
    QMap<TimeFrame::TimeFrameEnum, QMap<QDateTime, CandleData> > m_candleData;
};

#endif // CHANNELSTRATEGY_H

