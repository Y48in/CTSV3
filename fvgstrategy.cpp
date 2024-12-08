#include "fvgstrategy.h"
#include "fvgcandleobservermodule.h"
#include "candlestickamodulemanager.h"
#include "hammercandlestickamodule.h"
#include "morningstarcandlestickamodule.h"
#include "morningstardojicandlestickamodule.h"
#include "marubozucandlestickamodule.h"
#include "haramicandlestickamodule.h"
#include "haramicrosscandlestickamodule.h"
#include "engulfingcandlestickamodule.h"
#include "bodyconfirmationcandlestickamodule.h"
#include "boxmovingminimumcandleobservermodule.h"

FVGStrategy::FVGStrategy(QObject *parent)
    : StrategyModuleBase{parent}
{
    auto initializeForTimeframe = [=, this](Timeframe::TimeframeEnum timeframe) {
        observersRequiringInitialization.insert(timeframe);
        m_observers[timeframe].reset(new CandleObserver {timeframe, m_customDateTime});
        m_observers[timeframe]->setBatchFetchCandleCount(candleDataRequestBatchMax);
        QObject::connect(m_observers[timeframe].get(), &CandleObserver::requestCandleData, this, [=, this](QDateTime start, QDateTime end) {
            candleRequestCallback(timeframe, start, end);
        });
        QObject::connect(m_observers[timeframe].get(), &CandleObserver::initialized, this, [=, this]() {
            observersRequiringInitialization.remove(timeframe);
            if(observersRequiringInitialization.isEmpty())
            {
                qDebug() << QStringLiteral("pair %1 initialized").arg(m_pair.toString());
                QTimer::singleShot(0, this, &StrategyModuleBase::initialized);
            }
        });
    };

    QTimer::singleShot(0, this, [=, this]() {
        {
            initializeForTimeframe(m_bigTimeframe);
            auto &targetBigObserver = m_observers[m_bigTimeframe];
            // QObject::connect(targetBigObserver.get(), &CandleObserver::candleClosed, this, [=, this]() {
            //     processEntry();
            // });
            targetBigObserver->setTotalWorkingCandleCount(200);
            // enable FVG
            FVGCandleObserverModule *bigTimeframeFVGModule {new FVGCandleObserverModule};
            targetBigObserver->setObserverModule(bigTimeframeFVGModule->moduleType(), QSharedPointer<ICandleObserverModule>(bigTimeframeFVGModule));
        }

        {
            initializeForTimeframe(m_smallTimeframe);
            auto &targetSmallObserver = m_observers[m_smallTimeframe];
            QObject::connect(targetSmallObserver.get(), &CandleObserver::candleClosed, this, [=, this]() {
                processEntry();
            });
            targetSmallObserver->setTotalWorkingCandleCount(200);
            // enable box moving minimum
            BoxMovingMinimumCandleObserverModule *boxMovingMinimumModule {new BoxMovingMinimumCandleObserverModule};
            boxMovingMinimumModule->addBox(3);
            targetSmallObserver->setObserverModule(boxMovingMinimumModule->moduleType(), QSharedPointer<ICandleObserverModule>(boxMovingMinimumModule));
            // enable FVG
            FVGCandleObserverModule *smallTimeframeFVGModule {new FVGCandleObserverModule};
            targetSmallObserver->setObserverModule(smallTimeframeFVGModule->moduleType(), QSharedPointer<ICandleObserverModule>(smallTimeframeFVGModule));
            // enable candleSticka modules
            CandleStickaModuleManager *candleStickaModuleManager {new CandleStickaModuleManager};
            targetSmallObserver->setObserverModule(candleStickaModuleManager->moduleType(), QSharedPointer<ICandleObserverModule>(candleStickaModuleManager));
            // enable hammer
            HammerCandleStickaModule *hammer {new HammerCandleStickaModule};
            candleStickaModuleManager->setModule(hammer->moduleType(), QSharedPointer<ICandleStickaModule>(hammer));
            // enable morning star
            MorningStarCandleStickaModule *morningStar {new MorningStarCandleStickaModule};
            candleStickaModuleManager->setModule(morningStar->moduleType(), QSharedPointer<ICandleStickaModule>(morningStar));
            // enable morning star doji
            MorningStarDojiCandleStickaModule *morningStarDoji {new MorningStarDojiCandleStickaModule};
            candleStickaModuleManager->setModule(morningStarDoji->moduleType(), QSharedPointer<ICandleStickaModule>(morningStarDoji));
            // enable marubozu
            MarubozuCandleStickaModule *marubozu {new MarubozuCandleStickaModule};
            candleStickaModuleManager->setModule(marubozu->moduleType(), QSharedPointer<ICandleStickaModule>(marubozu));
            // enable harami
            HaramiCandleStickaModule *harami {new HaramiCandleStickaModule};
            candleStickaModuleManager->setModule(harami->moduleType(), QSharedPointer<ICandleStickaModule>(harami));
            // enable harami cross
            HaramiCrossCandleStickaModule *haramiCross {new HaramiCrossCandleStickaModule};
            candleStickaModuleManager->setModule(haramiCross->moduleType(), QSharedPointer<ICandleStickaModule>(haramiCross));
            // enable engulfing
            EngulfingCandleStickaModule *engulfing {new EngulfingCandleStickaModule};
            candleStickaModuleManager->setModule(engulfing->moduleType(), QSharedPointer<ICandleStickaModule>(engulfing));
            // enable engulfing
            BodyConfirmationCandleStickaModule *bodyConfirmation {new BodyConfirmationCandleStickaModule};
            candleStickaModuleManager->setModule(bodyConfirmation->moduleType(), QSharedPointer<ICandleStickaModule>(bodyConfirmation));
        }

        // {
        //     initializeForTimeframe(Timeframe::Hour2);
        //     auto &targetSmallObserver = m_observers[Timeframe::Hour2];
        //     targetSmallObserver->setTotalWorkingCandleCount(200);
        //     // enable FVG
        //     FVGCandleObserverModule *smallTimeframeFVGModule {new FVGCandleObserverModule};
        //     targetSmallObserver->setObserverModule(smallTimeframeFVGModule->moduleType(), QSharedPointer<ICandleObserverModule>(smallTimeframeFVGModule));
        // }

        // {
        //     initializeForTimeframe(Timeframe::Hour1);
        //     auto &targetSmallObserver = m_observers[Timeframe::Hour1];
        //     targetSmallObserver->setTotalWorkingCandleCount(200);
        //     // enable FVG
        //     FVGCandleObserverModule *smallTimeframeFVGModule {new FVGCandleObserverModule};
        //     targetSmallObserver->setObserverModule(smallTimeframeFVGModule->moduleType(), QSharedPointer<ICandleObserverModule>(smallTimeframeFVGModule));
        // }

        // {
        //     initializeForTimeframe(Timeframe::Min30);
        //     auto &targetSmallObserver = m_observers[Timeframe::Min30];
        //     targetSmallObserver->setTotalWorkingCandleCount(200);
        //     // enable FVG
        //     FVGCandleObserverModule *smallTimeframeFVGModule {new FVGCandleObserverModule};
        //     targetSmallObserver->setObserverModule(smallTimeframeFVGModule->moduleType(), QSharedPointer<ICandleObserverModule>(smallTimeframeFVGModule));
        // }

        // {
        //     initializeForTimeframe(Timeframe::Min15);
        //     auto &targetSmallObserver = m_observers[Timeframe::Min15];
        //     targetSmallObserver->setTotalWorkingCandleCount(200);
        //     // enable FVG
        //     FVGCandleObserverModule *smallTimeframeFVGModule {new FVGCandleObserverModule};
        //     targetSmallObserver->setObserverModule(smallTimeframeFVGModule->moduleType(), QSharedPointer<ICandleObserverModule>(smallTimeframeFVGModule));
        // }
    });
}


