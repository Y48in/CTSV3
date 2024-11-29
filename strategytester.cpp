#include "strategytester.h"
#include "supportresistlevelv2.h"
#include "strategyprofiler.h"
#include "fvgstrategy.h"

StrategyTester::StrategyTester(QObject *parent)
    : QObject{parent}
{
    initializeBrokers();
    candleAdvanceTimer.setInterval(0);
    QObject::connect(&candleAdvanceTimer, &QTimer::timeout, this, [=, this]() {
        advanceByOneSmallestCandle();
    });
    QObject::connect(this, &StrategyTester::simulationFinished, this, [=, this]() {
        candleAdvanceTimer.stop();
        StrategyProfiler::instance()->printResults(m_strategy);
        // quint32 totalPlans {0};
        // quint32 tpPlans {0};
        // quint32 stopLossPlans {0};
        // double totalProfit {0};
        // double totalLoss {0};
        // qDebug() << "Executed Plans:";
        // for(const auto &executedPlan : std::as_const(executedPlans))
        // {
        //     ++totalPlans;
        //     switch (executedPlan->planCompletionType()) {
        //     case PlanCompletionType::TakeProfitReached:
        //         ++tpPlans;
        //         break;
        //     case PlanCompletionType::StopLossReached:
        //         ++stopLossPlans;
        //         break;
        //     default:
        //         break;
        //     }
        //     qDebug() << "----------------------------------- New Profit Plan -----------------------------------";
        //     qDebug() << QStringLiteral("Entry time:             %1").arg(executedPlan->entryTime().toString("yyyy-MM-dd HH:mm:ss"));
        //     qDebug() << QStringLiteral("Entry price:            %1").arg(executedPlan->entryPrice());
        //     qDebug() << QStringLiteral("Entry quote quantity:   %1").arg(executedPlan->entryQuoteQuantitySpent());
        //     qDebug() << QStringLiteral("Completion time:        %1").arg(executedPlan->completionTime().toString("yyyy-MM-dd HH:mm:ss"));
        //     static QMetaEnum metaEnum = QMetaEnum::fromType<PlanCompletionType::PlanCompletionTypeEnum>();
        //     qDebug() << QStringLiteral("Closure type:           %1").arg(metaEnum.valueToKey(executedPlan->planCompletionType()));
        //     qDebug() << QStringLiteral("Closure price:          %1").arg(executedPlan->closurePrice());
        //     qDebug() << QStringLiteral("Closure quote quantity: %1").arg(executedPlan->closureQuoteQuantityGained());
        //     qDebug() << QStringLiteral("Balance change percent: %1").arg(executedPlan->balanceChangePercent());
        //     if(executedPlan->balanceChangePercent() > 0)
        //         totalProfit += executedPlan->balanceChangePercent();
        //     else
        //         totalLoss += executedPlan->balanceChangePercent();
        // }
        // qDebug() << "------------------------ Summary ------------------------";
        // qDebug() << QStringLiteral("Winrate: %1% (%2/%3). Total profit: %4%").arg(static_cast<double>(tpPlans)/totalPlans*100).arg(tpPlans).arg(totalPlans).arg(totalProfit*100);
        // qDebug() << QStringLiteral("StopLoss: %1% (%2/%3). Total loss: %4%").arg(static_cast<double>(stopLossPlans)/totalPlans*100).arg(stopLossPlans).arg(totalPlans).arg(totalLoss*100);
        // qDebug() << QStringLiteral("Overall balance change: %1%").arg((m_currentWalletFreeQuoteQuantity-1)*100);
    });
}

