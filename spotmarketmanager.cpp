#include "spotmarketmanager.h"
#include <QTimer>

SpotMarketManager::SpotMarketManager(SpotBalanceManager &balanceManager, QObject *parent)
    : QObject{parent}
    , m_balanceManager(balanceManager)
{
    QObject::connect(&m_balanceManager, &SpotBalanceManager::balanceAvailableChanged, this, [&](Currency changedCurrency, double available) {
        QTimer::singleShot(4000, this, [=, this]() {
            onBalanceAvailableChanged(changedCurrency, available);
        });
    });
}

void SpotMarketManager::setPriceTracker(QSharedPointer<PriceTracker> priceTracker)
{
    m_priceTracker = priceTracker;
    QObject::connect(m_priceTracker.get(), &PriceTracker::newPriceAdded, this, &SpotMarketManager::onPriceAdded);
}

void SpotMarketManager::setPriority(StrategyType::StrategyTypeEnum strategy, quint32 priority)
{
    if(priority == 0)
        return;
    if(strategyPriorities.contains(strategy))
    {
        const auto &oldPriority = strategyPriorities[strategy];
        strategyPrioritiesReverse[priority].remove(strategy);
        if(strategyPrioritiesReverse[priority].isEmpty())
            strategyPrioritiesReverse.remove(priority);
    }
    strategyPriorities[strategy] = priority;
    strategyPrioritiesReverse[priority].insert(strategy);
    lowestPriority = strategyPrioritiesReverse.lastKey();
}

