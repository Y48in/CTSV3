#include "spotmarketmanager.h"
#include <QTimer>

SpotMarketManager::SpotMarketManager(SpotBalanceManager &balanceManager, QObject *parent)
    : QObject{parent}
    , m_balanceManager(balanceManager)
{
    // QObject::connect(&m_balanceManager, &SpotBalanceManager::balanceAvailableChanged, this, [=, this](Currency changedCurrency, double available) {
    //     QTimer::singleShot(2000, this, [=, this]() {
    //         onBalanceAvailableChanged(changedCurrency, available);
    //     });
    // });
    QObject::connect(&m_balanceManager, &SpotBalanceManager::balanceAvailableChanged, this, &SpotMarketManager::onBalanceAvailableChanged);
    QObject::connect(&m_balanceManager, &SpotBalanceManager::balancesAvailableFetched, this, [&](QSharedPointer<QHash<Currency, double> > newAvailableQuantities) {
        for(auto i = newAvailableQuantities->cbegin(), end = newAvailableQuantities->cend(); i != end; ++i)
        {
            const auto &currency = i.key();
            const auto &newAvailableQuantity = i.value();
            onBalanceAvailableChanged(currency, newAvailableQuantity);
        }
    });
}

void SpotMarketManager::setPriceTracker(QSharedPointer<PriceTracker> priceTracker)
{
    m_priceTracker = priceTracker;
    QObject::connect(m_priceTracker.get(), &PriceTracker::newPriceAdded, this, &SpotMarketManager::onPriceAdded);
}

void SpotMarketManager::setPriority(StrategyType::StrategyTypeEnum strategy, quint32 newPriority)
{
    if(newPriority == 0)
        return;
    // update allProfitPlans, investedMarketsCategorizedAndSorted, investableMarketsCategorizedAndSorted
    quint32 oldLowestPriority = strategyPrioritiesReverse.isEmpty() ? 1 : strategyPrioritiesReverse.lastKey()+1;
    bool oldPriorityExisted {false};
    quint32 oldPriority;
    if(strategyPriorities.contains(strategy))
    {
        oldPriorityExisted = true;
        oldPriority = strategyPriorities[strategy];
        if(oldPriority == newPriority)
            return;
        strategyPrioritiesReverse[oldPriority].remove(strategy);
        if(strategyPrioritiesReverse[oldPriority].isEmpty())
            strategyPrioritiesReverse.remove(oldPriority);
    }
    strategyPriorities[strategy] = newPriority;
    strategyPrioritiesReverse[newPriority].insert(strategy);
    QHash<Currency, QMap<quint32, QHash<StrategyType::StrategyTypeEnum, QSharedPointer<ProfitPlan> > > > plansToRelocate;
    if(oldPriorityExisted)
    {
        for(auto i = allProfitPlans.cbegin(), end = allProfitPlans.cend(); i != end; ++i)
        {
            const auto &baseCurrency = i.key();
            const auto &sortedMap = i.value();
            for(auto j = sortedMap.cbegin(), jEnd = sortedMap.cend(); j != jEnd; ++j)
            {
                const auto &priority = j.key();
                if(priority != oldPriority)
                    continue;
                const auto &strategyHash = j.value();
                for(auto k = strategyHash.cbegin(), kEnd = strategyHash.cend(); k != kEnd; ++k)
                {
                    const auto &strategyType = k.key();
                    if(strategyType != strategy)
                        continue;
                    const auto &profitPlan = k.value();
                    plansToRelocate[baseCurrency][priority].insert(strategyType, profitPlan);
                }
            }
        }
        for(auto i = plansToRelocate.cbegin(), end = plansToRelocate.cend(); i != end; ++i)
        {
            const auto &baseCurrency = i.key();
            const auto &sortedMap = i.value();
            for(auto j = sortedMap.cbegin(), jEnd = sortedMap.cend(); j != jEnd; ++j)
            {
                const auto &priority = j.key();
                const auto &strategyHash = j.value();
                for(auto k = strategyHash.cbegin(), kEnd = strategyHash.cend(); k != kEnd; ++k)
                {
                    const auto &strategyType = k.key();
                    const auto &profitPlan = k.value();
                    allProfitPlans[baseCurrency][priority].remove(strategyType);
                    if(allProfitPlans[baseCurrency][priority].isEmpty())
                        allProfitPlans[baseCurrency].remove(priority);
                    allProfitPlans[baseCurrency][newPriority].insert(strategyType, profitPlan);
                    auto updateSortedHash = [&](QHash<MarketStatus::MarketStatusEnum, QMap<quint32, QMap<ReliableDouble, QSet<Currency> > > > &sortedHash) {
                        if(!sortedHash[MarketStatus::Rising].contains(priority) || !sortedHash[MarketStatus::Rising][priority].contains(profitPlan->profitabilityIndex()) || !sortedHash[MarketStatus::Rising][priority][profitPlan->profitabilityIndex()].contains(baseCurrency))
                            return;
                        sortedHash[MarketStatus::Rising][priority][profitPlan->profitabilityIndex()].remove(baseCurrency);
                        if(sortedHash[MarketStatus::Rising][priority][profitPlan->profitabilityIndex()].isEmpty())
                        {
                            sortedHash[MarketStatus::Rising][priority].remove(profitPlan->profitabilityIndex());
                            if(sortedHash[MarketStatus::Rising][priority].isEmpty())
                                sortedHash[MarketStatus::Rising].remove(priority);
                        }
                        sortedHash[MarketStatus::Rising][newPriority][profitPlan->profitabilityIndex()].insert(baseCurrency);
                    };
                    // these ifs are here to remove cases that we know would never happen, to improve performance
                    if(profitPlan->investOpportunityOpen())
                        updateSortedHash(investableMarketsCategorizedAndSorted);
                    updateSortedHash(investedMarketsCategorizedAndSorted);
                }
            }
        }
    }
    auto newLowestPriority = strategyPrioritiesReverse.isEmpty() ? 1 : strategyPrioritiesReverse.lastKey()+1;
    if(oldLowestPriority != newLowestPriority)
    {
        // if lowestPriority is updated, move all pairs that are present but dont have a strategyPriority assigned to them to the lowest priority available after the last assigned one
        QHash<Currency, QMap<quint32, QHash<StrategyType::StrategyTypeEnum, QSharedPointer<ProfitPlan> > > > plansToRelocate;
        for(auto i = allProfitPlans.cbegin(), end = allProfitPlans.cend(); i != end; ++i)
        {
            const auto &baseCurrency = i.key();
            const auto &sortedMap = i.value();
            if(sortedMap.contains(oldLowestPriority))
            {
                for(auto j = sortedMap[oldLowestPriority].cbegin(), jEnd = sortedMap[oldLowestPriority].cend(); j != jEnd; ++j)
                {
                    const auto &strategyType = j.key();
                    if(strategyPriorities.contains(strategyType))
                        continue;
                    const auto &profitPlan = j.value();
                    plansToRelocate[baseCurrency][oldLowestPriority].insert(strategyType, profitPlan);
                }
            }
        }
        for(auto i = plansToRelocate.cbegin(), end = plansToRelocate.cend(); i != end; ++i)
        {
            const auto &baseCurrency = i.key();
            const auto &sortedMap = i.value();
            for(auto j = sortedMap.cbegin(), jEnd = sortedMap.cend(); j != jEnd; ++j)
            {
                const auto &priority = j.key();
                const auto &strategyHash = j.value();
                for(auto k = strategyHash.cbegin(), kEnd = strategyHash.cend(); k != kEnd; ++k)
                {
                    const auto &strategyType = k.key();
                    const auto &profitPlan = k.value();
                    allProfitPlans[baseCurrency][priority].remove(strategyType);
                    if(allProfitPlans[baseCurrency][priority].isEmpty())
                        allProfitPlans[baseCurrency].remove(priority);
                    allProfitPlans[baseCurrency][newLowestPriority].insert(strategyType, profitPlan);
                    auto updateSortedHash = [&](QHash<MarketStatus::MarketStatusEnum, QMap<quint32, QMap<ReliableDouble, QSet<Currency> > > > &sortedHash) {
                        if(!sortedHash[MarketStatus::Rising].contains(priority) || !sortedHash[MarketStatus::Rising][priority].contains(profitPlan->profitabilityIndex()) || !sortedHash[MarketStatus::Rising][priority][profitPlan->profitabilityIndex()].contains(baseCurrency))
                            return;
                        sortedHash[MarketStatus::Rising][priority][profitPlan->profitabilityIndex()].remove(baseCurrency);
                        if(sortedHash[MarketStatus::Rising][priority][profitPlan->profitabilityIndex()].isEmpty())
                        {
                            sortedHash[MarketStatus::Rising][priority].remove(profitPlan->profitabilityIndex());
                            if(sortedHash[MarketStatus::Rising][priority].isEmpty())
                                sortedHash[MarketStatus::Rising].remove(priority);
                        }
                        sortedHash[MarketStatus::Rising][newLowestPriority][profitPlan->profitabilityIndex()].insert(baseCurrency);
                    };
                    // these ifs are here to remove cases that we know would never happen, to improve performance
                    if(profitPlan->investOpportunityOpen())
                        updateSortedHash(investableMarketsCategorizedAndSorted);
                    updateSortedHash(investedMarketsCategorizedAndSorted);
                }
            }
        }
    }
}

