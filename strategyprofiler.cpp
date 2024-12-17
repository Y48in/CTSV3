#include "strategyprofiler.h"
#include "bingx.h"
#include "coinex.h"

StrategyProfiler::StrategyProfiler()
{}

void StrategyProfiler::onNewProfitPlan(StrategyType::StrategyTypeEnum strategy, BrokerType::BrokerTypeEnum broker, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, QSharedPointer<ProfitPlan> profitPlan)
{
    double feeRate;
    switch (broker) {
    case BrokerType::BingX:
        feeRate = BingX::instance()->takerFee(environment, market);
        break;
    case BrokerType::CoinEx:
        feeRate = CoinEx::instance()->takerFee(environment, market);
        break;
    default:
        return;
    }
    QWeakPointer<ProfitPlan> profitPlanWeakPtr {profitPlan};
    QSharedPointer<PlanExecutionDetails> planDetailsHolder {new PlanExecutionDetails};
    QDateTime creationTime = profitPlan->currentTimeBeforeCommands();
    recordedPlans[strategy][broker][environment][market][pair].insert(creationTime, planDetailsHolder);
    planDetailsHolder->setCreationTime(creationTime);
    QObject::connect(profitPlan.get(), &ProfitPlan::investSignal, this, [=, this](double investableBalanceRateToUse) {
        auto profitPlanSptr = profitPlanWeakPtr.lock();
        if(!profitPlanSptr)
            return;
        auto &targetDetails = recordedPlans[strategy][broker][environment][market][pair][creationTime];
        targetDetails->handleInvestSignal(investableBalanceRateToUse, profitPlanSptr->currentTimeBeforeCommands(), profitPlanSptr->currentPriceBeforeCommands());
    });
    QObject::connect(profitPlan.get(), &ProfitPlan::pullOutSignal, this, [=, this](double availableAssetBalanceRateToSell) {
        auto profitPlanSptr = profitPlanWeakPtr.lock();
        if(!profitPlanSptr)
            return;
        auto &targetDetails = recordedPlans[strategy][broker][environment][market][pair][creationTime];
        targetDetails->handlePulloutSignal(availableAssetBalanceRateToSell, profitPlanSptr->currentTimeBeforeCommands(), profitPlanSptr->currentPriceBeforeCommands());
    });
    QObject::connect(profitPlan.get(), &ProfitPlan::planFinished, this, [=, this]() {
        auto profitPlanSptr = profitPlanWeakPtr.lock();
        if(!profitPlanSptr)
            return;
        auto &targetDetails = recordedPlans[strategy][broker][environment][market][pair][creationTime];
        targetDetails->setCompletionTime(profitPlanSptr->currentTimeBeforeCommands());
        targetDetails->setIsCompleted(true);
        if(targetDetails->simpleTradeDetailsList().isEmpty())
        {
            targetDetails->setPlanCompletionType(PlanCompletionType::PulledOutManually);
        }
        else
        {
            double initialQuoteQuantity {1000};
            double quoteQuantity = initialQuoteQuantity;
            double baseQuantity = 0.0;
            for(const auto &tradeDetails : targetDetails->simpleTradeDetailsList())
            {
                if(tradeDetails.side == OrderSide::Buy)
                {
                    double valueToInvest = tradeDetails.rateToUse * quoteQuantity;
                    quoteQuantity -= valueToInvest;
                    valueToInvest *= (1-feeRate);
                    baseQuantity += valueToInvest/tradeDetails.price;
                }
                else
                {
                    double amountToPullOut = tradeDetails.rateToUse * baseQuantity;
                    baseQuantity -= amountToPullOut;
                    double returnValue = amountToPullOut*tradeDetails.price;
                    returnValue *= (1-feeRate);
                    quoteQuantity += returnValue;
                }
            }
            if(!qFuzzyCompare(baseQuantity, 0))
            {
                double returnValue = baseQuantity*profitPlanSptr->currentPriceBeforeCommands();
                returnValue *= (1-feeRate);
                quoteQuantity += returnValue;
            }
            targetDetails->setBalanceChangePercent((quoteQuantity-initialQuoteQuantity)/initialQuoteQuantity*100);
            if(targetDetails->balanceChangePercent() > 0)
                targetDetails->setPlanCompletionType(PlanCompletionType::TakeProfitReached);
            else
                targetDetails->setPlanCompletionType(PlanCompletionType::StopLossReached);
        }
    });
}