void StrategyTester::candleHistoryDataReceived(CandleID candleID, QMap<QDateTime, CandleData> data)
{
    const auto &timeframe = candleID.timeframe;
    auto batchFetchCandleCount = brokers[m_broker]->candleDataRequestBatchMax(m_environment, m_market);
    // qDebug() << "received timeframe: " << timeframe;
    // qDebug() << "data size: " << data.size();
    // qDebug() << "batchFetchCandleCount: " << batchFetchCandleCount;
    if(!bankedCandles.contains(timeframe))
        return;
    auto &targetBank = bankedCandles[timeframe];
    if(data.isEmpty())
    {
        targetBank.fetchTime = std::min(m_simulationEndTime, targetBank.fetchTime.addMSecs(Timeframe::getCandleIntervalMS(timeframe) * batchFetchCandleCount));
        if(targetBank.fetchTimer->isActive())
            requestMissingCandleData(timeframe);
        return;
    }
    for(auto i = data.cbegin(), end = data.cend(); i != end; ++i)
    {
        const auto &candleOpenTime = i.key();
        const auto &candleData = i.value();
        if(targetBank.candles.contains(candleOpenTime))
            continue;
        targetBank.candles.insert(candleOpenTime, candleData);
    }
    static QMetaEnum timeFrameMetaEnum = QMetaEnum::fromType<Timeframe::TimeframeEnum>();
    qDebug() << QStringLiteral("banked timeframe %1 up to %2").arg(timeFrameMetaEnum.valueToKey(timeframe)).arg(targetBank.candles.lastKey().toString("yyyy-MM-dd HH:mm:ss"));
    if(std::abs(targetBank.candles.lastKey().msecsTo(m_simulationEndTime)) < Timeframe::getCandleIntervalMS(timeframe))
    {
        targetBank.fetchTimer->stop();
        targetBank.isInitialized = true;
        timeframesRequiringCompletion.remove(timeframe);
        if(timeframesRequiringCompletion.isEmpty())
            emit bankingCandlesFinished();
    }
    else
    {
        targetBank.fetchTimer->start();
        QTimer::singleShot(400, this, [=, this]() {
            if(targetBank.fetchTimer->isActive())
                requestMissingCandleData(timeframe);
        });
    }
}

void StrategyTester::requestMissingCandleData(Timeframe::TimeframeEnum timeframe)
{
    if(!brokers.contains(m_broker))
        return;
    auto &targetBankedCandles = bankedCandles[timeframe];
    if(targetBankedCandles.isInitialized)
        return;
    auto &targetBroker = brokers[m_broker];
    QDateTime startTime;
    QDateTime endTime;
    const auto &intervalMS = Timeframe::getCandleIntervalMS(timeframe);
    auto batchFetchCandleCount = targetBroker->candleDataRequestBatchMax(m_environment, m_market);
    if(!targetBankedCandles.candles.isEmpty())
    {
        targetBankedCandles.fetchTime  = targetBankedCandles.candles.lastKey();
    }
    startTime = targetBankedCandles.fetchTime;
    endTime = std::min(m_simulationEndTime, startTime.addMSecs(intervalMS * batchFetchCandleCount));
    // qDebug() << "requesting timeframe: " << timeframe;
    // qDebug() << "requesting start: " << startTime;
    // qDebug() << "requesting endTime: " << endTime;
    targetBroker->requestCandleData(this, m_environment, m_market, CandleID {m_pair, timeframe}, startTime, endTime, batchFetchCandleCount);
    targetBankedCandles.fetchTimer->start();
}

void StrategyTester::startBankingCandles()
{
    QScopedPointer<StrategyModuleBase> tempStrategySptr;
    bankedCandles.clear();
    timeframesRequiringCompletion.clear();
    switch (m_strategy) {
    case StrategyType::SupportResistLevelV2:
    {
        tempStrategySptr.reset(new SupportResistLevelV2);
    }
    break;
    case StrategyType::FVG:
    {
        tempStrategySptr.reset(new FVGStrategy);
    }
    break;
    default:
        return;
    }
    auto tempStrategyICandleRawPtr = dynamic_cast<ICandleModule *>(tempStrategySptr.get());
    auto requiredTimeframes = tempStrategyICandleRawPtr->requiredCandleSubscriptionTimeframes();
    int offsetMsec {0};
    for(const auto &timeframe : std::as_const(requiredTimeframes))
    {
        static QMetaEnum timeFrameMetaEnum = QMetaEnum::fromType<Timeframe::TimeframeEnum>();
        qDebug() << QStringLiteral("Getting data for timeframe %1").arg(timeFrameMetaEnum.valueToKey(timeframe));
        auto &bankData = bankedCandles[timeframe];
        bankData.fetchTime = m_simulationEarliestTime;
        bankData.fetchTimer->setInterval(10000);
        QObject::connect(bankData.fetchTimer.get(), &QTimer::timeout, this, [=, this]() {
            requestMissingCandleData(timeframe);
        });
        QTimer::singleShot(offsetMsec, this, [=, this]() {
            requestMissingCandleData(timeframe);
        });
        offsetMsec += 1000;
        timeframesRequiringCompletion.insert(timeframe);
    }
}