void SpotMarketManager::removePriority(StrategyType::StrategyTypeEnum strategy)
{
    if(!strategyPriorities.contains(strategy))
        return;
    quint32 oldLowestPriority = strategyPrioritiesReverse.lastKey()+1;
    quint32 oldPriority = strategyPriorities[strategy];
    strategyPriorities.remove(strategy);
    strategyPrioritiesReverse[oldPriority].remove(strategy);
    if(strategyPrioritiesReverse[oldPriority].isEmpty())
        strategyPrioritiesReverse.remove(oldPriority);

    auto newLowestPriority = strategyPrioritiesReverse.isEmpty() ? 1 : strategyPrioritiesReverse.lastKey()+1;
    QHash<Currency, QMap<quint32, QHash<StrategyType::StrategyTypeEnum, QSharedPointer<ProfitPlan> > > > plansToRelocate;
    for(auto i = allProfitPlans.cbegin(), end = allProfitPlans.cend(); i != end; ++i)
    {
        const auto &baseCurrency = i.key();
        const auto &sortedMap = i.value();
        for(auto j = sortedMap.cbegin(), jEnd = sortedMap.cend(); j != jEnd; ++j)
        {
            const auto &priority = j.key();
            if(priority != oldPriority)
                continue;
            const auto &strategyHash = j.value();
            for(auto k = strategyHash.cbegin(), kEnd = strategyHash.cend(); k != kEnd; ++k)
            {
                const auto &strategyType = k.key();
                if(strategyType != strategy)
                    continue;
                const auto &profitPlan = k.value();
                plansToRelocate[baseCurrency][priority].insert(strategyType, profitPlan);
            }
        }
    }
    for(auto i = plansToRelocate.cbegin(), end = plansToRelocate.cend(); i != end; ++i)
    {
        const auto &baseCurrency = i.key();
        const auto &sortedMap = i.value();
        for(auto j = sortedMap.cbegin(), jEnd = sortedMap.cend(); j != jEnd; ++j)
        {
            const auto &priority = j.key();
            const auto &strategyHash = j.value();
            for(auto k = strategyHash.cbegin(), kEnd = strategyHash.cend(); k != kEnd; ++k)
            {
                const auto &strategyType = k.key();
                const auto &profitPlan = k.value();
                allProfitPlans[baseCurrency][priority].remove(strategyType);
                if(allProfitPlans[baseCurrency][priority].isEmpty())
                    allProfitPlans[baseCurrency].remove(priority);
                allProfitPlans[baseCurrency][newLowestPriority].insert(strategyType, profitPlan);
                auto updateSortedHash = [&](QHash<MarketStatus::MarketStatusEnum, QMap<quint32, QMap<ReliableDouble, QSet<Currency> > > > &sortedHash) {
                    if(!sortedHash[MarketStatus::Rising].contains(priority) || !sortedHash[MarketStatus::Rising][priority].contains(profitPlan->profitabilityIndex()) || !sortedHash[MarketStatus::Rising][priority][profitPlan->profitabilityIndex()].contains(baseCurrency))
                        return;
                    sortedHash[MarketStatus::Rising][priority][profitPlan->profitabilityIndex()].remove(baseCurrency);
                    if(sortedHash[MarketStatus::Rising][priority][profitPlan->profitabilityIndex()].isEmpty())
                    {
                        sortedHash[MarketStatus::Rising][priority].remove(profitPlan->profitabilityIndex());
                        if(sortedHash[MarketStatus::Rising][priority].isEmpty())
                            sortedHash[MarketStatus::Rising].remove(priority);
                    }
                    sortedHash[MarketStatus::Rising][newLowestPriority][profitPlan->profitabilityIndex()].insert(baseCurrency);
                };
                // these ifs are here to remove cases that we know would never happen, to improve performance
                if(profitPlan->investOpportunityOpen())
                    updateSortedHash(investableMarketsCategorizedAndSorted);
                updateSortedHash(investedMarketsCategorizedAndSorted);
            }
        }
    }

    if(oldLowestPriority != newLowestPriority)
    {
        // if lowestPriority is updated, move all pairs that are present but dont have a strategyPriority assigned to them to the lowest priority available after the last assigned one
        QHash<Currency, QMap<quint32, QHash<StrategyType::StrategyTypeEnum, QSharedPointer<ProfitPlan> > > > plansToRelocate;
        for(auto i = allProfitPlans.cbegin(), end = allProfitPlans.cend(); i != end; ++i)
        {
            const auto &baseCurrency = i.key();
            const auto &sortedMap = i.value();
            if(sortedMap.contains(oldLowestPriority))
            {
                for(auto j = sortedMap[oldLowestPriority].cbegin(), jEnd = sortedMap[oldLowestPriority].cend(); j != jEnd; ++j)
                {
                    const auto &strategyType = j.key();
                    if(strategyPriorities.contains(strategyType))
                        continue;
                    const auto &profitPlan = j.value();
                    plansToRelocate[baseCurrency][oldLowestPriority].insert(strategyType, profitPlan);
                }
            }
        }
        for(auto i = plansToRelocate.cbegin(), end = plansToRelocate.cend(); i != end; ++i)
        {
            const auto &baseCurrency = i.key();
            const auto &sortedMap = i.value();
            for(auto j = sortedMap.cbegin(), jEnd = sortedMap.cend(); j != jEnd; ++j)
            {
                const auto &priority = j.key();
                const auto &strategyHash = j.value();
                for(auto k = strategyHash.cbegin(), kEnd = strategyHash.cend(); k != kEnd; ++k)
                {
                    const auto &strategyType = k.key();
                    const auto &profitPlan = k.value();
                    allProfitPlans[baseCurrency][priority].remove(strategyType);
                    if(allProfitPlans[baseCurrency][priority].isEmpty())
                        allProfitPlans[baseCurrency].remove(priority);
                    allProfitPlans[baseCurrency][newLowestPriority].insert(strategyType, profitPlan);
                    auto updateSortedHash = [&](QHash<MarketStatus::MarketStatusEnum, QMap<quint32, QMap<ReliableDouble, QSet<Currency> > > > &sortedHash) {
                        if(!sortedHash[MarketStatus::Rising].contains(priority) || !sortedHash[MarketStatus::Rising][priority].contains(profitPlan->profitabilityIndex()) || !sortedHash[MarketStatus::Rising][priority][profitPlan->profitabilityIndex()].contains(baseCurrency))
                            return;
                        sortedHash[MarketStatus::Rising][priority][profitPlan->profitabilityIndex()].remove(baseCurrency);
                        if(sortedHash[MarketStatus::Rising][priority][profitPlan->profitabilityIndex()].isEmpty())
                        {
                            sortedHash[MarketStatus::Rising][priority].remove(profitPlan->profitabilityIndex());
                            if(sortedHash[MarketStatus::Rising][priority].isEmpty())
                                sortedHash[MarketStatus::Rising].remove(priority);
                        }
                        sortedHash[MarketStatus::Rising][newLowestPriority][profitPlan->profitabilityIndex()].insert(baseCurrency);
                    };
                    // these ifs are here to remove cases that we know would never happen, to improve performance
                    if(profitPlan->investOpportunityOpen())
                        updateSortedHash(investableMarketsCategorizedAndSorted);
                    updateSortedHash(investedMarketsCategorizedAndSorted);
                }
            }
        }
    }
}

