#include "pivotstrategy.h"

PivotStrategy::PivotStrategy(QObject *parent)
: StrategyModuleBase {parent}
{
    auto initializeForTimeframe = [=, this](QHash<quint32, PivotObserverSliderConfig> sliderWindowConfigs, Timeframe::TimeframeEnum timeframe) {
        m_observerPacks[timeframe].reset(new ObserverPack {sliderWindowConfigs, timeframe});
        QObject::connect(&m_observerPacks[timeframe]->observer, &PivotObserver::requestCandleData, this, [=, this](QDateTime start, QDateTime end) {
            if(!m_broker)
                return;
            m_broker->requestCandleData(this, m_environment, m_market, CandleID {m_pair, timeframe}, start, end, 1000);
        });
        QObject::connect(&m_observerPacks[timeframe]->observer, &PivotObserver::initialized, this, [=, this]() {
            m_allTimeHigh = std::max(m_allTimeHigh, m_observerPacks[timeframe]->observer.allTimeHighInProbedCandles());
        });
    };
    QTimer::singleShot(0, this, [=, this]() {
        if(!activeProfitPlan)
            createNewProfitPlan(MarketStatus::Rising, 1, false);

        QHash<quint32, PivotObserverSliderConfig> sliderWindowConfigs;
        // sliderWindowConfigs[18].identicalLevelsComparisonThreshold = 0.02;
        sliderWindowConfigs[5].identicalLevelsComparisonThreshold = 0.01;
        initializeForTimeframe(sliderWindowConfigs, m_bigTimeframe);
        m_observerPacks[m_bigTimeframe]->observer.setTotalWorkingCandleCount(1000);
        QObject::connect(&m_observerPacks[m_bigTimeframe]->observer, &PivotObserver::resistanceBroke, this, &PivotStrategy::processEntry);
        sliderWindowConfigs.clear();
        // // sliderWindowConfigs[45].identicalLevelsComparisonThreshold = 0.003;
        // // sliderWindowConfigs[15].identicalLevelsComparisonThreshold = 0.002;
        sliderWindowConfigs[3].identicalLevelsComparisonThreshold = 0.005;
        initializeForTimeframe(sliderWindowConfigs, m_smallTimeframe);
        m_observerPacks[m_smallTimeframe]->observer.setTotalWorkingCandleCount(50);
        m_observerPacks[m_smallTimeframe]->observer.setRequiredEMAs(QSet<quint32>() << 50 << 200);
        QObject::connect(&m_observerPacks[m_smallTimeframe]->observer, &PivotObserver::candleClosed, this, [=, this]() {
            processEntry();
        });

        if(!isInitialized())
        {
            qDebug() << QStringLiteral("pair %1 initialized").arg(m_pair.toString());
            QTimer::singleShot(0, this, &StrategyModuleBase::initialized);
        }
    });

    // QObject::connect(&smallTimeframeCandleHolder, &CandleHolder::requestCandleData, this, [=, this](QDateTime start, QDateTime end) {
    //     m_broker->requestCandleData(this, m_environment, m_market, CandleID {m_pair, Timeframe::Min15}, start, end, 1000);
    // });
    // QObject::connect(&smallTimeframeCandleHolder, &CandleHolder::candleClosed, this, &PivotStrategy::processEntry);
}

void PivotStrategy::candleHistoryDataReceived(CandleID candleID, QMap<QDateTime, CandleData> data)
{
    Timeframe::TimeframeEnum timeframe = candleID.timeframe;
    if(timeframe == m_smallTimeframe || timeframe == m_bigTimeframe)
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
    timeframes.insert(m_smallTimeframe);
    timeframes.insert(m_bigTimeframe);
    return timeframes;
}

