#include "spotmarketmanager.h"

SpotMarketManager::SpotMarketManager(SpotBalanceManager &spotBalanceManager, QObject *parent)
    : QObject{parent}
    , balanceManager(spotBalanceManager)
{
}

double SpotMarketManager::switchThreshold() const
{
    return m_switchThreshold;
}

void SpotMarketManager::setSwitchThreshold(double newSwitchThreshold)
{
    m_switchThreshold = newSwitchThreshold;
}

void SpotMarketManager::onMarketPairEvaluationSet(TradingPair pair, MarketEvaluation newEvaluation)
{
    // we only accept USDT reference coin for now
    if(pair.quoteCurrency != m_referenceCurrency)
        return;
    baseCurrencyToTradeableQuotes[pair.baseCurrency].insert(pair.quoteCurrency);
    if(!evaluations[pair.quoteCurrency].contains(pair.baseCurrency))
    {
        // if not existed from before, put it in sorted list. then if condition is favorable and we have money, attempt to invest in it
        // compare it with last invested currency in the sorted list. if the difference in profitabilityIndex is more than a certain amount (strategy-dependent and configurable), pull out from the lowest currency as much as limit of highest currency allows
        // the next time that the trade is done and reference currency is available, it will automatically invest in the highest currencies
        // continue doing this (pulling out) until the difference of profitability indexes of the iterated highest currency and lowest currency is lower than the threshold

        evaluations[pair.quoteCurrency].insert(pair.baseCurrency, newEvaluation);
        allMarketsCategorizedAndSorted[pair.quoteCurrency][newEvaluation.marketStatus][newEvaluation.profitabilityIndex].insert(pair.baseCurrency);
        if(!saturatedMarkets.contains(pair.baseCurrency))
            investableMarketsCategorizedAndSorted[pair.quoteCurrency][newEvaluation.marketStatus][newEvaluation.profitabilityIndex].insert(pair.baseCurrency);

        if(newEvaluation.marketStatus != MarketStatus::Rising)
        {
            pullOutFromMarket(pair.quoteCurrency, pair.baseCurrency);
        }
        else
        {
            const auto &targetInvestableMap = investableMarketsCategorizedAndSorted[pair.quoteCurrency][newEvaluation.marketStatus];
            if(newEvaluation.profitabilityIndex < targetInvestableMap.lastKey())
            {
                if((targetInvestableMap.lastKey() - newEvaluation.profitabilityIndex)/newEvaluation.profitabilityIndex < m_switchThreshold)
                    investInMarket(pair.quoteCurrency, pair.baseCurrency);
            }
            else
            {
                investInMarket(pair.quoteCurrency, pair.baseCurrency);
                checkSwitchOpportunitiesAsHigh(pair.quoteCurrency, pair.baseCurrency, newEvaluation);
            }
        }
    }
    else
    {
        // if existed from before:
        // if it has not changed status: then it is moved from a profitability index to another in the same marketstatus category. if its status is not favorable, do nothing. else if the profitability index has increased from before, check switch opportunity from lowest currencies. if it has decreased, check switch with this as lowest currency
        // if it has changed status: if new status is unfavorable, sell if we had invested in it (active orders are present). else (if new status is favorable), try to invest in it and also check switch opportunity with this as highest.

        // get old evaluation
        auto &oldEvaluationRef = evaluations[pair.quoteCurrency][pair.baseCurrency];
        auto oldEvaluation = oldEvaluationRef;
        oldEvaluationRef = newEvaluation;
        auto reOrganizeSortedMarkets = [&](QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QSet<Currency> > > &targetHash) {
            // remove old evaluation from categorized and sorted list and replace with new one
            targetHash[oldEvaluation.marketStatus][oldEvaluation.profitabilityIndex].remove(pair.baseCurrency);
            targetHash[newEvaluation.marketStatus][newEvaluation.profitabilityIndex].insert(pair.baseCurrency);
            if(targetHash[oldEvaluation.marketStatus][oldEvaluation.profitabilityIndex].isEmpty())
                targetHash[oldEvaluation.marketStatus].remove(oldEvaluation.profitabilityIndex);
        };
        reOrganizeSortedMarkets(allMarketsCategorizedAndSorted[pair.quoteCurrency]);
        if(investedMarkets.contains(pair.baseCurrency) && investedMarkets[pair.baseCurrency].contains(pair.quoteCurrency))
            reOrganizeSortedMarkets(investedMarketsCategorizedAndSorted[pair.quoteCurrency]);
        if(investableMarkets.contains(pair.baseCurrency) && investableMarkets[pair.baseCurrency].contains(pair.quoteCurrency))
        {
            reOrganizeSortedMarkets(investableMarketsCategorizedAndSorted[pair.quoteCurrency]);
        }

        if(oldEvaluation.marketStatus == newEvaluation.marketStatus)
        {
            if(newEvaluation.marketStatus == MarketStatus::Rising)
            {
                if(newEvaluation.profitabilityIndex > oldEvaluation.profitabilityIndex)
                    checkSwitchOpportunitiesAsHigh(pair.quoteCurrency, pair.baseCurrency, newEvaluation);
                else
                    checkSwitchOpportunitiesAsLow(pair.quoteCurrency, pair.baseCurrency, newEvaluation);
            }
        }
        else
        {
            if(newEvaluation.marketStatus != MarketStatus::Rising)
            {
                pullOutFromMarket(pair.quoteCurrency, pair.baseCurrency);
            }
            else
            {
                const auto &targetInvestableMap = investableMarketsCategorizedAndSorted[pair.quoteCurrency][newEvaluation.marketStatus];
                if(newEvaluation.profitabilityIndex < targetInvestableMap.lastKey())
                {
                    if((targetInvestableMap.lastKey() - newEvaluation.profitabilityIndex)/newEvaluation.profitabilityIndex < m_switchThreshold)
                        investInMarket(pair.quoteCurrency, pair.baseCurrency);
                }
                else
                {
                    investInMarket(pair.quoteCurrency, pair.baseCurrency);
                    checkSwitchOpportunitiesAsHigh(pair.quoteCurrency, pair.baseCurrency, newEvaluation);
                }
            }
        }
    }
}