void StrategyProfiler::printResults(StrategyType::StrategyTypeEnum strategy)
{
    quint32 totalPlans {0};
    quint32 tpPlans {0};
    quint32 stopLossPlans {0};
    double totalProfit {0};
    double totalLoss {0};
    qDebug() << "Executed Plans:";
    for(auto i = recordedPlans[strategy].cbegin(), end = recordedPlans[strategy].cend(); i != end; ++i)
    {
        const auto &broker = i.key();
        const auto &hashTail = i.value();
        for(auto i = hashTail.cbegin(), end = hashTail.cend(); i != end; ++i)
        {
            const auto &environment = i.key();
            const auto &hashTail = i.value();
            for(auto i = hashTail.cbegin(), end = hashTail.cend(); i != end; ++i)
            {
                const auto &market = i.key();
                const auto &hashTail = i.value();
                for(auto i = hashTail.cbegin(), end = hashTail.cend(); i != end; ++i)
                {
                    const auto &pair = i.key();
                    const auto &executedPlanDetailsMap = i.value();
                    for(auto i = executedPlanDetailsMap.cbegin(), end = executedPlanDetailsMap.cend(); i != end; ++i)
                    {
                        const auto &time = i.key();
                        const auto &executiondetails = i.value();
                        ++totalPlans;
                        qDebug() << "----------------------------------- New Profit Plan" << broker << environment << market << pair.toString() << "-----------------------------------";
                        qDebug() << QStringLiteral("creation   time:             %1").arg(executiondetails->creationTime().toString("yyyy-MM-dd HH:mm:ss"));
                        qDebug() << "trades:";
                        for(const auto &tradeDetails : executiondetails->simpleTradeDetailsList())
                        {
                            qDebug() << "side:" << tradeDetails.side;
                            qDebug() << "time:" << tradeDetails.time;
                            qDebug() << "price: " << tradeDetails.price;
                            qDebug() << "rateToUse: " << tradeDetails.rateToUse;
                        }
                        static QMetaEnum metaEnum = QMetaEnum::fromType<PlanCompletionType::PlanCompletionTypeEnum>();
                        qDebug() << QStringLiteral("Closure type:           %1").arg(metaEnum.valueToKey(executiondetails->planCompletionType()));
                        switch (executiondetails->planCompletionType()) {
                        case PlanCompletionType::TakeProfitReached:
                            ++tpPlans;
                            break;
                        case PlanCompletionType::StopLossReached:
                            ++stopLossPlans;
                            break;
                        default:
                            break;
                        }
                        qDebug() << QStringLiteral("Balance change percent: %%1").arg(executiondetails->balanceChangePercent());
                        if(executiondetails->balanceChangePercent() > 0)
                            totalProfit += executiondetails->balanceChangePercent();
                        else
                            totalLoss += executiondetails->balanceChangePercent();
                        qDebug() << QStringLiteral("completion time:             %1").arg(executiondetails->completionTime().toString("yyyy-MM-dd HH:mm:ss"));
                    }
                }
            }
        }
    }
    qDebug() << "------------------------ Summary ------------------------";
    qDebug() << QStringLiteral("Winrate: %%1 (%2/%3). Total profit: %%4").arg(static_cast<double>(tpPlans)/totalPlans*100).arg(tpPlans).arg(totalPlans).arg(totalProfit);
    qDebug() << QStringLiteral("StopLoss: %%1 (%2/%3). Total loss: %%4").arg(static_cast<double>(stopLossPlans)/totalPlans*100).arg(stopLossPlans).arg(totalPlans).arg(totalLoss);
    qDebug() << QStringLiteral("Overall balance change: %%1").arg(totalProfit+totalLoss);
}
