#include "brokeraccountbase.h"

BrokerAccountBase::BrokerAccountBase(QObject *parent)
    : QObject{parent}
{}

BrokerAccountCredentials BrokerAccountBase::credentials() const
{
    return m_credentials;
}

void BrokerAccountBase::setCredentials(const BrokerAccountCredentials &newCredentials)
{
    m_credentials = newCredentials;
}

BrokerType::BrokerTypeEnum BrokerAccountBase::brokerType() const
{
    return m_brokerType;
}

void BrokerAccountBase::setBrokerType(const BrokerType::BrokerTypeEnum &newBrokerType)
{
    m_brokerType = newBrokerType;
}

BrokerEnvironment::BrokerEnvironmentEnum BrokerAccountBase::environment() const
{
    return m_environment;
}

void BrokerAccountBase::setEnvironment(const BrokerEnvironment::BrokerEnvironmentEnum &newEnvironment)
{
    m_environment = newEnvironment;
}

double BrokerAccountBase::switchThreshold() const
{
    return m_switchThreshold;
}

void BrokerAccountBase::setSwitchThreshold(double newSwitchThreshold)
{
    m_switchThreshold = newSwitchThreshold;
}

void BrokerAccountBase::setBrokerObject(QSharedPointer<IBroker> brokerSptr)
{
    broker = brokerSptr;
    // auto bingXSptr = brokerSptr.dynamicCast<BingX>();
    // if(!bingXSptr)
    //     return;
    // bingX = bingXSptr;
}


void BrokerAccountBase::onMarketPairEvaluationSet(MarketType::MarketTypeEnum market, TradingPair pair, MarketEvaluation newEvaluation)
{
    if(pair.baseCurrency == pair.quoteCurrency)
        return;
    // we only accept USDT reference coin for now
    if(pair.quoteCurrency != m_referenceCurrency)
        return;
    tradeablePairs[pair.baseCurrency].insert(pair.quoteCurrency);
    // for investment limits, put limits in place based on number of steps existing inside current profitability index. this is also
    // input: all market pair evaluations, sorted
    // expected output: continuously, use any available balance to place orders on the most profitable market pairs, starting from the currently most profitable one, until you run out of balance

    // pull out from bad pairs and invest in better pairs if the difference % of profitabilityIndex is more than a threshold (switcher module). AUTO SET THIS THRESHOLD WHEN SELECTING STRATEGY IN ROUTER CLASS
    // switcher module must start from both ends of sorted evaluations and switch them until it hits a limit (balance investment limit for the most profitable market pair for example) or the difference falls below the threshold

    // have a balance manager to track available balance for each market and be able to get current investment limit for a market pair, and available balance in a market, and current investable balance for a market pair (combination of the last two)

    // store new evaluations inside this class aswell (inside switcher, or better call it market evaluator with switching functionality)

    // connect output of market evaluator to order manager so that it starts placing orders according to its provided balance. use simple order types for now, and use only spot market orders

    // upon market status switch, or market evaluator switch command, pull out or invest by giving ordermanager simple commands
    // (pull out completely means sell all base currencies and convert to reference quote currency)
    // (new orders are placed via free assets, so no worries. just ordermanager should command all orders at once and orders should track last command and execute it over time)

    // for now, invest in spot and market separately. later on we should manage all market wallets at once and move money around them based on some conditions and constraints
    switch (market) {
    case MarketType::Spot:
    {
        if(!evaluations[market][pair.quoteCurrency].contains(pair.baseCurrency))
        {
            // if not existed from before, put it in sorted list. then if condition is favorable and we have money, attempt to invest in it
            // compare it with last invested currency in the sorted list. if the difference in profitabilityIndex is more than a certain amount (strategy-dependent and configurable), pull out from the lowest currency as much as limit of highest currency allows
            // the next time that the trade is done and reference currency is available, it will automatically invest in the highest currencies
            // continue doing this (pulling out) until the difference of profitability indexes of the iterated highest currency and lowest currency is lower than the threshold
        }
        else
        {
            // if existed from before:
            // if it has not changed status: then it is moved from a profitability index to another in the same marketstatus category. if its status is not favorable, do nothing. else if the profitability index has increased from before, check switch opportunity from lowest currencies. if it has decreased, check switch with this as lowest currency
            // if it has changed status: if new status is unfavorable, sell if we had invested in it (active orders are present). else (if new status is favorable), try to invest in it and also check switch opportunity with this as highest.

            // get old evaluation
            auto &oldEvaluationRef = evaluations[market][pair.quoteCurrency][pair.baseCurrency];
            auto oldEvaluation = oldEvaluationRef;
            oldEvaluationRef = newEvaluation;
            auto reOrganizeSortedMarkets = [&](QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QSet<Currency> > > &targetHash) {
                // remove old evaluation from categorized and sorted list and replace with new one
                targetHash[oldEvaluation.marketStatus][oldEvaluation.profitabilityIndex].remove(pair.baseCurrency);
                targetHash[newEvaluation.marketStatus][newEvaluation.profitabilityIndex].insert(pair.baseCurrency);
                if(targetHash[oldEvaluation.marketStatus][oldEvaluation.profitabilityIndex].isEmpty())
                    targetHash[oldEvaluation.marketStatus].remove(oldEvaluation.profitabilityIndex);
            };
            reOrganizeSortedMarkets(allMarketsCategorizedAndSorted[market][pair.quoteCurrency]);
            if(spotInvestedMarkets.contains(pair.baseCurrency) && spotInvestedMarkets[pair.baseCurrency].contains(pair.quoteCurrency))
                reOrganizeSortedMarkets(spotInvestedMarketsCategorizedAndSorted[pair.quoteCurrency]);
            if(spotInvestableMarkets.contains(pair.baseCurrency) && spotInvestableMarkets[pair.baseCurrency].contains(pair.quoteCurrency))
            {
                reOrganizeSortedMarkets(spotInvestableMarketsCategorizedAndSorted[pair.quoteCurrency]);
            }
            else
            {
                if(!spotSaturatedMarketsSet.contains(pair.baseCurrency))
                    spotInvestableMarketsCategorizedAndSorted[pair.quoteCurrency][newEvaluation.marketStatus][newEvaluation.profitabilityIndex].insert(pair.baseCurrency);
            }
            // compare status with previous evaluation
            if(oldEvaluation.marketStatus == newEvaluation.marketStatus && newEvaluation.marketStatus == MarketStatus::Rising)
            {
                // it has been invested in from before, so we dont need to check if it exists within spotInvestedMarkets
                if(newEvaluation.profitabilityIndex > oldEvaluation.profitabilityIndex)
                    spotCheckSwitchOpportunitiesAsHigh(pair.quoteCurrency, pair.baseCurrency, oldEvaluation, newEvaluation);
                else
                    spotCheckSwitchOpportunitiesAsLow(pair.quoteCurrency, pair.baseCurrency, oldEvaluation, newEvaluation);
            }

            // IMPORTANT: do this AFTER evaluations
        }
    }
    break;
    default:
        break;
    }
}