void StrategyTester::stopBankingCandles()
{
    for(auto i = bankedCandles.cbegin(), end = bankedCandles.cend(); i != end; ++i)
    {
        const auto &timeframe = i.key();
        const auto &bankData = i.value();
        bankData.fetchTimer->stop();
    }
}

void StrategyTester::startSimulation()
{
    setCurrentSimulationTime(m_simulationStartTime);
    switch (m_strategy) {
    case StrategyType::SupportResistLevelV2:
    {
        m_strategyModule.reset(new SupportResistLevelV2);
        QObject::connect(m_strategyModule.get(), &StrategyModuleBase::newProfitPlan, this, [=, this](QSharedPointer<ProfitPlan> profitPlan) {
            StrategyProfiler::instance()->onNewProfitPlan(m_strategy, m_broker, m_environment, m_market, m_pair, profitPlan);
        });
        m_strategyModule->setCustomDateTime(m_currentSimulationTime);
        setStrategyInitialized(false);
    }
    break;
    case StrategyType::FVG:
    {
        m_strategyModule.reset(new FVGStrategy);
        QObject::connect(m_strategyModule.get(), &StrategyModuleBase::newProfitPlan, this, [=, this](QSharedPointer<ProfitPlan> profitPlan) {
            StrategyProfiler::instance()->onNewProfitPlan(m_strategy, m_broker, m_environment, m_market, m_pair, profitPlan);
        });
        m_strategyModule->setCustomDateTime(m_currentSimulationTime);
        setStrategyInitialized(false);
    }
    break;
    default:
        return;
    }
    m_strategyModule->setBroker(brokers[m_broker]);
    m_strategyModule->setEnvironment(m_environment);
    m_strategyModule->setMarket(m_market);
    m_strategyModule->setPair(m_pair);
    auto candleRawPtr = dynamic_cast<ICandleModule *>(m_strategyModule.get());
    if(candleRawPtr)
    {
        QObject *strategyAsQObject = qobject_cast<QObject *>(m_strategyModule.get());
        candleRawPtr->setCandleRequestCallback([=, this](Timeframe::TimeframeEnum timeframe, QDateTime startTimeInp, QDateTime endTimeInp) {
            QTimer::singleShot(0, strategyAsQObject, [=, this]() {
                // qDebug() << "timeframe: " << timeframe;
                // qDebug() << "requested " << startTimeInp << " to " << endTimeInp;
                QDateTime startTime = startTimeInp, endTime = endTimeInp;
                auto applyBounds = [=, this](QDateTime &targetDateTime) {
                    if(targetDateTime < m_simulationEarliestTime)
                        targetDateTime = m_simulationEarliestTime;
                    else if(targetDateTime > *m_currentSimulationTime)
                        targetDateTime = *m_currentSimulationTime;
                };
                applyBounds(startTime);
                applyBounds(endTime);
                QMap<QDateTime, CandleData> data;
                auto &targetCandles = bankedCandles[timeframe].candles;
                for(auto i = targetCandles.lowerBound(startTime), end = targetCandles.upperBound(endTime); i != end; ++i)
                {
                    bankedCandles[timeframe].currentIterator = targetCandles.constFind(i.key());
                    const auto &candleOpenTime = i.key();
                    const auto &candleData = i.value();
                    data.insert(candleOpenTime, candleData);
                }
                // qDebug() << "targetCandles first key: " << targetCandles.firstKey();
                // qDebug() << "data size: " << data.size();
                // qDebug() << "sent" << startTime << "to" << endTime;
                // return;
                candleRawPtr->candleHistoryDataReceived(CandleID {m_pair, timeframe}, data);
            });
        });
        candleRawPtr->setCandleDataRequestBatchMax(brokers[m_broker]->candleDataRequestBatchMax(m_environment, m_market));
    }
    QObject::connect(m_strategyModule.get(), &StrategyModuleBase::initialized, this, [=, this]() {
        setStrategyInitialized(true);
    });
    QObject::connect(m_strategyModule.get(), &StrategyModuleBase::newProfitPlan, this, [=, this](QSharedPointer<ProfitPlan> profitPlan) {
        activeProfitPlan = profitPlan;
        QObject::connect(activeProfitPlan.get(), &ProfitPlan::planFinished, this, &StrategyTester::handlePlanFinished);
        // QObject::connect(activeProfitPlan.get(), &ProfitPlan::investSignal, this, &StrategyTester::handleInvestSignal);
        // QObject::connect(activeProfitPlan.get(), &ProfitPlan::pullOutSignal, this, &StrategyTester::handlePullOutSignal);
    });
    for(auto i = bankedCandles.begin(), end = bankedCandles.end(); i != end; ++i)
    {
        auto &timeframe = i.key();
        auto &targetBank = i.value();
        targetBank.currentIterator = targetBank.candles.cbegin();
    }
    candleAdvanceTimer.start();
}