void SpotMarketManager::forceEndLastActiveProfitPlan(StrategyType::StrategyTypeEnum strategyType, TradingPair pair)
{
    quint32 strategyPriority = getCurrentStrategyPriority(strategyType);
    const auto &profitPlan = allProfitPlans[pair.baseCurrency][strategyPriority][strategyType];
    handleProfitPlanFinished(pair.baseCurrency, strategyType, profitPlan);
}

quint32 SpotMarketManager::getCurrentStrategyPriority(StrategyType::StrategyTypeEnum strategy)
{
    if(strategyPriorities.contains(strategy))
        return strategyPriorities[strategy];
    else
        return strategyPrioritiesReverse.isEmpty() ? 1 : strategyPrioritiesReverse.lastKey()+1;
}

void SpotMarketManager::handleProfitPlanInvestOpportunityOpenChanged(const Currency &baseCurrency, StrategyType::StrategyTypeEnum strategyType, QWeakPointer<ProfitPlan> profitPlanWeakPtr, bool newInvestOpportunityOpen)
{
    auto profitPlanSptr = profitPlanWeakPtr.lock();
    if(!profitPlanSptr)
        return;
    const auto &profitPlanMarketStatus = profitPlanSptr->marketStatus();
    quint32 strategyPriority = getCurrentStrategyPriority(strategyType);
    if(newInvestOpportunityOpen)
        investableMarketsCategorizedAndSorted[profitPlanMarketStatus][strategyPriority][profitPlanSptr->profitabilityIndex()].insert(baseCurrency);
    else
    {
        investableMarketsCategorizedAndSorted[profitPlanMarketStatus][strategyPriority][profitPlanSptr->profitabilityIndex()].remove(baseCurrency);
        if(investableMarketsCategorizedAndSorted[profitPlanMarketStatus][strategyPriority][profitPlanSptr->profitabilityIndex()].isEmpty())
        {
            investableMarketsCategorizedAndSorted[profitPlanMarketStatus][strategyPriority].remove(profitPlanSptr->profitabilityIndex());
            if(investableMarketsCategorizedAndSorted[profitPlanMarketStatus][strategyPriority].isEmpty())
                investableMarketsCategorizedAndSorted[profitPlanMarketStatus].remove(strategyPriority);
        }
    }
}

void SpotMarketManager::handleProfitPlanProfitabilityIndexChanged(const Currency &baseCurrency, StrategyType::StrategyTypeEnum strategyType, QWeakPointer<ProfitPlan> profitPlanWeakPtr, ReliableDouble oldProfitabilityIndex, ReliableDouble newProfitabilityIndex)
{
    auto profitPlanSptr = profitPlanWeakPtr.lock();
    if(!profitPlanSptr)
        return;
    const auto &profitPlanMarketStatus = profitPlanSptr->marketStatus();
    quint32 strategyPriority = getCurrentStrategyPriority(strategyType);
    auto applyNewProfitabilityIndex = [&](QHash<MarketStatus::MarketStatusEnum, QMap<quint32, QMap<ReliableDouble, QSet<Currency> > > > &targetHash) {
        if(!targetHash[profitPlanMarketStatus].contains(strategyPriority) || !targetHash[profitPlanMarketStatus][strategyPriority].contains(oldProfitabilityIndex) || !targetHash[profitPlanMarketStatus][strategyPriority][oldProfitabilityIndex].contains(baseCurrency))
            return;
        targetHash[profitPlanMarketStatus][strategyPriority][oldProfitabilityIndex].remove(baseCurrency);
        if(targetHash[profitPlanMarketStatus][strategyPriority][oldProfitabilityIndex].isEmpty())
            targetHash[profitPlanMarketStatus][strategyPriority].remove(oldProfitabilityIndex);
        targetHash[profitPlanMarketStatus][strategyPriority][newProfitabilityIndex].insert(baseCurrency);
    };
    applyNewProfitabilityIndex(investedMarketsCategorizedAndSorted);
    applyNewProfitabilityIndex(investableMarketsCategorizedAndSorted);
}