void FVGStrategy::candleHistoryDataReceived(CandleID candleID, QMap<QDateTime, CandleData> data)
{
    const auto &timeframe = candleID.timeframe;
    if(!m_observers.contains(timeframe))
        return;
    auto &observer = m_observers[timeframe];
    observer->setCandleData(data);
}

QSet<Timeframe::TimeframeEnum> FVGStrategy::requiredCandleSubscriptionTimeframes()
{
    QSet<Timeframe::TimeframeEnum> timeframes;
    timeframes.insert(m_bigTimeframe);
    // timeframes.insert(Timeframe::Hour2);
    // timeframes.insert(Timeframe::Hour1);
    // timeframes.insert(Timeframe::Min30);
    timeframes.insert(m_smallTimeframe);
    return timeframes;
}

void FVGStrategy::onNewCandle(Timeframe::TimeframeEnum timeframe, QSharedPointer<CandleData> newCandleDataReport)
{
    if(!m_observers.contains(timeframe))
        return;
    auto &observer = m_observers[timeframe];
    observer->addNewCandle(newCandleDataReport->candleOpenTime, *newCandleDataReport);
}

void FVGStrategy::setCandleRequestCallback(std::function<void (Timeframe::TimeframeEnum, QDateTime, QDateTime)> func)
{
    candleRequestCallback = func;
}

