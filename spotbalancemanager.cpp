#include "spotbalancemanager.h"

SpotBalanceManager::SpotBalanceManager(QObject *parent)
    : QObject{parent}
{}

void SpotBalanceManager::setPriceTracker(QSharedPointer<PriceTracker> priceTracker)
{
    m_priceTracker = priceTracker;
    QObject::connect(m_priceTracker.get(), &PriceTracker::newPriceSet, this, &SpotBalanceManager::onNewPrice);
    QObject::connect(m_priceTracker.get(), &PriceTracker::newPriceAdded, this, &SpotBalanceManager::onPriceAdded);
}

bool SpotBalanceManager::isInvestLimited(const Currency &baseCurrency)
{
    const auto &assetObject = assets[baseCurrency];
    if(m_useGlobalLimit && !m_globalLimit.isEmpty() && !assetObject.exemptFromGlobalLimit)
        return true;
    switch (assetObject.limitApplyType) {
    case BalanceLimitApplyType::FollowUnspecifiedGlobalLimits: return m_useUnspecifiedAssetsLimit && !m_unspecifiedAssetsLimit.isEmpty() && !assetObject.exemptFromUnspecifiedAssetsLimit;
    case BalanceLimitApplyType::ApplyOwnLimit: return !assetObject.limits.isEmpty();
    default: return false;
    }
}

double SpotBalanceManager::investLimit(const Currency &basisQuoteCurrency, const Currency &baseCurrency)
{
    // if can't calculate limit for any reason, we return 0
    // if unlimited, we return -1
    const auto &assetObject = assets[baseCurrency];
    double limitAmount {-1};
    bool initialized {false};
    auto applyLimits = [&](const QHash<BalanceLimitType::BalanceLimitTypeEnum, double> &limitsHash) -> bool {
        for(auto i = limitsHash.cbegin(), end = limitsHash.cend(); i != end; ++i)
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
                thisLimitAmount = thisLimitValue * m_totalInitialInvestmentValue;
            }
            break;
            case BalanceLimitType::FractionOfTotalAssets:
            {
                thisLimitAmount = thisLimitValue * m_totalAssetValue;
            }
            break;
            default:
                return false;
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
        return true;
    };
    if(m_useGlobalLimit)
        if(!applyLimits(m_globalLimit))
            return 0;
    switch (assetObject.limitApplyType) {
    case BalanceLimitApplyType::FollowUnspecifiedGlobalLimits:
        if(m_useUnspecifiedAssetsLimit)
            if(!applyLimits(m_unspecifiedAssetsLimit))
                return 0;
        break;
    case BalanceLimitApplyType::ApplyOwnLimit:
        if(!applyLimits(assetObject.limits))
            return 0;
        break;
    default:
        break;
    }
    TradingPair pair {basisQuoteCurrency, m_referenceCurrency};
    if(basisQuoteCurrency == m_referenceCurrency)
        return limitAmount;
    else if(m_priceTracker->hasPrice(pair))
        return limitAmount / m_priceTracker->price(pair);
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

void SpotBalanceManager::onNewPrice(const TradingPair &pair, double price)
{
    auto &assetObject = assets[pair.baseCurrency];
    if(pair.quoteCurrency == m_referenceCurrency)
    {
        const auto &oldPrice = m_priceTracker->price(pair);
        double currentAssetQuantity = assetObject.balance.freeQuantityReportedByExchange + assetObject.balance.blockedQuantityReportedByExchange;
        m_totalAssetValue += (price - oldPrice) * currentAssetQuantity;
    }
}

void SpotBalanceManager::onPriceAdded(const TradingPair &pair)
{
    auto &assetObject = assets[pair.baseCurrency];
    if(pair.quoteCurrency == m_referenceCurrency)
    {
        double currentAssetQuantity = assetObject.balance.freeQuantityReportedByExchange + assetObject.balance.blockedQuantityReportedByExchange;
        m_totalAssetValue += m_priceTracker->price(pair) * currentAssetQuantity;
    }
    // TODO: do this via a global limit amount for currencies with unspecified limits, alongside a boolean to not limit this currency market using the global limit
    // assetObject.limits[BalanceLimitType::FractionOfTotalAssets] = 0.5;
}

void SpotBalanceManager::onBalanceChanged(Currency currency, SpotCurrencyBalanceStatus newBalance)
{
    auto &targetAsset = assets[currency];
    auto &targetBalance = targetAsset.balance;
    if(currency == m_referenceCurrency)
    {
        m_totalAssetValue += newBalance.free - targetBalance.freeQuantityReportedByExchange;
        m_totalAssetValue += newBalance.blocked - targetBalance.blockedQuantityReportedByExchange;
    }
    else if(m_priceTracker->hasPrice(TradingPair {currency, m_referenceCurrency}))
    {
        const auto &priceToRef = m_priceTracker->price(TradingPair {currency, m_referenceCurrency});
        m_totalAssetValue += priceToRef * (newBalance.free - targetBalance.freeQuantityReportedByExchange);
        m_totalAssetValue += priceToRef * (newBalance.blocked - targetBalance.blockedQuantityReportedByExchange);
    }
    targetBalance.freeQuantityReportedByExchange = newBalance.free;
    targetBalance.blockedQuantityReportedByExchange = newBalance.blocked;
    emit balanceAvailableChanged(currency, targetBalance.freeQuantityReportedByExchange - targetBalance.pendingWithdraw - targetBalance.thisPendingAsQuote);
}