void SpotMarketManager::handleProfitPlanFinished(const Currency &baseCurrency, StrategyType::StrategyTypeEnum strategyType, QWeakPointer<ProfitPlan> profitPlanWeakPtr)
{
    auto profitPlanSptr = profitPlanWeakPtr.lock();
    if(!profitPlanSptr)
        return;
    const auto &profitPlanMarketStatus = profitPlanSptr->marketStatus();
    quint32 strategyPriority = getCurrentStrategyPriority(strategyType);
    auto removeFromHash = [&](QHash<MarketStatus::MarketStatusEnum, QMap<quint32, QMap<ReliableDouble, QSet<Currency> > > > &sortedHash) -> bool {
        if(!sortedHash[profitPlanMarketStatus].contains(strategyPriority) || !sortedHash[profitPlanMarketStatus][strategyPriority].contains(profitPlanSptr->profitabilityIndex()) || !sortedHash[profitPlanMarketStatus][strategyPriority][profitPlanSptr->profitabilityIndex()].contains(baseCurrency))
            return false;
        sortedHash[profitPlanMarketStatus][strategyPriority][profitPlanSptr->profitabilityIndex()].remove(baseCurrency);
        if(sortedHash[profitPlanMarketStatus][strategyPriority][profitPlanSptr->profitabilityIndex()].isEmpty())
        {
            sortedHash[profitPlanMarketStatus][strategyPriority].remove(profitPlanSptr->profitabilityIndex());
            if(sortedHash[profitPlanMarketStatus][strategyPriority].isEmpty())
                sortedHash[profitPlanMarketStatus].remove(strategyPriority);
        }
        return true;
    };
    if(removeFromHash(investedMarketsCategorizedAndSorted))
        investedOrphanCurrencies[baseCurrency.type].insert(baseCurrency);
    removeFromHash(investableMarketsCategorizedAndSorted);
    for(const auto &connectionHandle : std::as_const(activeProfitPlans[baseCurrency].connectionHandles))
        QObject::disconnect(connectionHandle);
    activeProfitPlans.remove(baseCurrency);
    // switch to the next highest priority profit plan (only if user has enabled the corresponding option)
    if(switchToNextAvailableStrategyUponFinish)
    {
        const auto &nextAvailableProfitPlansSortedByPriority = allProfitPlans[baseCurrency];
        for(auto i = nextAvailableProfitPlansSortedByPriority.cbegin(), end = nextAvailableProfitPlansSortedByPriority.cend(); i != end; ++i)
        {
            const auto &priority = i.key();
            const auto &strategiesHash = i.value();
            for(auto j = strategiesHash.cbegin(), jend = strategiesHash.cend(); j != jend; ++j)
            {
                const auto &strategyType = j.key();
                const auto &profitPlan = j.value();
                checkAndFillActivePlan(baseCurrency, strategyType, profitPlan);
                return;
            }
        }
    }
}

void SpotMarketManager::handlePullOutSignal(Currency baseCurrency, double availableAssetBalanceRateToSell)
{
    double availableBase = availableAssetBalanceRateToSell * m_balanceManager.availableQuantity(baseCurrency);
    for(auto i = investableMarketsCategorizedAndSorted[MarketStatus::Rising].cbegin(), iend = investableMarketsCategorizedAndSorted[MarketStatus::Rising].cend(); i != iend; ++i)
    {
        const auto &priority = i.key();
        const auto &currencySetsSortedByProfit = i.value();
        auto j = currencySetsSortedByProfit.cend(), jBegin = currencySetsSortedByProfit.cbegin();
        if(j != jBegin)
        {
            do {
                --j;
                const auto &profitabilityIndex = j.key();
                const auto &currencies = j.value();
                if(!attemptInvestment(currencies, baseCurrency, availableBase))
                    return;
            } while (j != jBegin);
        }
    }
    if(!qFuzzyCompare(availableBase, 0))
        emit createMarketSellOrder(TradingPair {baseCurrency, m_referenceCurrency}, availableAssetBalanceRateToSell * availableBase);
}

void SpotMarketManager::connectSignalsAndReturnHandles(const Currency &baseCurrency, StrategyType::StrategyTypeEnum strategyType, QSharedPointer<ProfitPlan> profitPlan, QList<QMetaObject::Connection> &connectionHandles)
{
    connectionHandles.clear();
    QWeakPointer<ProfitPlan> profitPlanWeakPtr {profitPlan};

    connectionHandles.append(QObject::connect(profitPlan.get(), &ProfitPlan::investOpportunityOpenChanged, this, [=, this](bool newInvestOpportunityOpen) {
        handleProfitPlanInvestOpportunityOpenChanged(baseCurrency, strategyType, profitPlanWeakPtr, newInvestOpportunityOpen);
    }));
    connectionHandles.append(QObject::connect(profitPlan.get(), &ProfitPlan::profitabilityIndexChanged, this, [=, this](ReliableDouble oldProfitabilityIndex, ReliableDouble newProfitabilityIndex) {
        handleProfitPlanProfitabilityIndexChanged(baseCurrency, strategyType, profitPlanWeakPtr, oldProfitabilityIndex, newProfitabilityIndex);
    }));
    connectionHandles.append(QObject::connect(profitPlan.get(), &ProfitPlan::planFinished, this, [=, this]() {
        handleProfitPlanFinished(baseCurrency, strategyType, profitPlanWeakPtr);
    }));
    connectionHandles.append(QObject::connect(profitPlan.get(), &ProfitPlan::investSignal, this, [=, this](double investableBalanceRateToUse) {
        auto profitPlanSptr = profitPlanWeakPtr.lock();
        if(!profitPlanSptr)
            return;
        // take out money from lower priority pairs upon buy command (only if investOpportunityOpen is true)
        attemptGlobalInvestment(strategyType, profitPlanSptr->investOpportunityOpen(), baseCurrency, investableBalanceRateToUse);
    }));
    connectionHandles.append(QObject::connect(profitPlan.get(), &ProfitPlan::pullOutSignal, this, [=, this](double availableAssetBalanceRateToSell) {
        handlePullOutSignal(baseCurrency, availableAssetBalanceRateToSell);
    }));
}

