#include "pivotstrategy.h"

PivotStrategy::PivotStrategy(QObject *parent)
: StrategyModuleBase {parent}
{
    auto initializeForTimeframe = [=, this](QHash<quint32, PivotObserverSliderConfig> sliderWindowConfigs, Timeframe::TimeframeEnum timeframe) {
        m_observerPacks[timeframe].reset(new ObserverPack {sliderWindowConfigs, timeframe});
        QObject::connect(&m_observerPacks[timeframe]->observer, &PivotObserver::requestCandleData, this, [=, this](QDateTime start, QDateTime end) {
            m_broker->requestCandleData(this, m_environment, m_market, CandleID {m_pair, timeframe}, start, end, 1000);
        });
        QObject::connect(&m_observerPacks[timeframe]->observer, &PivotObserver::resistanceBroke, this, &PivotStrategy::processEntry);
        QObject::connect(&m_observerPacks[timeframe]->observer, &PivotObserver::initialized, this, [=, this]() {
            m_allTimeHigh = std::max(m_allTimeHigh, m_observerPacks[timeframe]->observer.allTimeHighInProbedCandles());
        });
    };
    QTimer::singleShot(0, this, [=, this]() {
        if(!activeProfitPlan)
            createNewProfitPlan(MarketStatus::Rising, 1, false);

        QHash<quint32, PivotObserverSliderConfig> sliderWindowConfigs;
        sliderWindowConfigs[18].identicalLevelsComparisonThreshold = 0.02;
        sliderWindowConfigs[3].identicalLevelsComparisonThreshold = 0.02;
        initializeForTimeframe(sliderWindowConfigs, Timeframe::Hour4);
        m_observerPacks[Timeframe::Hour4]->observer.setTotalWorkingCandleCount(4000);
        sliderWindowConfigs.clear();
        sliderWindowConfigs[45].identicalLevelsComparisonThreshold = 0.003;
        sliderWindowConfigs[15].identicalLevelsComparisonThreshold = 0.002;
        sliderWindowConfigs[3].identicalLevelsComparisonThreshold = 0.001;
        initializeForTimeframe(sliderWindowConfigs, Timeframe::Min1);
        m_observerPacks[Timeframe::Min1]->observer.setTotalWorkingCandleCount(15*70);

        if(!isInitialized())
            QTimer::singleShot(0, this, &StrategyModuleBase::initialized);
    });

    // QObject::connect(&smallTimeframeCandleHolder, &CandleHolder::requestCandleData, this, [=, this](QDateTime start, QDateTime end) {
    //     m_broker->requestCandleData(this, m_environment, m_market, CandleID {m_pair, Timeframe::Min15}, start, end, 1000);
    // });
    // QObject::connect(&smallTimeframeCandleHolder, &CandleHolder::candleClosed, this, &PivotStrategy::processEntry);
}

void PivotStrategy::candleHistoryDataReceived(CandleID candleID, QMap<QDateTime, CandleData> data)
{
    Timeframe::TimeframeEnum timeframe = candleID.timeframe;
    if(timeframe == Timeframe::Min1 || timeframe == Timeframe::Hour4)
    {
        if(!m_observerPacks.contains(timeframe))
            return;
        auto &channelObserver = m_observerPacks[timeframe]->observer;
        channelObserver.setCandleData(data);
    }
    // else if(timeframe == Timeframe::Min15)
    // {
    //     smallTimeframeCandleHolder.setCandleData(data);
    // }
}

QSet<Timeframe::TimeframeEnum> PivotStrategy::requiredCandleSubscriptionTimeframes()
{
    QSet<Timeframe::TimeframeEnum> timeframes;
    timeframes.insert(Timeframe::Min1);
    timeframes.insert(Timeframe::Hour4);
    return timeframes;
}

void PivotStrategy::onNewCandle(Timeframe::TimeframeEnum timeframe, QSharedPointer<CandleData> newCandleDataReport)
{
    if(timeframe == Timeframe::Hour4)
    {
        auto &observerPackObj = m_observerPacks[timeframe];
        auto &channelObserver = observerPackObj->observer;
        channelObserver.addNewCandle(newCandleDataReport->candleOpenTime, *newCandleDataReport);
    }
    // else if(timeframe == Timeframe::Min15)
    // {
    //     smallTimeframeCandleHolder.addNewCandle(newCandleDataReport->candleOpenTime, *newCandleDataReport);
    // }
}