void StrategyTester::runToNextStop()
{
    candleAdvanceTimer.start();
}

void StrategyTester::advanceByOneSmallestCandle()
{
    if(*m_currentSimulationTime >= m_simulationEndTime
        || *m_currentSimulationTime >= m_simulationNextStopTime)
    {
        candleAdvanceTimer.stop();
        return;
    }
    auto candleRawPtr = dynamic_cast<ICandleModule *>(m_strategyModule.get());
    auto tradeRawPtr = dynamic_cast<ITradeModule *>(m_strategyModule.get());
    // advance smallest timeframe up to biggest one
    setCurrentSimulationTime(m_currentSimulationTime->addMSecs(Timeframe::getCandleIntervalMS(bankedCandles.firstKey())));
    for(auto i = bankedCandles.begin(), end = bankedCandles.end(); i != end; ++i)
    {
        auto &timeframe = i.key();
        // m_currentCandleTimeframe = timeframe;
        auto &targetBank = i.value();
        if(*m_currentSimulationTime < targetBank.currentIterator.key().addMSecs(Timeframe::getCandleIntervalMS(timeframe)))
            continue;
        while(targetBank.currentIterator != targetBank.candles.cend() && *m_currentSimulationTime >= targetBank.currentIterator.key())
        {
            const auto &currentCandle = targetBank.currentIterator.value();
            // m_currentCandleData = currentCandle;
            // m_currentCandleOpenTime = targetBank.currentIterator.key();
            if(tradeRawPtr && timeframe == bankedCandles.firstKey())
            {
                QSharedPointer<NewTradeReport> tradeReport {new NewTradeReport};
                tradeReport->time = currentCandle.candleOpenTime.addMSecs(Timeframe::getCandleIntervalMS(timeframe));
                double distance = std::abs(currentCandle.openPrice - currentCandle.lowestPrice);
                quint32 step {100};
                for(int j = 0; j < step+1; ++j)
                {
                    tradeReport->price = currentCandle.openPrice -j/step*distance;
                    tradeRawPtr->onNewTrade(tradeReport);
                }
                distance = std::abs(currentCandle.highestPrice - currentCandle.openPrice);
                for(int j = 0; j < step+1; ++j)
                {
                    tradeReport->price = currentCandle.openPrice +j/step*distance;
                    tradeRawPtr->onNewTrade(tradeReport);
                }
            }
            if(candleRawPtr)
            {
                static QMetaEnum timeFrameMetaEnum = QMetaEnum::fromType<Timeframe::TimeframeEnum>();
                // qDebug() << QStringLiteral("Feeding timeframe %1 candleTime %2").arg(timeFrameMetaEnum.valueToKey(timeframe), m_currentCandleOpenTime.toString("yyyy-MM-dd hh:mm:ss"));
                candleRawPtr->onNewCandle(timeframe, QSharedPointer<CandleData> {new CandleData(currentCandle)});
            }
            // if(activePlanExecutionDetails && i == bankedCandles.begin() && tradeRawPtr)
            // {
            //     if(currentCandle.lowestPrice <= activeProfitPlan->stopLossPrice())
            //     {
            //         activePlanExecutionDetails->setIsCompleted(true);
            //         activePlanExecutionDetails->setCompletionTime(*m_currentSimulationTime);
            //         activePlanExecutionDetails->setPlanCompletionType(PlanCompletionType::StopLossReached);
            //         activePlanExecutionDetails->setClosurePrice(m_currentCandleData.closePrice);
            //         double harvestAmount = activePlanExecutionDetails->entryQuoteQuantitySpent()*activePlanExecutionDetails->closurePrice()/activePlanExecutionDetails->entryPrice();
            //         double fee = harvestAmount * m_exchangeFeePercentPerTrade;
            //         harvestAmount -= fee;
            //         setCurrentWalletFreeQuoteQuantity(m_currentWalletFreeQuoteQuantity + harvestAmount);
            //         activePlanExecutionDetails->setClosureQuoteQuantityGained(harvestAmount);
            //         activePlanExecutionDetails->setBalanceChangePercent((activePlanExecutionDetails->closureQuoteQuantityGained() - activePlanExecutionDetails->entryQuoteQuantitySpent())/activePlanExecutionDetails->entryQuoteQuantitySpent());
            //         executedPlans.append(activePlanExecutionDetails);
            //         activePlanExecutionDetails.clear();
            //         QSharedPointer<NewTradeReport> tradeReport {new NewTradeReport};
            //         tradeReport->price = activeProfitPlan->stopLossPrice();
            //         tradeRawPtr->onNewTrade(tradeReport);
            //     }
            //     else if(currentCandle.highestPrice >= activeProfitPlan->tpPrice())
            //     {
            //         activePlanExecutionDetails->setIsCompleted(true);
            //         activePlanExecutionDetails->setCompletionTime(*m_currentSimulationTime);
            //         activePlanExecutionDetails->setPlanCompletionType(PlanCompletionType::TakeProfitReached);
            //         activePlanExecutionDetails->setClosurePrice(m_currentCandleData.closePrice);
            //         double harvestAmount = activePlanExecutionDetails->entryQuoteQuantitySpent()*activePlanExecutionDetails->closurePrice()/activePlanExecutionDetails->entryPrice();
            //         double fee = harvestAmount * m_exchangeFeePercentPerTrade;
            //         harvestAmount -= fee;
            //         setCurrentWalletFreeQuoteQuantity(m_currentWalletFreeQuoteQuantity + harvestAmount);
            //         activePlanExecutionDetails->setClosureQuoteQuantityGained(harvestAmount);
            //         activePlanExecutionDetails->setBalanceChangePercent((activePlanExecutionDetails->closureQuoteQuantityGained() - activePlanExecutionDetails->entryQuoteQuantitySpent())/activePlanExecutionDetails->entryQuoteQuantitySpent());
            //         executedPlans.append(activePlanExecutionDetails);
            //         activePlanExecutionDetails.clear();
            //         QSharedPointer<NewTradeReport> tradeReport {new NewTradeReport};
            //         tradeReport->price = activeProfitPlan->tpPrice();
            //         tradeRawPtr->onNewTrade(tradeReport);
            //     }
            // }
            ++targetBank.currentIterator;
        }
        // const auto &currentIt = targetBank.currentIterator;
        // const auto &lastkey = targetBank.candles.lastKey();
        // const auto &last = targetBank.candles.last();
        // const auto &currsim = *m_currentSimulationTime;
        // const auto &curritkey = targetBank.currentIterator.key();
        // const auto &mm = targetBank.currentIterator.key().addMSecs(Timeframe::getCandleIntervalMS(timeframe));
    }
    if(*m_currentSimulationTime >= m_simulationEndTime
        || *m_currentSimulationTime >= m_simulationNextStopTime)
    {
        // if(activePlanExecutionDetails)
        // {
        //     activePlanExecutionDetails->setIsCompleted(true);
        //     activePlanExecutionDetails->setCompletionTime(*m_currentSimulationTime);
        //     activePlanExecutionDetails->setPlanCompletionType(PlanCompletionType::PulledOutManually);
        //     activePlanExecutionDetails->setClosurePrice(m_currentCandleData.closePrice);
        //     double harvestAmount = activePlanExecutionDetails->entryQuoteQuantitySpent()*activePlanExecutionDetails->closurePrice()/activePlanExecutionDetails->entryPrice();
        //     double fee = harvestAmount * m_exchangeFeePercentPerTrade;
        //     harvestAmount -= fee;
        //     setCurrentWalletFreeQuoteQuantity(m_currentWalletFreeQuoteQuantity + harvestAmount);
        //     activePlanExecutionDetails->setClosureQuoteQuantityGained(harvestAmount);
        //     activePlanExecutionDetails->setBalanceChangePercent((activePlanExecutionDetails->closureQuoteQuantityGained() - activePlanExecutionDetails->entryQuoteQuantitySpent())/activePlanExecutionDetails->entryQuoteQuantitySpent());
        //     executedPlans.append(activePlanExecutionDetails);
        //     activePlanExecutionDetails.clear();
        // }
        emit simulationFinished();
    }
}