void SpotMarketManager::checkAndFillActivePlan(const Currency &baseCurrency, const StrategyType::StrategyTypeEnum &strategyType, const QSharedPointer<ProfitPlan> &profitPlan)
{
    const auto &profitPlanMarketStatus = profitPlan->marketStatus();
    quint32 newStrategyPriority = getCurrentStrategyPriority(strategyType);

    if(activeProfitPlans.contains(baseCurrency))
    {
        const auto &oldStrategy = activeProfitPlans[baseCurrency].strategy;
        if(oldStrategy == strategyType)
            return;
        const auto &oldStrategyPriority = getCurrentStrategyPriority(oldStrategy);
        if(newStrategyPriority > oldStrategyPriority)
        {
            // update invested and investable variables
            const auto &oldProfitPlan = allProfitPlans[baseCurrency][oldStrategyPriority][oldStrategy];
            auto updateSortedHash = [&](QHash<MarketStatus::MarketStatusEnum, QMap<quint32, QMap<ReliableDouble, QSet<Currency> > > > &targetHash) {
                if(!targetHash[MarketStatus::Rising].contains(oldStrategyPriority) || !targetHash[MarketStatus::Rising][oldStrategyPriority].contains(oldProfitPlan->profitabilityIndex()) || !targetHash[MarketStatus::Rising][oldStrategyPriority][oldProfitPlan->profitabilityIndex()].contains(baseCurrency))
                    return;
                targetHash[MarketStatus::Rising][oldStrategyPriority][oldProfitPlan->profitabilityIndex()].remove(baseCurrency);
                if(targetHash[MarketStatus::Rising][oldStrategyPriority][oldProfitPlan->profitabilityIndex()].isEmpty())
                {
                    targetHash[MarketStatus::Rising][oldStrategyPriority].remove(oldProfitPlan->profitabilityIndex());
                    if(targetHash[MarketStatus::Rising][oldStrategyPriority].isEmpty())
                        targetHash[MarketStatus::Rising].remove(oldStrategyPriority);
                }
                targetHash[MarketStatus::Rising][newStrategyPriority][profitPlan->profitabilityIndex()].insert(baseCurrency);
            };
            updateSortedHash(investableMarketsCategorizedAndSorted);
            updateSortedHash(investedMarketsCategorizedAndSorted);
            // disconnect signals connected to lambdas and connect new ones
            auto &connectionHandles = activeProfitPlans[baseCurrency].connectionHandles;
            for(const auto &connectionHandle : std::as_const(connectionHandles))
            {
                QObject::disconnect(connectionHandle);
            }
            connectSignalsAndReturnHandles(baseCurrency, strategyType, profitPlan, connectionHandles);
            activeProfitPlans[baseCurrency].strategy = strategyType;
        }
    }
    else
    {
        if(investedOrphanCurrencies[baseCurrency.type].contains(baseCurrency))
        {
            investedOrphanCurrencies[baseCurrency.type].remove(baseCurrency);
            investedMarketsCategorizedAndSorted[profitPlanMarketStatus][newStrategyPriority][profitPlan->profitabilityIndex()].insert(baseCurrency);
        }
        if(profitPlan->investOpportunityOpen())
            investableMarketsCategorizedAndSorted[profitPlanMarketStatus][newStrategyPriority][profitPlan->profitabilityIndex()].insert(baseCurrency);
        auto &connectionHandles = activeProfitPlans[baseCurrency].connectionHandles;
        connectSignalsAndReturnHandles(baseCurrency, strategyType, profitPlan, connectionHandles);
        activeProfitPlans[baseCurrency].strategy = strategyType;
    }
}

void SpotMarketManager::onMarketPairProfitPlanSet(StrategyType::StrategyTypeEnum strategyType, TradingPair pair, QSharedPointer<ProfitPlan> profitPlan)
{
    if(profitPlan->marketStatus() != MarketStatus::Rising)
        return;
    // only use stablecoin evaluations for sorting
    if(pair.quoteCurrency.type != CoinType::StableCoin)
        return;

    const auto &baseCurrency = pair.baseCurrency;
    const auto &profitPlanMarketStatus = profitPlan->marketStatus();
    quint32 newStrategyPriority = getCurrentStrategyPriority(strategyType);

    bool alreadyExists {false};
    if(allProfitPlans[baseCurrency][newStrategyPriority].contains(strategyType))
    {
        alreadyExists = true;
        // disconnect signals connected to lambdas and connect new ones
        auto &connectionHandles = activeProfitPlans[baseCurrency].connectionHandles;
        for(const auto &connectionHandle : std::as_const(connectionHandles))
        {
            QObject::disconnect(connectionHandle);
        }
        const auto &oldFinishHandle = activeProfitPlans[baseCurrency].finishHandle;
        QObject::disconnect(oldFinishHandle);
        handleProfitPlanInvestOpportunityOpenChanged(baseCurrency, strategyType, profitPlan, profitPlan->investOpportunityOpen());
        const auto &oldProfitPlan = allProfitPlans[baseCurrency][newStrategyPriority][strategyType];
        handleProfitPlanProfitabilityIndexChanged(baseCurrency, strategyType, profitPlan, oldProfitPlan->profitabilityIndex(), profitPlan->profitabilityIndex());
    }
    allProfitPlans[baseCurrency][newStrategyPriority][strategyType] = profitPlan;
    if(alreadyExists)
    {
        auto &connectionHandles = activeProfitPlans[baseCurrency].connectionHandles;
        connectSignalsAndReturnHandles(baseCurrency, strategyType, profitPlan, connectionHandles);
    }
    else
    {
        checkAndFillActivePlan(baseCurrency, strategyType, profitPlan);
    }
    activeProfitPlans[baseCurrency].finishHandle = QObject::connect(profitPlan.get(), &ProfitPlan::planFinished, this, [=, this]() {
        // QTimer::singleShot(0, this, [=, this]() {
        // });
        quint32 strategyPriority = getCurrentStrategyPriority(strategyType);
        allProfitPlans[baseCurrency][strategyPriority].remove(strategyType);
        if(allProfitPlans[baseCurrency][strategyPriority].isEmpty())
            allProfitPlans[baseCurrency].remove(strategyPriority);
    });
}

void SpotMarketManager::onStrategySubscriptionStatusChanged(StrategyType::StrategyTypeEnum strategyType, TradingPair pair, bool subscribed)
{
    if(pair.quoteCurrency.type != CoinType::StableCoin)
        return;
    if(subscribed)
    {
        subscribedStrategiesPerBaseCurrency[pair.baseCurrency].insert(strategyType);
        if(!initializedBaseCurrencies[strategyType].contains(pair.baseCurrency))
            return;
        const auto &availableBalance = m_balanceManager.availableQuantity(pair.baseCurrency);
        if(!qFuzzyCompare(availableBalance, 0))
            onBalanceAvailableChanged(pair.baseCurrency, availableBalance);
    }
    else
    {
        subscribedStrategiesPerBaseCurrency[pair.baseCurrency].remove(strategyType);
        initializedBaseCurrencies[strategyType].remove(pair.baseCurrency);
    }
}