void SpotMarketManager::checkSwitchOpportunitiesAsHigh(const Currency &basisQuoteCurrency, const Currency &changedBaseCurrency, const MarketEvaluation &newEvaluation)
{
    QList<Currency> marketsToPullOutFrom;
    const auto &targetInvestedMap = investedMarketsCategorizedAndSorted[basisQuoteCurrency][newEvaluation.marketStatus];
    auto highIterator = targetInvestedMap.constFind(newEvaluation.profitabilityIndex);
    // unnecessary check
    if(highIterator != targetInvestedMap.constEnd())
    {
        auto lowIterator = targetInvestedMap.constBegin();
        double investmentLimit = balanceManager.investLimitTotal(basisQuoteCurrency, changedBaseCurrency);
        double maxInvestLimitPerAttempt = balanceManager.investLimitPerAttempt(basisQuoteCurrency, changedBaseCurrency);
        if(maxInvestLimitPerAttempt == 0)
            return;
        double investedAmount = balanceManager.investedQuantity(basisQuoteCurrency, changedBaseCurrency);
        double goingToBeInvested {0};
        auto checkSwitchOpportunities = [&]() -> bool {
            const auto &highProfitabilityIndex = highIterator.key();
            const auto &lowProfitabilityIndex = lowIterator.key();
            if((highProfitabilityIndex - lowProfitabilityIndex)/lowProfitabilityIndex < m_switchThreshold)
                return false;
            const auto & lowBaseCurrencies = lowIterator.value();
            for(const auto &lowBaseCurrency : lowBaseCurrencies)
            {
                // TODO: direct buy changedBaseCurrency via lowBaseCurrency if there is free lowBaseCurrency
                marketsToPullOutFrom.append(lowBaseCurrency);
                if(investmentLimit < 0)
                    continue;
                // amount currently invested in the pair, in target quote currency
                auto thisMarketInvested = balanceManager.investedQuantity(basisQuoteCurrency, lowBaseCurrency);
                goingToBeInvested += maxInvestLimitPerAttempt < 0 ? thisMarketInvested : std::min(maxInvestLimitPerAttempt, thisMarketInvested);
                if(investedAmount + goingToBeInvested > investmentLimit - m_minTradeAmountInReferenceCurrency)
                    return false;
            }
            return true;
        };
        while(lowIterator != highIterator)
        {
            if(!checkSwitchOpportunities())
                break;
            ++lowIterator;
        }
    }
    for(const auto &baseCurrency : std::as_const(marketsToPullOutFrom))
        pullOutFromMarket(basisQuoteCurrency, baseCurrency);
}