// void StrategyTester::handleInvestSignal(double investableBalanceRateToUse)
// {
//     double quoteToInvest = m_currentWalletFreeQuoteQuantity * investableBalanceRateToUse;
//     setCurrentWalletFreeQuoteQuantity(m_currentWalletFreeQuoteQuantity - quoteToInvest);
//     double fee = m_exchangeFeePercentPerTrade*quoteToInvest;
//     quoteToInvest -= fee;
//     // for now we assume 100% of wallet is used in each investment
//     if(!activePlanExecutionDetails)
//     {
//         activePlanExecutionDetails.reset(new PlanExecutionDetails);
//         activePlanExecutionDetails->setEntryTime(*m_currentSimulationTime);
//         activePlanExecutionDetails->setEntryPrice(m_currentCandleData.closePrice);
//         activePlanExecutionDetails->setEntryQuoteQuantitySpent(quoteToInvest);
//     }
// }

// void StrategyTester::handlePullOutSignal(double availableAssetBalanceRateToSell)
// {
//     // TODO: complete after adding multiple entry points
//     // if(!activePlanExecutionDetails)
//     //     return;
//     // activePlanExecutionDetails->setCompletionTime(*m_currentSimulationTime);
//     // activePlanExecutionDetails->setIsCompleted(true);
// }

