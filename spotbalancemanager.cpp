#include "spotbalancemanager.h"

SpotBalanceManager::SpotBalanceManager(QObject *parent)
    : QObject{parent}
{}

bool SpotBalanceManager::isInvestLimited(const Currency &baseCurrency)
{
    const auto &assetObject = assets[baseCurrency];
    return !assetObject.limits.isEmpty();
}

double SpotBalanceManager::investLimit(const Currency &basisQuoteCurrency, const Currency &baseCurrency)
{
    // if can't calculate limit for any reason, we return 0
    // if unlimited, we return -1
    const auto &assetObject = assets[baseCurrency];
    double limitAmount {-1};
    bool initialized {false};
    for(auto i = assetObject.limits.cbegin(), end = assetObject.limits.cend(); i != end; ++i)
    {
        const auto &thisLimitType = i.key();
        const auto &thisLimitValue = i.value();
        double thisLimitAmount;
        switch (thisLimitType) {
        case BalanceLimitType::RawReferenceAmount:
        {
            thisLimitAmount = thisLimitValue;
        }
        break;
        case BalanceLimitType::FractionOfInitialInvestment:
        {
            thisLimitAmount = thisLimitValue * assetObject.balance.initialInvestmentValue;
        }
        break;
        case BalanceLimitType::FractionOfTotalAssets:
        {
            thisLimitAmount = thisLimitValue * m_totalAssetAmount;
        }
        break;
        default:
            return 0;
        }
        if(!initialized)
        {
            limitAmount = thisLimitAmount;
            initialized = true;
        }
        else
        {
            limitAmount = std::min(limitAmount, thisLimitAmount);
        }
    }
    if(basisQuoteCurrency == m_referenceCurrency)
        return limitAmount;
    else if(hasPrice(basisQuoteCurrency, m_referenceCurrency))
        return limitAmount / price(basisQuoteCurrency, m_referenceCurrency);
    else
        return 0;

}

double SpotBalanceManager::investedQuantity(const Currency &currency)
{
    const auto &assetObject = assets[currency];
    double result {0};
    result += assetObject.balance.freeQuantityReportedByExchange;
    result += assetObject.balance.blockedQuantityReportedByExchange;
    result += assetObject.balance.pendingDeposit;
    for(auto i = assetObject.balance.blockedQuoteCurrenciesForThisTransactions.cbegin(), end = assetObject.balance.blockedQuoteCurrenciesForThisTransactions.cend(); i != end; ++i)
    {
        const auto &quoteCurrency = i.key();
        const auto &relatedTransactionIDs = i.value();
        for(const auto &transactionID : relatedTransactionIDs)
        {
            // TODO: complete
        }
    }
    for(auto i = assetObject.balance.pendingQuoteCurrenciesAsQuoteForThisTransactions.cbegin(), end = assetObject.balance.pendingQuoteCurrenciesAsQuoteForThisTransactions.cend(); i != end; ++i)
    {
        const auto &quoteCurrency = i.key();
        const auto &relatedTransactionIDs = i.value();
        for(const auto &transactionID : relatedTransactionIDs)
        {
            // TODO: complete
        }
    }
    return result;
}

double SpotBalanceManager::availableQuantity(const Currency &currency)
{
    const auto &assetObject = assets[currency];
    double result {0};
    result += assetObject.balance.freeQuantityReportedByExchange;
    result -= assetObject.balance.pendingWithdraw;
    result -= assetObject.balance.thisPendingAsQuote;
    if(result < 0)
        return 0;
    return result;
}

double SpotBalanceManager::price(const Currency &baseCurrency, const Currency &quoteCurrency)
{
    if(!hasPrice(baseCurrency, quoteCurrency))
        return -1;
    const auto &assetObject = assets[baseCurrency];
    return assetObject.price[quoteCurrency];
}

bool SpotBalanceManager::hasPrice(const Currency &baseCurrency, const Currency &quoteCurrency)
{
    const auto &assetObject = assets[baseCurrency];
    return assetObject.price.contains(quoteCurrency);
}

void SpotBalanceManager::onNewPrice(TradingPair pair, double price)
{
    auto &assetObject = assets[pair.baseCurrency];
    if(!assetObject.price.contains(pair.quoteCurrency))
    {
        if(pair.quoteCurrency == m_referenceCurrency)
        {
            double currentAssetQuantity = assetObject.balance.freeQuantityReportedByExchange + assetObject.balance.blockedQuantityReportedByExchange;
            m_totalAssetAmount += price * currentAssetQuantity;
        }
        assetObject.price[pair.quoteCurrency] = price;
        emit priceAdded(pair);
    }
    else
    {
        if(pair.quoteCurrency == m_referenceCurrency)
        {
            const auto &oldPrice = assetObject.price[pair.quoteCurrency];
            double currentAssetQuantity = assetObject.balance.freeQuantityReportedByExchange + assetObject.balance.blockedQuantityReportedByExchange;
            m_totalAssetAmount += (price - oldPrice) * currentAssetQuantity;
        }
        assetObject.price[pair.quoteCurrency] = price;
    }
}