void PivotStrategy::onNewTrade(QSharedPointer<NewTradeReport> newTrade)
{
    const auto &price = newTrade->price;
    m_lastPrice = price;
    if(price > m_allTimeHigh)
        m_allTimeHigh = price;
    const auto &bigTimeframeObserver = m_observerPacks[Timeframe::Hour4]->observer;
    if(!bigTimeframeObserver.isInitialized())
        return;
    if(m_hasBoughtAsset)
    {
        if(price > m_thisPlanHigh)
            m_thisPlanHigh = price;
        // entry stop loss
        if(price < m_stopLossPrice)
        {
            qDebug() << QStringLiteral("----------Selling %1 StopLoss----------").arg(m_pair.toString());
            qDebug() << "price :" << price;
            qDebug() << "m_entryPrice :" << m_entryPrice;
            qDebug() << "m_stopLossPrice :" << m_stopLossPrice;
            qDebug() << "m_thisPlanHigh :" << m_thisPlanHigh;
            qDebug() << "m_allTimeHigh :" << m_allTimeHigh;
            activeProfitPlan->pullOut(1);
            m_hasBoughtAsset = false;
            m_thisPlanHigh = 0;
            return;
        }
        // // hard moving stop loss
        // if(price < m_thisPlanHigh && std::abs(price - m_thisPlanHigh)/m_thisPlanHigh > m_HardStopLossThresholdFromBuyPoint)
        // {
        //     qDebug() << QStringLiteral("----------Selling %1 StopMovingHard----------").arg(m_pair.toString());
        //     qDebug() << "price :" << price;
        //     qDebug() << "m_entryPrice :" << m_entryPrice;
        //     qDebug() << "m_HardStopLossThresholdFromBuyPoint :" << m_HardStopLossThresholdFromBuyPoint;
        //     qDebug() << "m_thisPlanHigh :" << m_thisPlanHigh;
        //     qDebug() << "m_allTimeHigh :" << m_allTimeHigh;
        //     activeProfitPlan->pullOut(1);
        //     m_hasBoughtAsset = false;
        //     m_thisPlanHigh = 0;
        //     return;
        // }
        // // soft moving stop loss
        // const auto &lastSmallTimeframeCandles = smallTimeframeCandleHolder.candleData();
        // auto lastCandle = lastSmallTimeframeCandles.last();
        // if(price < m_thisPlanHigh && std::abs(price - m_thisPlanHigh)/m_thisPlanHigh > m_stopLossThresholdFromBuyPoint && lastCandle.closePrice < lastCandle.openPrice)
        // {
        //     qDebug() << QStringLiteral("----------Selling %1 StopMovingSoft----------").arg(m_pair.toString());
        //     qDebug() << "price :" << price;
        //     qDebug() << "m_entryPrice :" << m_entryPrice;
        //     qDebug() << "m_stopLossThresholdFromBuyPoint :" << m_stopLossThresholdFromBuyPoint;
        //     qDebug() << "lastCandle.openPrice :" << lastCandle.openPrice;
        //     qDebug() << "lastCandle.closePrice :" << lastCandle.closePrice;
        //     qDebug() << "m_thisPlanHigh :" << m_thisPlanHigh;
        //     qDebug() << "m_allTimeHigh :" << m_allTimeHigh;
        //     activeProfitPlan->pullOut(1);
        //     m_hasBoughtAsset = false;
        //     m_thisPlanHigh = 0;
        //     return;
        // }
        // tp
        if(price > m_entryPrice + 2*m_tpDistanceStep)
        {
            qDebug() << QStringLiteral("----------Selling %1 reached Full TP----------").arg(m_pair.toString());
            qDebug() << "price :" << price;
            qDebug() << "m_entryPrice :" << m_entryPrice;
            qDebug() << "m_tpDistanceStep :" << m_tpDistanceStep;
            qDebug() << "m_stopLossPrice :" << m_stopLossPrice;
            qDebug() << "m_thisPlanHigh :" << m_thisPlanHigh;
            qDebug() << "m_allTimeHigh :" << m_allTimeHigh;
            qDebug() << "currentTotalInvestmentRate before :" << activeProfitPlan->currentTotalInvestmentRate();
            activeProfitPlan->pullOut(1);
            qDebug() << "currentTotalInvestmentRate after :" << activeProfitPlan->currentTotalInvestmentRate();
            m_hasBoughtAsset = false;
            m_thisPlanHigh = 0;
            return;
        }
        if(price > m_entryPrice + m_tpDistanceStep && activeProfitPlan->currentTotalInvestmentRate() > 0.7)
        {
            qDebug() << QStringLiteral("----------Selling %1 reached Half TP----------").arg(m_pair.toString());
            qDebug() << "price :" << price;
            qDebug() << "m_entryPrice :" << m_entryPrice;
            qDebug() << "m_tpDistanceStep :" << m_tpDistanceStep;
            qDebug() << "m_stopLossPrice :" << m_stopLossPrice;
            qDebug() << "m_thisPlanHigh :" << m_thisPlanHigh;
            qDebug() << "m_allTimeHigh :" << m_allTimeHigh;
            qDebug() << "currentTotalInvestmentRate before :" << activeProfitPlan->currentTotalInvestmentRate();
            activeProfitPlan->pullOut(0.5);
            qDebug() << "currentTotalInvestmentRate after :" << activeProfitPlan->currentTotalInvestmentRate();
            return;
        }
        // if(!bigTimeframeObserver.hasUpperResistance())
        // {
        //     if(qFuzzyCompare(m_thisPlanHigh, m_allTimeHigh) || m_thisPlanHigh > m_allTimeHigh)
        //     {
        //         if(price < m_thisPlanHigh && std::abs(price - m_thisPlanHigh)/m_thisPlanHigh > m_stopLossThresholdFromBuyPoint)
        //         {
        //             qDebug() << QStringLiteral("----------Selling %1 got ATH----------").arg(m_pair.toString());
        //             qDebug() << "price :" << price;
        //             qDebug() << "m_entryPrice :" << m_entryPrice;
        //             qDebug() << "m_stopLossThresholdFromBuyPoint :" << m_stopLossThresholdFromBuyPoint;
        //             qDebug() << "m_thisPlanHigh :" << m_thisPlanHigh;
        //             qDebug() << "m_allTimeHigh :" << m_allTimeHigh;
        //             activeProfitPlan->pullOut(1);
        //             m_hasBoughtAsset = false;
        //             m_thisPlanHigh = 0;
        //         }
        //     }
        //     else
        //     {
        //         if(bigTimeframeObserver.hasLowerSupport() && std::abs(m_allTimeHigh-bigTimeframeObserver.lowerSupportMiddleValue())/bigTimeframeObserver.lowerSupportMiddleValue() > m_minLevelDistanceToATH)
        //         {
        //             if(price < m_allTimeHigh && std::abs(price - m_allTimeHigh)/m_allTimeHigh < m_closeToLevelThreshold)
        //             {
        //                 qDebug() << QStringLiteral("----------Selling %1 sold prior to previous ATH as a resistance line----------").arg(m_pair.toString());
        //                 qDebug() << "price :" << price;
        //                 qDebug() << "m_entryPrice :" << m_entryPrice;
        //                 qDebug() << "m_thisPlanHigh :" << m_thisPlanHigh;
        //                 qDebug() << "m_allTimeHigh :" << m_allTimeHigh;
        //                 qDebug() << "lowerSupportMiddleValue :" << bigTimeframeObserver.lowerSupportMiddleValue();
        //                 qDebug() << "m_minLevelDistanceToATH :" << m_minLevelDistanceToATH;
        //                 activeProfitPlan->pullOut(1);
        //                 m_hasBoughtAsset = false;
        //                 m_thisPlanHigh = 0;
        //             }
        //         }
        //     }
        // }
        // else
        // {
        //     const auto &upperResistanceMiddleValue = bigTimeframeObserver.upperResistanceMiddleValue();
        //     if(price > upperResistanceMiddleValue || std::abs(price - upperResistanceMiddleValue)/upperResistanceMiddleValue < m_closeToLevelThreshold)
        //     {
        //         qDebug() << QStringLiteral("----------Selling %1 prior to next resistance----------").arg(m_pair.toString());
        //         qDebug() << "price :" << price;
        //         qDebug() << "m_entryPrice :" << m_entryPrice;
        //         qDebug() << "m_thisPlanHigh :" << m_thisPlanHigh;
        //         qDebug() << "m_allTimeHigh :" << m_allTimeHigh;
        //         qDebug() << "upperResistanceMiddleValue :" << upperResistanceMiddleValue;
        //         activeProfitPlan->pullOut(1);
        //         m_hasBoughtAsset = false;
        //         m_thisPlanHigh = 0;
        //     }
        // }
    }
}