void StrategyTester::handlePlanFinished()
{
    // TODO: handle profit plan termination as profit plan execution completion
    activeProfitPlan.clear();
}

void StrategyTester::initializeBrokers()
{
    auto connectBrokerSignals = [=, this](IBroker *broker) {
        const auto brokerType = broker->brokerType();
        QObject::connect(broker, &IBroker::newCandle, this, [=, this](BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID, QSharedPointer<CandleData> newCandleDataReport) {
        });
    };
    brokers[BrokerType::BingX] = BingX::instance();
    brokers[BrokerType::BingX]->getPairInfos(BrokerEnvironment::MainNet, MarketType::Spot);
    connectBrokerSignals(brokers[BrokerType::BingX].get());
}

qreal StrategyTester::currentWalletFreeQuoteQuantity() const
{
    return m_currentWalletFreeQuoteQuantity;
}

void StrategyTester::setCurrentWalletFreeQuoteQuantity(qreal newCurrentWalletFreeQuoteQuantity)
{
    if (qFuzzyCompare(m_currentWalletFreeQuoteQuantity, newCurrentWalletFreeQuoteQuantity))
        return;
    m_currentWalletFreeQuoteQuantity = newCurrentWalletFreeQuoteQuantity;
    emit currentWalletFreeQuoteQuantityChanged();
}

QDateTime StrategyTester::currentSimulationTime() const
{
    return *m_currentSimulationTime;
}

void StrategyTester::setCurrentSimulationTime(const QDateTime &newCurrentSimulationTime)
{
    if (*m_currentSimulationTime == newCurrentSimulationTime)
        return;
    *m_currentSimulationTime = newCurrentSimulationTime;
    emit currentSimulationTimeChanged();
}

qreal StrategyTester::exchangeFeePercentPerTrade() const
{
    return m_exchangeFeePercentPerTrade;
}