void SpotBalanceManager::onBalancesFetched(QHash<Currency, SpotCurrencyBalanceStatus> balances)
{
    QSharedPointer<QHash<Currency, double> > newAvailableQuantities {new QHash<Currency, double> {} };
    QSet<Currency> deletedCurrencies;
    for(auto i = assets.cbegin(), end = assets.cend(); i != end; ++i)
    {
        const auto &currency = i.key();
        if(!balances.contains(currency))
            deletedCurrencies.insert(currency);
    }
    for(const auto &currency : std::as_const(deletedCurrencies))
    {
        auto &targetBalance = assets[currency].balance;
        if(currency == m_referenceCurrency)
        {
            m_totalAssetValue -= targetBalance.freeQuantityReportedByExchange;
            m_totalAssetValue -= targetBalance.blockedQuantityReportedByExchange;
        }
        else if(m_priceTracker->hasPrice(TradingPair {currency, m_referenceCurrency}))
        {
            const auto &priceToRef = m_priceTracker->price(TradingPair {currency, m_referenceCurrency});
            m_totalAssetValue -= priceToRef * targetBalance.freeQuantityReportedByExchange;
            m_totalAssetValue -= priceToRef * targetBalance.blockedQuantityReportedByExchange;
        }
        targetBalance.freeQuantityReportedByExchange = 0;
        targetBalance.blockedQuantityReportedByExchange = 0;
        // emit balanceAvailableChanged(currency, targetBalance.freeQuantityReportedByExchange - targetBalance.pendingWithdraw - targetBalance.thisPendingAsQuote);
        newAvailableQuantities->insert(currency, targetBalance.freeQuantityReportedByExchange - targetBalance.pendingWithdraw - targetBalance.thisPendingAsQuote);
    }
    for(auto i = balances.cbegin(), end = balances.cend(); i != end; ++i)
    {
        const auto &currency = i.key();
        const auto &balance = i.value();
        auto &targetBalance = assets[currency].balance;
        if(currency == m_referenceCurrency)
        {
            m_totalAssetValue += balance.free - targetBalance.freeQuantityReportedByExchange;
            m_totalAssetValue += balance.blocked - targetBalance.blockedQuantityReportedByExchange;
        }
        else if(m_priceTracker->hasPrice(TradingPair {currency, m_referenceCurrency}))
        {
            const auto &priceToRef = m_priceTracker->price(TradingPair {currency, m_referenceCurrency});
            // qDebug() << "currency: " << currency.nameString;
            // qDebug() << "balance.free: " << QStringLiteral("%1").arg(balance.free, 0, 'f', 15);
            // qDebug() << "priceToRef: " << priceToRef;
            m_totalAssetValue += priceToRef * (balance.free - targetBalance.freeQuantityReportedByExchange);
            m_totalAssetValue += priceToRef * (balance.blocked - targetBalance.blockedQuantityReportedByExchange);
        }
        targetBalance.freeQuantityReportedByExchange = balance.free;
        targetBalance.blockedQuantityReportedByExchange = balance.blocked;
        // emit balanceAvailableChanged(currency, targetBalance.freeQuantityReportedByExchange - targetBalance.pendingWithdraw - targetBalance.thisPendingAsQuote);
        newAvailableQuantities->insert(currency, targetBalance.freeQuantityReportedByExchange - targetBalance.pendingWithdraw - targetBalance.thisPendingAsQuote);
    }
    emit balancesAvailableFetched(newAvailableQuantities);
}

void SpotBalanceManager::setApplyLimit(Currency currency, BalanceLimitApplyType::BalanceLimitApplyTypeEnum newApplyLimit)
{
    assets[currency].limitApplyType = newApplyLimit;
}

void SpotBalanceManager::setLimit(Currency currency, QHash<BalanceLimitType::BalanceLimitTypeEnum, double> newLimits)
{
    assets[currency].limits = newLimits;
}

void SpotBalanceManager::removeLimit(Currency currency)
{
    assets[currency].limits.clear();
}

void SpotBalanceManager::setExemptFromGlobalLimit(Currency currency, bool newExemptFromGlobalLimit)
{
    assets[currency].exemptFromGlobalLimit = newExemptFromGlobalLimit;
}

void SpotBalanceManager::setExemptFromUnspecifiedAssetsLimit(Currency currency, bool newExemptFromUnspecifiedAssetsLimit)
{
    assets[currency].exemptFromUnspecifiedAssetsLimit = newExemptFromUnspecifiedAssetsLimit;
}

void SpotBalanceManager::setGlobalLimit(QHash<BalanceLimitType::BalanceLimitTypeEnum, double> newGlobalLimit)
{
    m_globalLimit = newGlobalLimit;
}

void SpotBalanceManager::clearGlobalLimit()
{
    m_globalLimit.clear();
}

void SpotBalanceManager::setUseGlobalLimit(bool newUseGlobalLimit)
{
    m_useGlobalLimit = newUseGlobalLimit;
}

void SpotBalanceManager::setUnspecifiedAssetsLimit(QHash<BalanceLimitType::BalanceLimitTypeEnum, double> newUnspecifiedAssetsLimit)
{
    m_unspecifiedAssetsLimit = newUnspecifiedAssetsLimit;
}

void SpotBalanceManager::clearUnspecifiedAssetsLimit()
{
    m_unspecifiedAssetsLimit.clear();
}

void SpotBalanceManager::setUseUnspecifiedAssetsLimit(bool newUseUnspecifiedAssetsLimit)
{
    m_useUnspecifiedAssetsLimit = newUseUnspecifiedAssetsLimit;
}

double SpotBalanceManager::totalInitialInvestmentValue() const
{
    return m_totalInitialInvestmentValue;
}

void SpotBalanceManager::setTotalInitialInvestmentValue(double newTotalInitialInvestmentValue)
{
    m_totalInitialInvestmentValue = newTotalInitialInvestmentValue;
}