void PivotStrategy::processEntry()
{
    const auto &bigTimeframeObserver = m_observerPacks[Timeframe::Hour4]->observer;
    const auto &smallTimeframeObserver = m_observerPacks[Timeframe::Min1]->observer;
    if(!bigTimeframeObserver.isInitialized() || !smallTimeframeObserver.isInitialized())
        return;
    // if(!smallTimeframeCandleHolder.isInitialized())
    //     return;
    if(!m_hasBoughtAsset)
    {
        quint32 day1SliderWindow = 18;
        quint32 hour4SliderWindow = 3;
        if(!bigTimeframeObserver.hasLowerSupport(day1SliderWindow))
            return;
        auto checkPosition = [&](quint32 targetSliderWindow) {
            auto upperResistanceCandle = bigTimeframeObserver.upperResistanceCandle(targetSliderWindow);
            auto upperResistanceTargetPrice = std::max(upperResistanceCandle.closePrice, upperResistanceCandle.openPrice);
            auto lowerSupportCandle = bigTimeframeObserver.lowerSupportCandle(targetSliderWindow);
            auto lowerSupportTargetPrice = std::min(lowerSupportCandle.closePrice, lowerSupportCandle.openPrice);
            double distanceBetweenLevels = upperResistanceTargetPrice - lowerSupportTargetPrice;
            if(distanceBetweenLevels < 0)
                return false;
            auto currentPrice = smallTimeframeObserver.observerData().last().candleData.closePrice;
            if(currentPrice < lowerSupportTargetPrice)
                return false;
            if(currentPrice > lowerSupportTargetPrice + distanceBetweenLevels/2)
                return false;
            return true;
        };
        if(bigTimeframeObserver.hasUpperResistance(day1SliderWindow))
        {
            if(!checkPosition(day1SliderWindow))
                return;
        }
        else
        {
            if(bigTimeframeObserver.hasUpperResistance(hour4SliderWindow))
            {
                if(!checkPosition(hour4SliderWindow))
                    return;
            }
        }
        quint32 min15SliderWindow = 45;
        if(!smallTimeframeObserver.isTrendRising(min15SliderWindow))
            return;


        if(!bigTimeframeObserver.hasLowerSupport())
            return;
        const auto &lowerSupportMiddlePricePoint = bigTimeframeObserver.lowerSupportCandle();
        const auto &lastSmallTimeframeCandles = smallTimeframeCandleHolder.candleData();
        const auto &lastCandle = lastSmallTimeframeCandles.last();
        // must be a green candle
        if(lastCandle.closePrice < lastCandle.openPrice)
            return;
        // must be in the right place
        if(!bigTimeframeObserver.isInsideSupportLevel(lastCandle))
            return;
        // must be good
        double maxCandleHeightInPrevious = 0;
        double lowestCandlePoint = lastSmallTimeframeCandles.first().lowestPrice;
        for(auto i = lastSmallTimeframeCandles.cbegin(), end = std::prev(lastSmallTimeframeCandles.cend(), 1); i != end; ++i)
        {
            const auto &candleOpenTime = i.key();
            const auto &candleData = i.value();
            maxCandleHeightInPrevious = std::max(maxCandleHeightInPrevious, candleData.highestPrice - candleData.lowestPrice);
            lowestCandlePoint = std::min(lowestCandlePoint, candleData.lowestPrice);
        }
        double lastCandleHeight = lastCandle.highestPrice - lastCandle.lowestPrice;
        double lastCandleBodyToTotalRatio = (lastCandle.closePrice - lastCandle.openPrice)/lastCandleHeight;
        if(lastCandleHeight < 0.7*maxCandleHeightInPrevious || lastCandleBodyToTotalRatio < 0.5)
            return;
        if(qFuzzyCompare(m_lastPrice, 0))
            m_entryPrice = lastCandle.closePrice;
        else
            m_entryPrice = m_lastPrice;
        m_stopLossPrice = lowestCandlePoint - std::max(0.01*lastCandle.lowestPrice);
        m_tpDistanceStep = m_entryPrice - m_stopLossPrice;
        if(m_tpDistanceStep <= 0)
            return;
        if(qFuzzyCompare(m_tpDistanceStep, 0))
        {
            return;
        }
        qDebug() << QStringLiteral("----------Buying %1 1----------").arg(m_pair.toString());
        qDebug() << "lowerSupportMiddlePricePoint :" << lowerSupportMiddlePricePoint;
        qDebug() << "lastCandle.openPrice :" << lastCandle.openPrice;
        qDebug() << "lastCandle.closePrice :" << lastCandle.closePrice;
        qDebug() << "lastCandle.highestPrice :" << lastCandle.highestPrice;
        qDebug() << "lastCandle.lowestPrice :" << lastCandle.lowestPrice;
        qDebug() << "maxCandleHeightInPrevious :" << maxCandleHeightInPrevious;
        qDebug() << "lastCandleHeight :" << lastCandleHeight;
        qDebug() << "lastCandleBodyToTotalRatio :" << lastCandleBodyToTotalRatio;
        activeProfitPlan->invest(1);
        m_hasBoughtAsset = true;
    }
}

void PivotStrategy::createNewProfitPlan(MarketStatus::MarketStatusEnum marketStatus, ReliableDouble profitabilityIndex, bool investOpportunityOpen)
{
    activeProfitPlan.reset(new ProfitPlan);
    activeProfitPlan->setMarketStatus(marketStatus);
    activeProfitPlan->setProfitabilityIndex(profitabilityIndex);
    activeProfitPlan->setInvestOpportunityOpen(investOpportunityOpen);
    QObject::connect(activeProfitPlan.get(), &ProfitPlan::planFinished, this, [=, this]() {
        activeProfitPlan.clear();
    });
    emit newProfitPlan(activeProfitPlan);
}
