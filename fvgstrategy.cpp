#include "fvgstrategy.h"

FVGStrategy::FVGStrategy(QObject *parent)
    : StrategyModuleBase{parent}
{
    auto initializeForTimeframe = [=, this](Timeframe::TimeframeEnum timeframe) {
        observersRequiringInitialization.insert(timeframe);
        m_observerPacks[timeframe].reset(new ObserverPack {sliderWindowConfigs, timeframe, m_customDateTime});
        m_observerPacks[timeframe]->observer.setBatchFetchCandleCount(candleDataRequestBatchMax);
        QObject::connect(&m_observerPacks[timeframe]->observer, &PivotObserver::requestCandleData, this, [=, this](QDateTime start, QDateTime end) {
            candleRequestCallback(timeframe, start, end);
        });
        QObject::connect(&m_observerPacks[timeframe]->observer, &PivotObserver::initialized, this, [=, this]() {
            observersRequiringInitialization.remove(timeframe);
            if(observersRequiringInitialization.isEmpty())
            {
                qDebug() << QStringLiteral("pair %1 initialized").arg(m_pair.toString());
                QTimer::singleShot(0, this, &StrategyModuleBase::initialized);
            }
            m_allTimeHigh = std::max(m_allTimeHigh, m_observerPacks[timeframe]->observer.allTimeHighInProbedCandles());
        });
    };
}


void FVGStrategy::candleHistoryDataReceived(CandleID candleID, QMap<QDateTime, CandleData> data)
{
}

QSet<Timeframe::TimeframeEnum> FVGStrategy::requiredCandleSubscriptionTimeframes()
{
    QSet<Timeframe::TimeframeEnum> timeframes;
    // timeframes.insert(m_smallTimeframe);
    return timeframes;
}

void FVGStrategy::onNewCandle(Timeframe::TimeframeEnum timeframe, QSharedPointer<CandleData> newCandleDataReport)
{
}

void FVGStrategy::setCandleRequestCallback(std::function<void (Timeframe::TimeframeEnum, QDateTime, QDateTime)> func)
{
    candleRequestCallback = func;
}

void FVGStrategy::setCandleDataRequestBatchMax(quint32 maxBatchCount)
{
}

void FVGStrategy::onNewTrade(QSharedPointer<NewTradeReport> newTrade)
{
}