void FVGStrategy::setCandleDataRequestBatchMax(quint32 maxBatchCount)
{
    candleDataRequestBatchMax = maxBatchCount;
}

void FVGStrategy::onNewTrade(QSharedPointer<NewTradeReport> newTrade)
{
    const auto &price = newTrade->price;
    if(!observersRequiringInitialization.isEmpty())
        return;
    if(!m_isInPosition)
        return;
    if(price <= m_stopLossPrice)
    {
        qDebug() << QStringLiteral("----------Selling %1 StopLoss----------").arg(m_pair.toString());
        qDebug() << "price :" << price;
        qDebug() << "m_entryPrice :" << m_entryPrice;
        qDebug() << "m_stopLossPrice :" << m_stopLossPrice;
        // qDebug() << "m_tpPrice :" << m_tpPrice;
        activeProfitPlan->setCurrentTimeBeforeCommands(newTrade->time);
        activeProfitPlan->setCurrentPriceBeforeCommands(m_stopLossPrice);
        activeProfitPlan->pullOut(1);
        activeProfitPlan->finish();
        m_isInPosition = false;
        return;
    }
    // if(price >= m_tpPrice)
    // {
    //     qDebug() << QStringLiteral("----------Selling %1 tp 100%----------").arg(m_pair.toString());
    //     qDebug() << "price :" << price;
    //     qDebug() << "m_entryPrice :" << m_entryPrice;
    //     qDebug() << "m_stopLossPrice :" << m_stopLossPrice;
    //     qDebug() << "m_tpPrice :" << m_tpPrice;
    //     activeProfitPlan->setCurrentTimeBeforeCommands(newTrade->time);
    //     activeProfitPlan->setCurrentPriceBeforeCommands(m_tpPrice);
    //     activeProfitPlan->pullOut(1);
    //     activeProfitPlan->finish();
    //     m_isInPosition = false;
    //     return;
    // }
}