void SpotMarketManager::onStrategyInitializationStatusChanged(StrategyType::StrategyTypeEnum strategyType, TradingPair pair, bool strategyInitialized)
{
    if(pair.quoteCurrency.type != CoinType::StableCoin)
        return;
    if(strategyInitialized)
    {
        initializedBaseCurrencies[strategyType].insert(pair.baseCurrency);
        const auto &availableBalance = m_balanceManager.availableQuantity(pair.baseCurrency);
        if(!qFuzzyCompare(availableBalance, 0))
            onBalanceAvailableChanged(pair.baseCurrency, availableBalance);
    }
    else
    {
        initializedBaseCurrencies[strategyType].remove(pair.baseCurrency);
    }
}

void SpotMarketManager::onBalanceAvailableChanged(Currency changedCurrency, double newQuantity)
{
    if(changedCurrency.type == CoinType::StableCoin)
    {
        if(ignoreMinisculeAssetBalances)
        {
            if(changedCurrency == m_referenceCurrency)
            {
                if(newQuantity < minisculeAssetBalanceValueThreshold)
                    return;
            }
            else
            {
                if(!m_priceTracker->hasPrice(TradingPair {changedCurrency, m_referenceCurrency}))
                {
                    recordLog(Logger::Yellow, Logger::Informational, QStringLiteral("Ignored new quantity of %1 for currency %2 because ignoreMinisculeAssetBalances is enabled and this currency does not have a reference coin price").arg(newQuantity).arg(changedCurrency.nameString));
                    return;
                }
                double price = m_priceTracker->price(TradingPair {changedCurrency, m_referenceCurrency});
                double value = price * newQuantity;
                if(value < minisculeAssetBalanceValueThreshold)
                    return;
            }
        }
        // invest it starting from highest priority and highest profitabilityIndex, as much as the limit for each base currency and its active profitPlan's currentTotalInvestment rate allows
        for(auto i = investableMarketsCategorizedAndSorted[MarketStatus::Rising].cbegin(), end = investableMarketsCategorizedAndSorted[MarketStatus::Rising].cend(); i != end; ++i)
        {
            const auto &priority = i.key();
            const auto &currencySetsSortedByProfit = i.value();
            auto j = currencySetsSortedByProfit.cend(), jBegin = currencySetsSortedByProfit.cbegin();
            if(j != jBegin)
            {
                do {
                    --j;
                    const auto &profitabilityIndex = j.key();
                    const auto &currencies = j.value();
                    if(!attemptInvestment(currencies, changedCurrency, newQuantity))
                        return;
                } while (j != jBegin);
            }
        }
    }
    else
    {
        // update invested hash
        // also update orphan currencies set
        TradingPair refPair {changedCurrency, m_referenceCurrency};
        if(!m_priceTracker->hasPrice(refPair))
            return;
        double currencyPrice = m_priceTracker->price(refPair);
        double currencyReferenceValue = currencyPrice * newQuantity;

        auto insertIntoHashes = [&]() {
            if(activeProfitPlans.contains(changedCurrency))
            {
                const auto &activeStrategy = activeProfitPlans[changedCurrency].strategy;
                quint32 priority = getCurrentStrategyPriority(activeStrategy);
                auto activeProfitPlanSptr = allProfitPlans[changedCurrency][priority][activeStrategy];
                auto profitabilityIndex = activeProfitPlanSptr->profitabilityIndex();
                auto &targetSet = investedMarketsCategorizedAndSorted[MarketStatus::Rising][priority][profitabilityIndex];
                if(qFuzzyCompare(newQuantity, 0))
                {
                    targetSet.remove(changedCurrency);
                }
                else
                {
                    if(!targetSet.contains(changedCurrency))
                    {
                        targetSet.insert(changedCurrency);
                        investedOrphanCurrencies[changedCurrency.type].remove(changedCurrency);
                    }
                }
            }
            else
            {
                auto &targetSet = investedOrphanCurrencies[changedCurrency.type];
                if(qFuzzyCompare(newQuantity, 0))
                {
                    targetSet.remove(changedCurrency);
                }
                else
                {
                    if(!targetSet.contains(changedCurrency))
                        targetSet.insert(changedCurrency);
                }
            }
        };

        if(currencyReferenceValue < minisculeAssetBalanceValueThreshold)
        {
            if(ignoreMinisculeAssetBalances)
            {
                // remove from hashes
                if(activeProfitPlans.contains(changedCurrency))
                {
                    const auto &activeStrategy = activeProfitPlans[changedCurrency].strategy;
                    quint32 priority = getCurrentStrategyPriority(activeStrategy);
                    auto activeProfitPlanSptr = allProfitPlans[changedCurrency][priority][activeStrategy];
                    auto profitabilityIndex = activeProfitPlanSptr->profitabilityIndex();
                    investedMarketsCategorizedAndSorted[MarketStatus::Rising][priority][profitabilityIndex].remove(changedCurrency);
                    if(investedMarketsCategorizedAndSorted[MarketStatus::Rising][priority][profitabilityIndex].isEmpty())
                    {
                        investedMarketsCategorizedAndSorted[MarketStatus::Rising][priority].remove(profitabilityIndex);
                        if(investedMarketsCategorizedAndSorted[MarketStatus::Rising][priority].isEmpty())
                            investedMarketsCategorizedAndSorted[MarketStatus::Rising].remove(priority);
                    }
                }
                else
                {
                    investedOrphanCurrencies[changedCurrency.type].remove(changedCurrency);
                }
            }
            else
            {
                insertIntoHashes();
            }
        }
        else
        {
            insertIntoHashes();
        }
        // for when order request misses due to disconnection (first case), or at program startup (second case). correct transactions will be filtered with the currencyReferenceValue > minisculeAssetBalanceValueThreshold condition
        if(currencyReferenceValue > minisculeAssetBalanceValueThreshold)
        {
            // TODO: if active profit plan exists, compare current newQuantity to allowed investable, and if difference is more than 10%, invest/sell it
            // NOTE: this case abandoned because of high computation requirement for now (because we also need to do this for stablecoin reference currency and upon any change in it, check all base currencies for eligibility). besides, we only placed this to not lose money upon holding stablecoins, so some missed orders are acceptable for now
            if(activeProfitPlans.contains(changedCurrency))
            {
                const auto &activeStrategy = activeProfitPlans[changedCurrency].strategy;
                auto currentActiveStrategyPriority = getCurrentStrategyPriority(activeStrategy);
                const auto &activeProfitPlan = allProfitPlans[changedCurrency][currentActiveStrategyPriority][activeStrategy];
                double currentTotalInvestedRateByProfitPlan = activeProfitPlan->currentTotalInvestmentRate();
                // m_balanceManager.isInvestLimited()
            }
            // if active profit plan does not exist, only sell it if this strategy and pair is initialized, and this quantity's value is more than minisculeAssetBalanceValueThreshold
            else
            {
                bool allSubscribedStrategiesInitialized {true};
                // TODO: place database for loading each strategy runtime variables so that this works correctly. for now just have a strategy open on each pair to avoid sell
                if(subscribedStrategiesPerBaseCurrency.contains(changedCurrency))
                {
                    const auto &subscribedStrategies = subscribedStrategiesPerBaseCurrency[changedCurrency];
                    for(const auto &subscribedStrategy : std::as_const(subscribedStrategies))
                    {
                        if(!initializedBaseCurrencies.contains(subscribedStrategy) || !initializedBaseCurrencies[subscribedStrategy].contains(changedCurrency))
                        {
                            allSubscribedStrategiesInitialized = false;
                            break;
                        }
                    }
                }
                if(allSubscribedStrategiesInitialized)
                {
                    handlePullOutSignal(changedCurrency, 1);
                }
            }
        }
    }
}

