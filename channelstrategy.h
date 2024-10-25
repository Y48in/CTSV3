#ifndef CHANNELSTRATEGY_H
#define CHANNELSTRATEGY_H

#include <QSharedPointer>
#include <QtGlobal>
#include <QTimer>

#include "strategymodulebase.h"
#include "ITradeModule.h"
#include "ICandleModule.h"

class ChannelStrategy : public StrategyModuleBase, public ITradeModule, public ICandleModule, public ICandleHistoryDigest
{
    Q_OBJECT
public:
    ChannelStrategy(QObject *parent = nullptr);

    void onNewTrade(QSharedPointer<NewTradeReport> newTrade);
    QSet<TimeFrame::TimeFrameEnum> requiredTimeFrames();
    void onNewCandle(TimeFrame::TimeFrameEnum timeFrame, QSharedPointer<CandleData> newCandleDataReport);
    void candleHistoryDataReceived(QMap<QDateTime, CandleData> data);

    // void set

private slots:
    void fetchRecentCandles();

private:
    QTimer initialDataFetchTimer {this};

};

#endif // CHANNELSTRATEGY_H