void StrategyTester::setExchangeFeePercentPerTrade(qreal newExchangeFeePercentPerTrade)
{
    if (qFuzzyCompare(m_exchangeFeePercentPerTrade, newExchangeFeePercentPerTrade))
        return;
    m_exchangeFeePercentPerTrade = newExchangeFeePercentPerTrade;
    emit exchangeFeePercentPerTradeChanged();
}

bool StrategyTester::strategyInitialized() const
{
    return m_strategyInitialized;
}

void StrategyTester::setStrategyInitialized(bool newStrategyInitialized)
{
    if (m_strategyInitialized == newStrategyInitialized)
        return;
    m_strategyInitialized = newStrategyInitialized;
    emit strategyInitializedChanged();
}

QDateTime StrategyTester::simulationNextStopTime() const
{
    return m_simulationNextStopTime;
}

void StrategyTester::setSimulationNextStopTime(const QDateTime &newSimulationNextStopTime)
{
    if (m_simulationNextStopTime == newSimulationNextStopTime)
        return;
    m_simulationNextStopTime = newSimulationNextStopTime;
    emit simulationNextStopTimeChanged();
}

QDateTime StrategyTester::simulationStartTime() const
{
    return m_simulationStartTime;
}

void StrategyTester::setSimulationStartTime(const QDateTime &newSimulationStartTime)
{
    if (m_simulationStartTime == newSimulationStartTime)
        return;
    m_simulationStartTime = newSimulationStartTime;
    emit simulationStartTimeChanged();
    // qDebug() << "simulation start time: " << m_simulationStartTime;
}

QDateTime StrategyTester::simulationEndTime() const
{
    return m_simulationEndTime;
}

void StrategyTester::setSimulationEndTime(const QDateTime &newSimulationEndTime)
{
    if (m_simulationEndTime == newSimulationEndTime)
        return;
    m_simulationEndTime = newSimulationEndTime;
    emit simulationEndTimeChanged();
}

QDateTime StrategyTester::simulationEarliestTime() const
{
    return m_simulationEarliestTime;
}

void StrategyTester::setSimulationEarliestTime(const QDateTime &newSimulationEarliestTime)
{
    if (m_simulationEarliestTime == newSimulationEarliestTime)
        return;
    m_simulationEarliestTime = newSimulationEarliestTime;
    emit simulationEarliestTimeChanged();
}

BrokerType::BrokerTypeEnum StrategyTester::broker() const
{
    return m_broker;
}

void StrategyTester::setBroker(const BrokerType::BrokerTypeEnum &newBroker)
{
    if (m_broker == newBroker)
        return;
    m_broker = newBroker;
    emit brokerChanged();
}

BrokerEnvironment::BrokerEnvironmentEnum StrategyTester::environment() const
{
    return m_environment;
}

void StrategyTester::setEnvironment(const BrokerEnvironment::BrokerEnvironmentEnum &newEnvironment)
{
    if (m_environment == newEnvironment)
        return;
    m_environment = newEnvironment;
    emit environmentChanged();
}

MarketType::MarketTypeEnum StrategyTester::market() const
{
    return m_market;
}

void StrategyTester::setMarket(const MarketType::MarketTypeEnum &newMarket)
{
    if (m_market == newMarket)
        return;
    m_market = newMarket;
    emit marketChanged();
}

QVariant StrategyTester::pair() const
{
    QVariantMap result;
    result["base"] = m_pair.baseCurrency.nameString;
    result["quote"] = m_pair.quoteCurrency.nameString;
    return result;
}

void StrategyTester::setPair(const QVariant &newPairVar)
{
    QVariantMap varMap = newPairVar.toMap();
    TradingPair newPair {varMap["base"].toString(), varMap["quote"].toString()};
    if (m_pair == newPair)
        return;
    m_pair = newPair;
    emit pairChanged();
}

StrategyType::StrategyTypeEnum StrategyTester::strategy() const
{
    return m_strategy;
}

void StrategyTester::setStrategy(const StrategyType::StrategyTypeEnum &newStrategy)
{
    if (m_strategy == newStrategy)
        return;
    m_strategy = newStrategy;
    emit strategyChanged();
}