void SpotMarketManager::onPriceAdded(const TradingPair &pair)
{
    double availableBaseQuantity = m_balanceManager.availableQuantity(pair.baseCurrency);
    onBalanceAvailableChanged(pair.baseCurrency, availableBaseQuantity);
    double availableQuoteQuantity = m_balanceManager.availableQuantity(pair.quoteCurrency);
    onBalanceAvailableChanged(pair.quoteCurrency, availableQuoteQuantity);
}

bool SpotMarketManager::attemptInvestment(const QSet<Currency> &baseCurrencies, const Currency &quoteCurrency, double &quoteQuantity)
{
    auto invest = [&](const Currency &baseCurrency, double amount) -> bool {
        if(m_priceTracker->hasPrice(TradingPair {baseCurrency, quoteCurrency}))
            emit createMarketBuyOrder(TradingPair {baseCurrency, quoteCurrency}, amount);
        else if(m_priceTracker->hasPrice(TradingPair {quoteCurrency, m_referenceCurrency}))
            emit createMarketSellOrder(TradingPair {quoteCurrency, m_referenceCurrency}, amount);
        else
            return false;
        return true;
    };
    for(const auto &baseCurrency : std::as_const(baseCurrencies))
    {
        if(!activeProfitPlans.contains(baseCurrency))
        {
            recordLog(Logger::Yellow, Logger::ProgrammerDebug, QStringLiteral("Bug: activeProfitPlan doesn't contain base currency %1 upon calling attemptInvestment").arg(baseCurrency.nameString));
            continue;
        }
        auto activeStrategy = activeProfitPlans[baseCurrency].strategy;
        auto currentActiveStrategyPriority = getCurrentStrategyPriority(activeStrategy);
        const auto &activeProfitPlan = allProfitPlans[baseCurrency][currentActiveStrategyPriority][activeStrategy];
        double currentTotalInvestedRateByProfitPlan = activeProfitPlan->currentTotalInvestmentRate();
        if(m_balanceManager.isInvestLimited(baseCurrency))
        {
            double investLimit = m_balanceManager.investLimit(quoteCurrency, baseCurrency);
            TradingPair refPair {baseCurrency, quoteCurrency};
            if(!m_priceTracker->hasPrice(refPair))
                continue;
            double investedAmount = m_balanceManager.investedQuantity(baseCurrency) * m_priceTracker->price(refPair);
            if(investedAmount > microBalanceRegulatorCoefficient * investLimit)
                continue;
            double permittableQuoteInvest = investLimit - investedAmount;
            permittableQuoteInvest *= currentTotalInvestedRateByProfitPlan;
            if(permittableQuoteInvest <= 0)
                return true;
            if(quoteQuantity > permittableQuoteInvest)
            {
                if(!invest(baseCurrency, permittableQuoteInvest))
                    return false;
                quoteQuantity -= permittableQuoteInvest;
            }
            else
            {
                invest(baseCurrency, quoteQuantity);
                quoteQuantity = 0;
                return false;
            }
        }
        else
        {
            double permittableQuoteInvest = quoteQuantity;
            permittableQuoteInvest *= currentTotalInvestedRateByProfitPlan;
            if(quoteQuantity > permittableQuoteInvest)
            {
                if(!invest(baseCurrency, permittableQuoteInvest))
                    return false;
                quoteQuantity -= permittableQuoteInvest;
            }
            else
            {
                invest(baseCurrency, quoteQuantity);
                quoteQuantity = 0;
                return false;
            }
        }
    }
    return true;
}