void FVGStrategy::processEntry()
{
    if(!observersRequiringInitialization.isEmpty())
        return;
    if(m_isInPosition)
    {
        const auto &smallObserver = *m_observers[m_smallTimeframe];
        // const auto &candles = smallObserver.sourceCandles();
        // const auto &lastCandle = candles.last();
        // if(!m_tpReached)
        // {
        //     if(lastCandle.highestPrice > m_tpPrice)
        //     {
        //         m_tpReached = true;
        //     }
        // }
        // if(m_tpReached)
        // {
        //     if(m_tpPrice < 0)
        //     {
        //         const auto &bigObserver = *m_observers[Timeframe::Hour2];
        //         const auto &candles = bigObserver.sourceCandles();
        //         const auto &lastCandle = candles.last();
        //         m_stopLossPrice = lastCandle.lowestPrice;
        //     }
        //     else
        //     {
        //         m_stopLossPrice = lastCandle.lowestPrice;
        //     }
        // }
        auto smallTimeframeBoxMovingMinimumModule = smallObserver.getObserverModule(CandleObserverModuleType::BoxMovingMinimum).dynamicCast<BoxMovingMinimumCandleObserverModule>();
        if(smallTimeframeBoxMovingMinimumModule->hasLevels(m_movingMinimumBoxLength))
        {
            const auto &highestLevel = smallTimeframeBoxMovingMinimumModule->lastLevel(m_movingMinimumBoxLength);
            m_stopLossPrice = highestLevel;
        }
        return;
    }
    const auto &bigObserver = *m_observers[m_bigTimeframe];
    const auto &smallObserver = *m_observers[m_smallTimeframe];
    auto bigTimeframeFVGModule = bigObserver.getObserverModule(CandleObserverModuleType::FVG).dynamicCast<FVGCandleObserverModule>();
    // auto small4TimeframeFVGModule = (*m_observers[Timeframe::Hour2]).getObserverModule(CandleObserverModuleType::FVG).dynamicCast<FVGCandleObserverModule>();
    // auto small3TimeframeFVGModule = (*m_observers[Timeframe::Hour1]).getObserverModule(CandleObserverModuleType::FVG).dynamicCast<FVGCandleObserverModule>();
    // auto small2TimeframeFVGModule = (*m_observers[Timeframe::Min30]).getObserverModule(CandleObserverModuleType::FVG).dynamicCast<FVGCandleObserverModule>();
    // auto small1TimeframeFVGModule = (*m_observers[Timeframe::Min15]).getObserverModule(CandleObserverModuleType::FVG).dynamicCast<FVGCandleObserverModule>();
    auto smallTimeframeFVGModule = smallObserver.getObserverModule(CandleObserverModuleType::FVG).dynamicCast<FVGCandleObserverModule>();
    // must have green level in big timeframe
    // if(bigTimeframeFVGModule->greenLevels().isEmpty() && small4TimeframeFVGModule->greenLevels().isEmpty())
    //     return;
    FVGCandleObserverModule::FVGLevel highestGreenLevel;
    bool found {false};
    if(!bigTimeframeFVGModule->greenLevels().isEmpty())
    {
        highestGreenLevel = bigTimeframeFVGModule->greenLevels().last();
        found = true;
    }
    // else if(!small4TimeframeFVGModule->greenLevels().isEmpty())
    // {
    //     if(!found)
    //     {
    //         highestGreenLevel = small4TimeframeFVGModule->greenLevels().last();
    //         found = true;
    //     }
    //     // else if(highestGreenLevel.topLevel < small4TimeframeFVGModule->greenLevels().last().topLevel)
    //     //     highestGreenLevel = small4TimeframeFVGModule->greenLevels().last();
    // }
    if(!found)
        return;
    double highestAllowedBuyThreshold = (1+0.002)*(highestGreenLevel.topLevel);
    double lowestAllowedBuyThreshold = highestGreenLevel.botLevel;
    double lowestShadow {-1};
    const auto &currentCandle = smallObserver.sourceCandles().last();
    const auto &currentTime = smallObserver.sourceCandles().lastKey();
    // check each candlesticka separately and only if one of them intersects with the green fvg level, proceed
    auto checkPosition = [&](quint32 numberOfLastCandles) -> bool {
        if(numberOfLastCandles == 0)
            return false;
        bool result {false};
        const auto &smallTimeframeCandles = smallObserver.sourceCandles();
        for(auto i = std::prev(smallTimeframeCandles.cend(), 1), end = std::prev(smallTimeframeCandles.cend(), numberOfLastCandles+1); i != end; --i)
        {
            const auto &candleTime = i.key();
            const auto &candleData = i.value();
            if(candleData.lowestPrice < lowestAllowedBuyThreshold && candleData.highestPrice > highestAllowedBuyThreshold
                || (candleData.lowestPrice < highestAllowedBuyThreshold && candleData.lowestPrice > lowestAllowedBuyThreshold)
                || (candleData.highestPrice < highestAllowedBuyThreshold && candleData.highestPrice > lowestAllowedBuyThreshold))
                result = true;
            if(lowestShadow < 0)
                lowestShadow = candleData.lowestPrice;
            else
                lowestShadow = std::min(lowestShadow, candleData.lowestPrice);
        }
        return result;
    };
    auto smallTimeframeCandleStickaModuleManager = smallObserver.getObserverModule(CandleObserverModuleType::CandleStickaModuleManager).dynamicCast<CandleStickaModuleManager>();
    bool atLeastOneIsFound = [&]() -> bool {
        int asd{0};
        auto checkModule = [&](ICandleStickaModule *module) -> bool {
            auto result = module->isPatternDetected() && module->side() == OrderSide::Buy && checkPosition(module->minRequiredCandles());
            if(result)
            {
                qDebug() << m_pair.toString();
                qDebug() << currentTime;
                qDebug() << static_cast<CandleStickaModuleType::CandleStickaModuleTypeEnum>(asd);
            }
            ++asd;
            return result;
        };
        auto hammer = smallTimeframeCandleStickaModuleManager->getModule(CandleStickaModuleType::Hammer);
        auto morningStar = smallTimeframeCandleStickaModuleManager->getModule(CandleStickaModuleType::MorningStar);
        auto morningStarDoji = smallTimeframeCandleStickaModuleManager->getModule(CandleStickaModuleType::MorningStarDoji);
        auto marubozu = smallTimeframeCandleStickaModuleManager->getModule(CandleStickaModuleType::Marubozu);
        auto harami = smallTimeframeCandleStickaModuleManager->getModule(CandleStickaModuleType::Harami);
        auto haramiCross = smallTimeframeCandleStickaModuleManager->getModule(CandleStickaModuleType::HaramiCross);
        auto engulfing = smallTimeframeCandleStickaModuleManager->getModule(CandleStickaModuleType::Engulfing);
        // auto bodyConfirmation = smallTimeframeCandleStickaModuleManager->getModule(CandleStickaModuleType::BodyConfirmation);
        return checkModule(hammer.get()) || checkModule(morningStar.get()) || checkModule(morningStarDoji.get()) || checkModule(marubozu.get()) || checkModule(harami.get()) || checkModule(haramiCross.get()) || checkModule(engulfing.get())/* || checkModule(bodyConfirmation.get())*/;
    }();
    // auto applyNewStickaProcessing = [&]() {
    //     m_hasCandleStickaInPreviousCandle = atLeastOneIsFound;
    //     m_nextStopLossPrice = (1-0.005)*lowestShadow;
    // };
    // must have seen sticka in previous candle
    // if(!m_hasCandleStickaInPreviousCandle)
    // {
    //     applyNewStickaProcessing();
    //     return;
    // }
    // // current candle must be a good green one
    // auto checkGreenBodiedCandle = [&](const CandleData &candleData) -> bool {
    //     if(candleData.closePrice < candleData.openPrice)
    //         return false;
    //     double body = candleData.closePrice - candleData.openPrice;
    //     double height = candleData.highestPrice - candleData.lowestPrice;
    //     if(body/height < 0.5)
    //         return false;
    //     return true;
    // };
    // if(!checkGreenBodiedCandle(currentCandle))
    //     return;
    if(!atLeastOneIsFound)
        return;
    // // set tp and stoploss
    // if(m_nextStopLossPrice < 0)
    // {
    //     return;
    // }
    // m_stopLossPrice = m_nextStopLossPrice;
    lowestShadow = -1;
    checkPosition(2);
    // m_stopLossPrice = std::min((1-0.005)*lowestAllowedBuyThreshold, (1-0.01)*lowestShadow);
    m_stopLossPrice = (1-0.000)*lowestShadow;
    double currentPrice = currentCandle.closePrice;
    m_entryPrice = currentPrice;
    // double bigTPLevel = !bigTimeframeFVGModule->redLevels().isEmpty() ? (1-0.003)*bigTimeframeFVGModule->redLevels().first().botLevel : -1;
    // double small4TPLevel = !small4TimeframeFVGModule->redLevels().isEmpty() ? (1-0.003)*small4TimeframeFVGModule->redLevels().first().botLevel : -1;
    // m_tpPrice = bigTPLevel < 0 ? (small4TPLevel) : small4TPLevel < 0 ? bigTPLevel : std::min(bigTPLevel, small4TPLevel);
    // m_tpPrice = m_entryPrice + (2)*(m_entryPrice - m_stopLossPrice);
    // m_tpPrice = !bigTimeframeFVGModule->redLevels().isEmpty() ? (1-0.003)*bigTimeframeFVGModule->redLevels().first().botLevel
    //             : !small4TimeframeFVGModule->redLevels().isEmpty() ? (1-0.003)*small4TimeframeFVGModule->redLevels().first().botLevel
    //             // : !small3TimeframeFVGModule->redLevels().isEmpty() ? (1-0.001)*small3TimeframeFVGModule->redLevels().first().botLevel
    //             // : !small2TimeframeFVGModule->redLevels().isEmpty() ? (1-0.001)*small2TimeframeFVGModule->redLevels().first().botLevel
    //             // : !smallTimeframeFVGModule->redLevels().isEmpty() ? (1-0.000)*smallTimeframeFVGModule->redLevels().first().botLevel
    //             : -1;
    // double projectedIncome;
    // if(m_tpPrice < 0)
    // {
    //     return;
    //     // projectedIncome = 100;
    //     // m_isInPosition = true;
    //     // m_tpReached = true;
    // }
    // else
    // {
    //     // get at least a minimum amount of tp
    //     projectedIncome = (m_tpPrice-m_entryPrice)/m_entryPrice;
    //     if(projectedIncome < 0.004)
    //     {
    //         return;
    //     }
    //     // m_tpReached = false;
    //     m_isInPosition = true;
    // }
    auto smallTimeframeBoxMovingMinimumModule = smallObserver.getObserverModule(CandleObserverModuleType::BoxMovingMinimum).dynamicCast<BoxMovingMinimumCandleObserverModule>();
    smallTimeframeBoxMovingMinimumModule->clearLevels(m_movingMinimumBoxLength);
    m_isInPosition = true;
    createNewProfitPlan(MarketStatus::Rising, 1, false, currentTime);
    activeProfitPlan->setCurrentTimeBeforeCommands(currentTime);
    activeProfitPlan->setCurrentPriceBeforeCommands(currentPrice);
    activeProfitPlan->invest(1);
}

void FVGStrategy::createNewProfitPlan(MarketStatus::MarketStatusEnum marketStatus, ReliableDouble profitabilityIndex, bool investOpportunityOpen, QDateTime creationTime)
{
    activeProfitPlan.reset(new ProfitPlan);
    activeProfitPlan->setMarketStatus(marketStatus);
    activeProfitPlan->setProfitabilityIndex(profitabilityIndex);
    activeProfitPlan->setInvestOpportunityOpen(investOpportunityOpen);
    activeProfitPlan->setCurrentTimeBeforeCommands(creationTime);
    QObject::connect(activeProfitPlan.get(), &ProfitPlan::planFinished, this, [=, this]() {
        activeProfitPlan.clear();
    });
    emit newProfitPlan(activeProfitPlan);
}