void BrokerAccountBase::spotCheckSwitchOpportunitiesAsHigh(const Currency &basisQuoteCurrency, const Currency &changedBaseCurrency, const MarketEvaluation &oldEvaluation, const MarketEvaluation &newEvaluation)
{
    QList<Currency> marketsToPullOutFrom;
    const auto & targetInvestedMap = spotInvestedMarketsCategorizedAndSorted[basisQuoteCurrency][newEvaluation.marketStatus];
    auto highIterator = targetInvestedMap.constFind(newEvaluation.profitabilityIndex);
    if(highIterator != targetInvestedMap.constEnd())
    {
        auto lowIterator = targetInvestedMap.constBegin();
        double investmentLimit = spotBalanceManager.investLimit(basisQuoteCurrency, changedBaseCurrency);
        double investedAmount = spotBalanceManager.investedAmount(basisQuoteCurrency, changedBaseCurrency);
        double goingToBeInvested {0};
        auto checkSwitchOpportunities = [&]() -> bool {
            const auto &highProfitabilityIndex = highIterator.key();
            const auto &lowProfitabilityIndex = lowIterator.key();
            if(highProfitabilityIndex - lowProfitabilityIndex < m_switchThreshold)
                return false;
            const auto & lowBaseCurrencies = lowIterator.value();
            for(const auto &lowBaseCurrency : lowBaseCurrencies)
            {
                marketsToPullOutFrom.append(lowBaseCurrency);
                goingToBeInvested += spotBalanceManager.investedAmount(basisQuoteCurrency, lowBaseCurrency);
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
        spotPullOutFromMarket(basisQuoteCurrency, baseCurrency);
}

void BrokerAccountBase::spotCheckSwitchOpportunitiesAsLow(const Currency &basisQuoteCurrency, const Currency &changedBaseCurrency, const MarketEvaluation &oldEvaluation, const MarketEvaluation &newEvaluation)
{
    const auto & targetInvestedMap = spotInvestedMarketsCategorizedAndSorted[basisQuoteCurrency][newEvaluation.marketStatus];
    auto lowIterator = targetInvestedMap.constFind(newEvaluation.profitabilityIndex);
    if(lowIterator != targetInvestedMap.constEnd())
    {
        const auto & targetInvestableMap = spotInvestableMarketsCategorizedAndSorted[basisQuoteCurrency][newEvaluation.marketStatus];
        if(targetInvestableMap.size() > 0)
        {
            if(targetInvestableMap.lastKey() - newEvaluation.profitabilityIndex > m_switchThreshold)
                spotPullOutFromMarket(basisQuoteCurrency, changedBaseCurrency);
        }
    }
}

void BrokerAccountBase::spotInvestInMarket(const Currency &quoteCurrency, const Currency &baseCurrency)
{
    if(!spotInvestableMarkets[baseCurrency].contains(quoteCurrency))
        return;
    const auto &currentEvaluation = evaluations[MarketType::Spot][quoteCurrency][baseCurrency];
    spotInvestedMarkets[baseCurrency].insert(quoteCurrency);
    spotInvestedMarketsCategorizedAndSorted[quoteCurrency][currentEvaluation.marketStatus][currentEvaluation.profitabilityIndex].insert(baseCurrency);
    double investLimit = spotBalanceManager.investLimit(quoteCurrency, baseCurrency);
    double investedAmount = spotBalanceManager.investedAmount(quoteCurrency, baseCurrency);
    double amountToInvest = investLimit - investedAmount;
    if(amountToInvest < m_minTradeAmountInReferenceCurrency)
    {
        spotSaturatedMarketsSet.insert(baseCurrency);
        spotInvestableMarkets.remove(baseCurrency);
        spotInvestableMarketsCategorizedAndSorted[quoteCurrency][currentEvaluation.marketStatus][currentEvaluation.profitabilityIndex].remove(baseCurrency);
        if(spotInvestableMarketsCategorizedAndSorted[quoteCurrency][currentEvaluation.marketStatus][currentEvaluation.profitabilityIndex].isEmpty())
            spotInvestableMarketsCategorizedAndSorted[quoteCurrency][currentEvaluation.marketStatus].remove(currentEvaluation.profitabilityIndex);
    }
    else
    {
        emit investSpotSignal(TradingPair {baseCurrency, quoteCurrency}, amountToInvest);
    }
}

void BrokerAccountBase::spotPullOutFromMarket(const Currency &quoteCurrency, const Currency &baseCurrency)
{
    if(!spotInvestedMarkets[baseCurrency].contains(quoteCurrency))
        return;
    // TODO: call broker-specific function to create sells (and cancel limit orders later on, and remember to check market status for its pair after order ack to sell that aswell)
    const auto &currentEvaluation = evaluations[MarketType::Spot][quoteCurrency][baseCurrency];
    spotInvestedMarkets[baseCurrency].remove(quoteCurrency);
    if(spotInvestedMarkets[baseCurrency].isEmpty())
        spotInvestedMarkets.remove(baseCurrency);
    spotInvestedMarketsCategorizedAndSorted[quoteCurrency][currentEvaluation.marketStatus][currentEvaluation.profitabilityIndex].remove(baseCurrency);
    if(spotInvestedMarketsCategorizedAndSorted[quoteCurrency][currentEvaluation.marketStatus][currentEvaluation.profitabilityIndex].isEmpty())
        spotInvestedMarketsCategorizedAndSorted[quoteCurrency][currentEvaluation.marketStatus].remove(currentEvaluation.profitabilityIndex);
    emit pullOutSpotSignal(TradingPair {baseCurrency, quoteCurrency});
    // double investLimit = spotBalanceManager.investLimit(quoteCurrency, baseCurrency);
    // double investedAmount = spotBalanceManager.investedAmount(quoteCurrency, baseCurrency);
    // double investableAmount = investLimit - investedAmount;
    // if(investableAmount >= m_minTradeAmountInReferenceCurrency)
    // {
    //     spotSaturatedMarketsSet.remove(baseCurrency);
    //     spotInvestableMarkets[baseCurrency].insert(quoteCurrency);
    //     spotInvestableMarketsCategorizedAndSorted[quoteCurrency][currentEvaluation.marketStatus][currentEvaluation.profitabilityIndex].insert(baseCurrency);
    // }
    // FIXME: remove saturation only upon balance changes. when removing saturation, fill the quote currencies in spotInvestableMarkets from tradeablePairs variable
    // FIXME: also do the above checks to ensure we can unsaturate (manual orders may remain)
}