void SpotMarketManager::onMarketPairEvaluationSet(StrategyType::StrategyTypeEnum strategyType, TradingPair pair, QSharedPointer<ProfitPlan> profitPlan)
{
     // only use stable coin evaluations for sorting
     if(pair.quoteCurrency.type != CoinType::StableCoin)
         return;

     const auto &baseCurrency = pair.baseCurrency;
     const auto &profitPlanMarketStatus = profitPlan->marketStatus();
     quint32 newStrategyPriority;
     if(strategyPriorities.contains(strategyType))
         newStrategyPriority = strategyPriorities[strategyType];
     else
         newStrategyPriority = lowestPriority;

     // FIXME: method to connect target profitplan to its signals and return the handles

     if(activeProfitPlans.contains(baseCurrency))
     {
         const auto &oldStrategy = activeProfitPlans[baseCurrency];
         if(oldStrategy == strategyType)
            return;
         const auto &oldStrategyPriority = strategyPriorities[oldStrategy];
         if(newStrategyPriority > oldStrategyPriority)
         {
            // TODO: also disconnect signals connected to lambdas and connect new ones
            // TODO: abrupt switch from old strategy to new one for current pair
         }
     }
     else
     {
         if(profitPlan->investOpportunityOpen())
            investableMarketsCategorizedAndSorted[profitPlanMarketStatus][newStrategyPriority][profitPlan->profitabilityIndex()].insert(baseCurrency);
         auto &connectedProfitPlanObj = allProfitPlans[baseCurrency][strategyType];
         connectedProfitPlanObj.connectionHandles.append(QObject::connect(profitPlan.get(), &ProfitPlan::investOpportunityOpenChanged, this, [=, this](bool newInvestOpportunityOpen) {
             if(newInvestOpportunityOpen)
                 investableMarketsCategorizedAndSorted[profitPlanMarketStatus][newStrategyPriority][profitPlan->profitabilityIndex()].insert(baseCurrency);
             else
                 investableMarketsCategorizedAndSorted[profitPlanMarketStatus][newStrategyPriority][profitPlan->profitabilityIndex()].remove(baseCurrency);
         }));
         connectedProfitPlanObj.connectionHandles.append(QObject::connect(profitPlan.get(), &ProfitPlan::profitabilityIndexChanged
     }
     allProfitPlans[baseCurrency][strategyType].profitPlan = profitPlan;


    // if(profitPlans.contains(pair.baseCurrency))
    // {
    //     const auto &oldEvaluation = profitPlans[pair.baseCurrency];
    //     auto removeFromHash = [&](QMap<quint32, QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QSet<Currency> > > > &targetHash) {
    //         targetHash[oldEvaluation.priority][oldEvaluation.marketStatus][oldEvaluation.profitabilityIndex].remove(pair.baseCurrency);
    //         if(targetHash[oldEvaluation.priority][oldEvaluation.marketStatus][oldEvaluation.profitabilityIndex].isEmpty())
    //             targetHash[oldEvaluation.priority][oldEvaluation.marketStatus].remove(oldEvaluation.profitabilityIndex);
    //     };
    //     if(oldEvaluation.investOpportunityOpen)
    //         removeFromHash(investableMarketsCategorizedAndSorted);
    //     else
    //         removeFromHash(notInvestableMarketsCategorizedAndSorted);
    // }
    // profitPlans[pair.baseCurrency] = newEvaluation;
    // auto insertInHash = [&](QMap<quint32, QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QSet<Currency> > > > &targetHash) {
    //     targetHash[newEvaluation.priority][newEvaluation.marketStatus][newEvaluation.profitabilityIndex].insert(pair.baseCurrency);
    // };
    // if(newEvaluation.investOpportunityOpen)
    //     insertInHash(investableMarketsCategorizedAndSorted);
    // else
    //     insertInHash(notInvestableMarketsCategorizedAndSorted);
    // double availableBaseQuantity = m_balanceManager.availableQuantity(pair.baseCurrency);
    // onBalanceAvailableChanged(pair.baseCurrency, availableBaseQuantity);
    // if(newEvaluation.marketStatus == MarketStatus::Rising && newEvaluation.investOpportunityOpen)
    // {
    //     double availableReferenceQuantity = m_balanceManager.availableQuantity(m_referenceCurrency);
    //     onBalanceAvailableChanged(m_referenceCurrency, availableReferenceQuantity);
    // }
}

void SpotMarketManager::onBalanceAvailableChanged(Currency changedCurrency, double newQuantity)
{
    // if(qFuzzyCompare(newQuantity, 0) || newQuantity < 0)
    //     return;
    // if(changedCurrency.type == CoinType::StableCoin)
    // {
    //     for(auto i = investableMarketsCategorizedAndSorted.cbegin(), end = investableMarketsCategorizedAndSorted.cend(); i != end; ++i)
    //     {
    //         const auto &priority = i.key();
    //         const auto &marketsMap = i.value();
    //         auto j = marketsMap[MarketStatus::Rising].cend(), jBegin = marketsMap[MarketStatus::Rising].cbegin();
    //         if(j != jBegin)
    //         {
    //             do {
    //                 --j;
    //                 const auto &profitabilityIndex = j.key();
    //                 const auto &currencies = j.value();
    //                 if(!attemptInvestment(currencies, changedCurrency, newQuantity))
    //                     return;
    //             } while (j != jBegin);
    //         }
    //     }
    // }
    // else
    // {
    //     const auto &currentEvaluation = profitPlans[changedCurrency];
    //     if(currentEvaluation.marketStatus == MarketStatus::Rising)
    //     {
    //         // if(static_cast<double>(currentEvaluation.profitabilityIndex) == 0)
    //         //     return;
    //         // for(auto i = investableMarketsCategorizedAndSorted.cbegin(), end = investableMarketsCategorizedAndSorted.cend(); i != end; ++i)
    //         // {
    //         //     const auto &priority = i.key();
    //         //     const auto &marketsMap = i.value();
    //         //     auto j = marketsMap[MarketStatus::Rising].cend(), jBegin = marketsMap[MarketStatus::Rising].cbegin();
    //         //     if(j != jBegin)
    //         //     {
    //         //         do {
    //         //             --j;
    //         //             const auto &profitabilityIndex = j.key();
    //         //             if((profitabilityIndex-currentEvaluation.profitabilityIndex)/currentEvaluation.profitabilityIndex < m_switchThreshold)
    //         //                 return;
    //         //             const auto &currencies = j.value();
    //         //             if(!attemptInvestment(currencies, changedCurrency, newQuantity))
    //         //                 return;
    //         //         } while (j != jBegin);
    //         //     }
    //         // }
    //     }
    //     else
    //     {
    //         for(auto i = investableMarketsCategorizedAndSorted.cbegin(), end = investableMarketsCategorizedAndSorted.cend(); i != end; ++i)
    //         {
    //             const auto &priority = i.key();
    //             const auto &marketsMap = i.value();
    //             auto j = marketsMap[MarketStatus::Rising].cend(), jBegin = marketsMap[MarketStatus::Rising].cbegin();
    //             if(j != jBegin)
    //             {
    //                 do {
    //                     --j;
    //                     const auto &profitabilityIndex = j.key();
    //                     const auto &currencies = j.value();
    //                     if(!attemptInvestment(currencies, changedCurrency, newQuantity))
    //                         return;
    //                 } while (j != jBegin);
    //             }
    //         }
    //         if(m_priceTracker->hasPrice(TradingPair {changedCurrency, m_referenceCurrency}))
    //             emit createMarketSellOrder(TradingPair {changedCurrency, m_referenceCurrency}, newQuantity);
    //     }
    // }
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
        if(m_balanceManager.isInvestLimited(baseCurrency))
        {
            double investLimit = m_balanceManager.investLimit(quoteCurrency, baseCurrency);
            double investedAmount = m_balanceManager.investedQuantity(baseCurrency) * m_priceTracker->price(TradingPair {baseCurrency, quoteCurrency});
            if(investedAmount > microBalanceRegulatorCoefficient * investLimit)
                continue;
            double permittableQuoteInvest = investLimit - investedAmount;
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
            invest(baseCurrency, quoteQuantity);
            quoteQuantity = 0;
            return false;
        }
    }
    return true;
}