void SpotMarketManager::attemptGlobalInvestment(StrategyType::StrategyTypeEnum strategyType, bool investOpportunityOpen, Currency baseCurrency, double rateToUse)
{
    // unnecessary alias. i got overwhelmed while writing this. you can delete this or use this alias instead of ref member variable everywhere in this function
    const Currency &quoteCurrency = m_referenceCurrency;
    double quoteQuantity = m_balanceManager.availableQuantity(m_referenceCurrency);

    auto invest = [&](const Currency &baseCurrency, double amount) {
        TradingPair pair {baseCurrency, quoteCurrency};
        if(m_priceTracker->hasPrice(pair))
            emit createMarketBuyOrder(pair, amount);
    };

    if(investOpportunityOpen)
    {
        auto swapInvestment = [&](const Currency &currencyToInvestInto, const Currency &currencyToPullOutFrom, double quantityOfOldCurrencyToPullOutFrom) -> double {
            if(m_priceTracker->hasPrice(TradingPair {currencyToInvestInto, currencyToPullOutFrom}))
                emit createMarketBuyOrder(TradingPair {currencyToInvestInto, currencyToPullOutFrom}, quantityOfOldCurrencyToPullOutFrom);
            else if(m_priceTracker->hasPrice(TradingPair {currencyToPullOutFrom, m_referenceCurrency}))
                emit createMarketSellOrder(TradingPair {currencyToPullOutFrom, m_referenceCurrency}, quantityOfOldCurrencyToPullOutFrom);
            else
            {
                // TODO: print warning, that we could not pull out from this pair because no conversion was possible
                return 0;
            }
            // assuming the currencyToPullOutFrom is not reference currency, which would not happen with our implementation because all base currencies that we pull out from are none stablecoins
            TradingPair pullOutRefPair {currencyToPullOutFrom, m_referenceCurrency};
            if(m_priceTracker->hasPrice(pullOutRefPair))
                return m_priceTracker->price(pullOutRefPair) * quantityOfOldCurrencyToPullOutFrom;
            else
            {
                // since we cannot calculate the value of this investment, we pull out nonetheless in order to better follow the purpose of the user at this time
                return 0;
            }
        };
        quint32 thisStrategyPriority = getCurrentStrategyPriority(strategyType);
        auto InvestWithSwap = [&](double permittableRefInvest) {
            if(permittableRefInvest <= 0)
                return;
            double newlyInvestedAmount {0};
            if(quoteQuantity >= permittableRefInvest)
            {
                invest(baseCurrency, permittableRefInvest);
                return;
            }
            else
            {
                invest(baseCurrency, quoteQuantity);
                newlyInvestedAmount += quoteQuantity;
            }
            // start with orphan currencies
            auto doSwapInvest = [&](const Currency &currency) -> bool {
                double currentInvestableRefValue = permittableRefInvest - newlyInvestedAmount;
                double thisCurrencyQuantityAvailable = m_balanceManager.availableQuantity(currency);
                TradingPair refPair {currency, m_referenceCurrency};
                if(!m_priceTracker->hasPrice(refPair))
                    return true;
                double thisCurrencyRefValue = m_priceTracker->price(refPair) * thisCurrencyQuantityAvailable;
                if(thisCurrencyRefValue >= currentInvestableRefValue)
                {
                    swapInvestment(baseCurrency, currency, (currentInvestableRefValue/thisCurrencyRefValue)*thisCurrencyQuantityAvailable);
                    // returning false means we do not need to continue anymore
                    return false;
                }
                else
                {
                    swapInvestment(baseCurrency, currency, thisCurrencyQuantityAvailable);
                    newlyInvestedAmount += thisCurrencyRefValue;
                    return true;
                }
            };
            // first use shitcoins, then other coin types
            for(const auto &currency : std::as_const(investedOrphanCurrencies[CoinType::ShitCoin]))
            {
                if(!doSwapInvest(currency))
                    return;
            }
            for(auto i = investedOrphanCurrencies.cbegin(), end = investedOrphanCurrencies.cend(); i != end; ++i)
            {
                const auto &coinType = i.key();
                if(coinType == CoinType::ShitCoin)
                    continue;
                const auto &currencies = i.value();
                for(const auto &currency : std::as_const(currencies))
                {
                    if(!doSwapInvest(currency))
                        return;
                }
            }
            // loop over investeds and pull out as much as we need until newlyInvestedAmount reaches permittableRefInvest
            auto &targetMap = investedMarketsCategorizedAndSorted[MarketStatus::Rising];
            // iterate from lowest profitability to highest
            // only pull out from lower level strategies (which would mathematically have a higher number from current priority, for example 2 has lower priority than 1)
            auto i = targetMap.cend(), iBegin = targetMap.cbegin();
            if(i != iBegin)
            {
                do {
                    --i;
                    const auto &iterationPriority = i.key();
                    if(iterationPriority == thisStrategyPriority)
                        continue;
                    const auto &currenciesWithTheirProfitabilityIndexesMap = i.value();
                    for(auto j = currenciesWithTheirProfitabilityIndexesMap.cbegin(), jEnd = currenciesWithTheirProfitabilityIndexesMap.cend(); j != jEnd; ++j)
                    {
                        const auto &iterationProfitabilityIndex = j.key();
                        const auto &currencies = j.value();
                        for(const auto &currency : std::as_const(currencies))
                        {
                            if(!doSwapInvest(currency))
                                return;
                        }
                    }
                } while (i != iBegin);
            }
        };
        if(m_balanceManager.isInvestLimited(baseCurrency))
        {
            double investLimit = m_balanceManager.investLimit(quoteCurrency, baseCurrency);
            TradingPair refPair {baseCurrency, quoteCurrency};
            if(!m_priceTracker->hasPrice(refPair))
                return;
            double investedAmount = m_balanceManager.investedQuantity(baseCurrency) * m_priceTracker->price(refPair);

            double permittableRefInvest;
            if(qFuzzyCompare(rateToUse, 1))
                permittableRefInvest = investLimit - investedAmount;
            else
                permittableRefInvest = rateToUse * (investLimit - investedAmount);
            InvestWithSwap(permittableRefInvest);
        }
        else
        {
            double totalAvailableBalance {0};
            totalAvailableBalance += quoteQuantity;

            auto &targetMap = investedMarketsCategorizedAndSorted[MarketStatus::Rising];
            auto it = targetMap.constFind(thisStrategyPriority);
            auto itEnd = targetMap.cend();
            if(it != itEnd)
            {
                ++it;
                for(; it != itEnd; ++it)
                {
                    const auto &iterationPriority = it.key();
                    const auto &currenciesWithTheirProfitabilityIndexesMap = it.value();
                    for(auto j = currenciesWithTheirProfitabilityIndexesMap.cbegin(), jEnd = currenciesWithTheirProfitabilityIndexesMap.cend(); j != jEnd; ++j)
                    {
                        const auto &iterationProfitabilityIndex = j.key();
                        const auto &currencies = j.value();
                        for(const auto &currency : std::as_const(currencies))
                        {
                            double thisCurrencyQuantityAvailable = m_balanceManager.availableQuantity(currency);
                            TradingPair thisCurrencyPair {currency, m_referenceCurrency};
                            if(!m_priceTracker->hasPrice(thisCurrencyPair))
                                continue;
                            double thisCurrencyRefValue = m_priceTracker->price(thisCurrencyPair) * thisCurrencyQuantityAvailable;
                            totalAvailableBalance += thisCurrencyRefValue;
                        }
                    }
                }
            }

            double permittableRefInvest;
            if(qFuzzyCompare(rateToUse, 1))
                permittableRefInvest = totalAvailableBalance;
            else
                permittableRefInvest = rateToUse * totalAvailableBalance;
            InvestWithSwap(permittableRefInvest);
        }
    }
    else
    {
        if(m_balanceManager.isInvestLimited(baseCurrency))
        {
            double investLimit = m_balanceManager.investLimit(quoteCurrency, baseCurrency);
            TradingPair refPair {baseCurrency, quoteCurrency};
            if(!m_priceTracker->hasPrice(refPair))
                return;
            double investedAmount = m_balanceManager.investedQuantity(baseCurrency) * m_priceTracker->price(refPair);

            double permittableQuoteInvest;
            if(qFuzzyCompare(rateToUse, 1))
                permittableQuoteInvest = investLimit - investedAmount;
            else
                permittableQuoteInvest = rateToUse * (investLimit - investedAmount);
            if(permittableQuoteInvest <= 0)
                return;

            if(quoteQuantity > permittableQuoteInvest)
                invest(baseCurrency, permittableQuoteInvest);
            else
                invest(baseCurrency, quoteQuantity);
        }
        else
        {
            if(qFuzzyCompare(rateToUse, 1))
                invest(baseCurrency, quoteQuantity);
            else
                invest(baseCurrency, rateToUse * quoteQuantity);
        }
    }
}
