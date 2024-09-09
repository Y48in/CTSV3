#include "spotmarketmanager.h"

SpotMarketManager::SpotMarketManager(SpotBalanceManager &balanceManager, QObject *parent)
    : QObject{parent}
    , m_balanceManager(balanceManager)
{
}

void SpotMarketManager::setPriceTracker(QSharedPointer<PriceTracker> priceTracker)
{
    m_priceTracker = priceTracker;
    QObject::connect(m_priceTracker.get(), &PriceTracker::newPriceAdded, this, &SpotMarketManager::onPriceAdded);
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
    // only use stable coin evaluations for sorting
    if(pair.quoteCurrency.type != CoinType::StableCoin)
        return;
    if(evaluations.contains(pair.baseCurrency))
    {
        const auto &oldEvaluation = evaluations[pair.baseCurrency];
        allMarketsCategorizedAndSorted[oldEvaluation.marketStatus][oldEvaluation.profitabilityIndex].remove(pair.baseCurrency);
        if(allMarketsCategorizedAndSorted[oldEvaluation.marketStatus][oldEvaluation.profitabilityIndex].isEmpty())
            allMarketsCategorizedAndSorted[oldEvaluation.marketStatus].remove(oldEvaluation.profitabilityIndex);
    }
    evaluations[pair.baseCurrency] = newEvaluation;
    allMarketsCategorizedAndSorted[newEvaluation.marketStatus][newEvaluation.profitabilityIndex].insert(pair.baseCurrency);
    double availableQuantity = m_balanceManager.availableQuantity(pair.baseCurrency);
    onBalanceAvailableChanged(pair.baseCurrency, availableQuantity);
}

void SpotMarketManager::onBalanceAvailableChanged(Currency changedCurrency, double newQuantity)
{
    if(qFuzzyCompare(newQuantity, 0) || newQuantity < 0)
        return;
    if(changedCurrency.type == CoinType::StableCoin)
    {
        auto i = allMarketsCategorizedAndSorted[MarketStatus::Rising].cend(), begin = allMarketsCategorizedAndSorted[MarketStatus::Rising].cbegin();
        if(i != begin)
        {
            do {
                --i;
                const auto &profitabilityIndex = i.key();
                const auto &currencies = i.value();
                attemptInvestment(currencies, changedCurrency, newQuantity);
            } while (i != begin);
        }
    }
    else
    {
        const auto &currentEvaluation = evaluations[changedCurrency];
        if(currentEvaluation.marketStatus == MarketStatus::Rising)
        {
            auto i = allMarketsCategorizedAndSorted[MarketStatus::Rising].cend(), begin = allMarketsCategorizedAndSorted[MarketStatus::Rising].cbegin();
            if(i != begin)
            {
                do {
                    --i;
                    const auto &profitabilityIndex = i.key();
                    if((profitabilityIndex-currentEvaluation.profitabilityIndex)/currentEvaluation.profitabilityIndex < m_switchThreshold)
                        return;
                    const auto &currencies = i.value();
                    attemptInvestment(currencies, changedCurrency, newQuantity);
                } while (i != begin);
            }
        }
        else
        {
            auto i = allMarketsCategorizedAndSorted[MarketStatus::Rising].cend(), begin = allMarketsCategorizedAndSorted[MarketStatus::Rising].cbegin();
            if(i != begin)
            {
                do {
                    --i;
                    const auto &profitabilityIndex = i.key();
                    const auto &currencies = i.value();
                    attemptInvestment(currencies, changedCurrency, newQuantity);
                } while (i != begin);
            }
        }
    }
}

void SpotMarketManager::onPriceAdded(const TradingPair &pair)
{
    if(pair.quoteCurrency == m_referenceCurrency)
    {
        double availableBaseQuantity = m_balanceManager.availableQuantity(pair.baseCurrency);
        onBalanceAvailableChanged(pair.baseCurrency, availableBaseQuantity);
    }
}

void SpotMarketManager::attemptInvestment(const QSet<Currency> &baseCurrencies, const Currency &quoteCurrency, double &quoteQuantity)
{
    auto invest = [&](const Currency &baseCurrency, double amount) -> bool {
        // if(m_balanceManager.hasPrice(baseCurrency, quoteCurrency))
        //     emit createMarketBuyOrder(TradingPair {baseCurrency, quoteCurrency}, amount);
        // else if(m_balanceManager.hasPrice(quoteCurrency, m_referenceCurrency))
        //     emit createMarketSellOrder(TradingPair {quoteCurrency, m_referenceCurrency}, amount);
        // else
        //     return false;
        return true;
    };
    for(const auto &baseCurrency : std::as_const(baseCurrencies))
    {
        // if(m_balanceManager.isInvestLimited(baseCurrency))
        // {
        //     double investLimit = m_balanceManager.investLimit(quoteCurrency, baseCurrency);
        //     double investedAmount = m_balanceManager.investedQuantity(baseCurrency) * m_balanceManager.price(baseCurrency, quoteCurrency);
        //     if(investedAmount > microBalanceRegulatorCoefficient * investLimit)
        //         continue;
        //     double permittableQuoteInvest = investLimit - investedAmount;
        //     if(quoteQuantity > permittableQuoteInvest)
        //     {
        //         if(!invest(baseCurrency, permittableQuoteInvest))
        //             return;
        //         quoteQuantity -= permittableQuoteInvest;
        //     }
        //     else
        //     {
        //         invest(baseCurrency, quoteQuantity);
        //         return;
        //     }
        // }
        // else
        // {
        //     invest(baseCurrency, quoteQuantity);
        //     return;
        // }
    }
}