void SpotMarketManager::checkSwitchOpportunitiesAsLow(const Currency &basisQuoteCurrency, const Currency &changedBaseCurrency, const MarketEvaluation &newEvaluation)
{
    const auto &targetInvestedMap = investedMarketsCategorizedAndSorted[basisQuoteCurrency][newEvaluation.marketStatus];
    auto lowIterator = targetInvestedMap.constFind(newEvaluation.profitabilityIndex);
    // unnecessary check
    if(lowIterator != targetInvestedMap.constEnd())
    {
        const auto &targetInvestableMap = investableMarketsCategorizedAndSorted[basisQuoteCurrency][newEvaluation.marketStatus];
        if(targetInvestableMap.size() > 0)
        {
            if((targetInvestableMap.lastKey() - newEvaluation.profitabilityIndex)/newEvaluation.profitabilityIndex >= m_switchThreshold)
                pullOutFromMarket(basisQuoteCurrency, changedBaseCurrency);
        }
    }
}

void SpotMarketManager::investInMarket(const Currency &quoteCurrency, const Currency &baseCurrency)
{
    if(!investableMarkets[baseCurrency].contains(quoteCurrency))
        return;
    double availableQuoteQuantity = balanceManager.availableQuantity(quoteCurrency);
    if(availableQuoteQuantity < m_minTradeAmountInReferenceCurrency)
        return;
    double investLimit = balanceManager.investLimitTotal(quoteCurrency, baseCurrency);
    if(investLimit == 0)
        return;
    double maxInvestLimitPerAttempt = balanceManager.investLimitPerAttempt(quoteCurrency, baseCurrency);
    if(maxInvestLimitPerAttempt == 0)
        return;
    const auto &currentEvaluation = evaluations[quoteCurrency][baseCurrency];
    investedMarkets[baseCurrency].insert(quoteCurrency);
    investedMarketsCategorizedAndSorted[quoteCurrency][currentEvaluation.marketStatus][currentEvaluation.profitabilityIndex].insert(baseCurrency);
    if(investLimit > 0)
    {
        double investedAmount = balanceManager.investedQuantity(quoteCurrency, baseCurrency);
        double amountToInvest = maxInvestLimitPerAttempt < 0 ? investLimit - investedAmount : std::min(investLimit - investedAmount, maxInvestLimitPerAttempt);
        if(amountToInvest < m_minTradeAmountInReferenceCurrency)
        {
            saturatedMarkets.insert(baseCurrency);
            investableMarkets.remove(baseCurrency);
            investableMarketsCategorizedAndSorted[quoteCurrency][currentEvaluation.marketStatus][currentEvaluation.profitabilityIndex].remove(baseCurrency);
            if(investableMarketsCategorizedAndSorted[quoteCurrency][currentEvaluation.marketStatus][currentEvaluation.profitabilityIndex].isEmpty())
                investableMarketsCategorizedAndSorted[quoteCurrency][currentEvaluation.marketStatus].remove(currentEvaluation.profitabilityIndex);
            return;
        }
        emit invest(TradingPair {baseCurrency, quoteCurrency}, amountToInvest);
        return;
    }
    emit invest(TradingPair {baseCurrency, quoteCurrency}, availableQuoteQuantity);
}

void SpotMarketManager::pullOutFromMarket(const Currency &quoteCurrency, const Currency &baseCurrency)
{
    if(!investedMarkets[baseCurrency].contains(quoteCurrency))
        return;
    const auto &currentEvaluation = evaluations[quoteCurrency][baseCurrency];
    investedMarkets[baseCurrency].remove(quoteCurrency);
    if(investedMarkets[baseCurrency].isEmpty())
        investedMarkets.remove(baseCurrency);
    investedMarketsCategorizedAndSorted[quoteCurrency][currentEvaluation.marketStatus][currentEvaluation.profitabilityIndex].remove(baseCurrency);
    if(investedMarketsCategorizedAndSorted[quoteCurrency][currentEvaluation.marketStatus][currentEvaluation.profitabilityIndex].isEmpty())
        investedMarketsCategorizedAndSorted[quoteCurrency][currentEvaluation.marketStatus].remove(currentEvaluation.profitabilityIndex);
    emit pullOut(TradingPair {baseCurrency, quoteCurrency});
}