void PivotStrategy::onNewCandle(Timeframe::TimeframeEnum timeframe, QSharedPointer<CandleData> newCandleDataReport)
{
    if(timeframe == m_smallTimeframe || timeframe == m_bigTimeframe)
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
    const auto &bigTimeframeObserver = m_observerPacks[m_bigTimeframe]->observer;
    const auto &smallTimeframeObserver = m_observerPacks[m_smallTimeframe]->observer;
    if(!bigTimeframeObserver.isInitialized() || !smallTimeframeObserver.isInitialized())
        return;
    if(m_hasBoughtAsset)
    {
        if(price > m_thisPlanHigh)
            m_thisPlanHigh = price;
        // entry stop loss
        if(price <= m_stopLossPrice)
        {
            qDebug() << QStringLiteral("----------Selling %1 StopLoss----------").arg(m_pair.toString());
            qDebug() << "price :" << price;
            qDebug() << "m_entryPrice :" << m_entryPrice;
            qDebug() << "m_stopLossPrice :" << m_stopLossPrice;
            qDebug() << "m_tpPrice :" << m_tpPrice;
            qDebug() << "m_thisPlanHigh :" << m_thisPlanHigh;
            qDebug() << "m_allTimeHigh :" << m_allTimeHigh;
            activeProfitPlan->pullOut(1);
            m_hasBoughtAsset = false;
            m_thisPlanHigh = 0;
            return;
        }
        // tp
        // if(price >= m_tp70PercentPrice && activeProfitPlan->currentTotalInvestmentRate() > 0.71)
        // {
        //     qDebug() << QStringLiteral("----------Selling %1 tp 70%----------").arg(m_pair.toString());
        //     qDebug() << "price :" << price;
        //     qDebug() << "m_entryPrice :" << m_entryPrice;
        //     qDebug() << "m_stopLossPrice :" << m_stopLossPrice;
        //     qDebug() << "m_tpPrice :" << m_tpPrice;
        //     qDebug() << "m_thisPlanHigh :" << m_thisPlanHigh;
        //     qDebug() << "m_allTimeHigh :" << m_allTimeHigh;
        //     if(m_sellAllAt70Percent)
        //     {
        //         activeProfitPlan->pullOut(1);
        //         m_hasBoughtAsset = false;
        //         m_thisPlanHigh = 0;
        //         return;
        //     }
        //     else
        //     {
        //         activeProfitPlan->pullOut(0.7);
        //     }
        // }
        if(price >= m_tpPrice)
        {
            qDebug() << QStringLiteral("----------Selling %1 tp 100%----------").arg(m_pair.toString());
            qDebug() << "price :" << price;
            qDebug() << "m_entryPrice :" << m_entryPrice;
            qDebug() << "m_stopLossPrice :" << m_stopLossPrice;
            qDebug() << "m_tpPrice :" << m_tpPrice;
            qDebug() << "m_thisPlanHigh :" << m_thisPlanHigh;
            qDebug() << "m_allTimeHigh :" << m_allTimeHigh;
            activeProfitPlan->pullOut(1);
            m_hasBoughtAsset = false;
            m_thisPlanHigh = 0;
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
    const auto &bigTimeframeObserver = m_observerPacks[m_bigTimeframe]->observer;
    const auto &smallTimeframeObserver = m_observerPacks[m_smallTimeframe]->observer;
    if(!bigTimeframeObserver.isInitialized() || !smallTimeframeObserver.isInitialized())
        return;
    if(!m_hasBoughtAsset)
    {
        quint32 bigTimeframeSliderWindowSize = 5;
        if(!bigTimeframeObserver.hasLowerSupport(bigTimeframeSliderWindowSize))
            return;
        const auto &currentCandle = smallTimeframeObserver.observerData().last().candleData;
        double currentPrice = qFuzzyCompare(m_lastPrice, 0) ? currentCandle.closePrice : m_lastPrice;
        // must be a green candle
        if(currentCandle.closePrice < currentCandle.openPrice)
            return;
        // must be in the right place
        auto lowerSupportCandle = bigTimeframeObserver.lowerSupportCandle(bigTimeframeSliderWindowSize);
        auto lowerSupportUpperBound = std::min(lowerSupportCandle.closePrice, lowerSupportCandle.openPrice);
        auto lowerSupportLowerBound = lowerSupportCandle.lowestPrice;
        auto checkPosition = [&](double maxPermissibleTradingThreshold) {
            double minPermissibleTradingThreshold = (lowerSupportLowerBound+lowerSupportUpperBound)/2;
            for(auto i = std::prev(smallTimeframeObserver.observerData().cend(), 1), end = std::prev(smallTimeframeObserver.observerData().cend(), 4); i != end; --i)
            {
                const auto &targetCandle = i->candleData;
                if(targetCandle.lowestPrice < minPermissibleTradingThreshold && targetCandle.highestPrice > maxPermissibleTradingThreshold
                    || targetCandle.lowestPrice < maxPermissibleTradingThreshold && targetCandle.lowestPrice > minPermissibleTradingThreshold
                    || targetCandle.highestPrice < maxPermissibleTradingThreshold && targetCandle.highestPrice > minPermissibleTradingThreshold)
                    return true;
            }
            return false;
        };
        if(bigTimeframeObserver.hasUpperResistance(bigTimeframeSliderWindowSize))
        {
            auto upperResistanceCandle = bigTimeframeObserver.upperResistanceCandle(bigTimeframeSliderWindowSize);
            auto upperResistanceLowerBound = std::max(upperResistanceCandle.closePrice, upperResistanceCandle.openPrice);
            double distanceBetweenLevels = upperResistanceLowerBound - lowerSupportUpperBound;
            if(distanceBetweenLevels/currentPrice < 0.04)
                return;
            // if trading opportunity passed, leave with regret
            if(currentPrice > lowerSupportUpperBound + distanceBetweenLevels/2)
                return;
            double maxPermissibleTradingThreshold = lowerSupportUpperBound/*+0.1*distanceBetweenLevels*/;
            if(!checkPosition(maxPermissibleTradingThreshold))
                return;
        }
        else
        {
            double maxPermissibleTradingThreshold = /*(1.005)**/lowerSupportUpperBound;
            if(!checkPosition(maxPermissibleTradingThreshold))
                return;
        }
        // must have a good body
        double currentCandleHeight = currentCandle.highestPrice - currentCandle.lowestPrice;
        double currentCandleBodyToTotalRatio = (currentCandle.closePrice - currentCandle.openPrice)/currentCandleHeight;
        if((currentCandleBodyToTotalRatio < 0.5/* || currentCandleHeight/currentCandle.closePrice < 0.003*/)
            && currentCandleHeight/currentCandle.closePrice < 0.006)
            return;
        // 2 candles before it must not be big green ones
        auto isBadCandle = [&](QMap<QDateTime, PivotObserver::ObserverData>::const_iterator it) {
            auto targetCandle = it->candleData;
            bool isGreen = targetCandle.closePrice > targetCandle.openPrice;
            if(!isGreen)
                return false;
            double height = targetCandle.highestPrice - targetCandle.lowestPrice;
            double bodyToHeightRatio = (targetCandle.closePrice - targetCandle.openPrice)/height;
            if(bodyToHeightRatio < 0.1)
                return false;
            return true;
        };
        auto badCandleIterator = std::prev(smallTimeframeObserver.observerData().cend(), 2);
        for(int i{0}; i<2; ++i)
        {
            if(isBadCandle(badCandleIterator))
                return;
            --badCandleIterator;
        }
        // calculate stoploss
        double lowestCandleShadow {-1};
        for(auto i = std::prev(smallTimeframeObserver.observerData().cend(), 1), end = std::prev(smallTimeframeObserver.observerData().cend(), 4); i != end; --i)
        {
            const auto &candleTime = i.key();
            const auto &candleData = i.value().candleData;
            if(lowestCandleShadow < 0)
                lowestCandleShadow = candleData.lowestPrice;
            else
                lowestCandleShadow = std::min(lowestCandleShadow, candleData.lowestPrice);
        }
        if(lowestCandleShadow < 0)
            return;
        m_entryPrice = currentPrice;
        m_stopLossPrice = lowestCandleShadow;
        // // prevent idiotic stoploss amount
        // m_stopLossPrice = std::max(lowestCandleShadow, m_entryPrice*(1-0.01));
        m_tpPrice = m_entryPrice + (m_entryPrice - m_stopLossPrice)*1;
        // get at least a minimum tp amount
        if(std::abs(m_tpPrice-m_entryPrice)/m_entryPrice < 0.004)
            return;
        // trigger candle minimum to tp must not intersect with EMA50 or EMA200
        const auto &smallTimeframeEMA50Data = smallTimeframeObserver.getEMAData(50);
        const auto &currentEMA50Price = smallTimeframeEMA50Data.last();
        const auto &smallTimeframeEMA200Data = smallTimeframeObserver.getEMAData(200);
        const auto &currentEMA200Price = smallTimeframeEMA200Data.last();
        auto intersectsWithEMA = [&](double currentEMA) {
            return currentCandle.lowestPrice < currentEMA && currentEMA < m_tpPrice;
        };
        if(intersectsWithEMA(currentEMA50Price) || intersectsWithEMA(currentEMA200Price))
            return;
        // // if full tp is near EMA50 of small timeframe, set sell at 70% of tp
        // const auto &smallTimeframeEMA50Data = smallTimeframeObserver.getEMAData(50);
        // const auto &currentEMA50Price = smallTimeframeEMA50Data.last();
        // if(m_entryPrice < currentEMA50Price)
        // {
        //     auto tp100PercentDistanceToEMA50 = std::abs(m_tpPrice-currentEMA50Price)/currentEMA50Price;
        //     if(tp100PercentDistanceToEMA50 > /*(1-0.003)**/currentEMA50Price)
        //         return;
        // }
        qDebug() << currentCandle.candleOpenTime;
        qDebug() << QStringLiteral("----------Buying %1 1----------").arg(m_pair.toString());
        if(bigTimeframeObserver.hasUpperResistance(bigTimeframeSliderWindowSize))
        {
            qDebug() << "Has Upper Resistance";
            auto upperResistanceCandle = bigTimeframeObserver.upperResistanceCandle(bigTimeframeSliderWindowSize);
            qDebug() << "upperResistanceCandleTime :" << upperResistanceCandle.candleOpenTime;
            qDebug() << "upperResistanceLowerBound :" << std::max(upperResistanceCandle.closePrice, upperResistanceCandle.openPrice);
        }
        else
            qDebug() << "No Upper Resistance";
        qDebug() << "lowerSupportCandleTime :" << lowerSupportCandle.candleOpenTime;
        qDebug() << "lowerSupportUpperBound :" << lowerSupportUpperBound;
        qDebug() << "lowerSupportLowerBound :" << lowerSupportLowerBound;
        qDebug() << "lastCandle.openPrice :" << currentCandle.openPrice;
        qDebug() << "lastCandle.closePrice :" << currentCandle.closePrice;
        qDebug() << "lastCandle.highestPrice :" << currentCandle.highestPrice;
        qDebug() << "lastCandle.lowestPrice :" << currentCandle.lowestPrice;
        qDebug() << "m_entryPrice :" << m_entryPrice;
        qDebug() << "m_stopLossPrice :" << m_stopLossPrice;
        qDebug() << "m_tpPrice :" << m_tpPrice;
        qDebug() << "lastCandleHeight :" << currentCandleHeight;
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
