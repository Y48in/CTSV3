#include "spotmarketmanager.h"

SpotMarketManager::SpotMarketManager(SpotBalanceManager &balanceManager, QObject *parent)
    : QObject{parent}
    , m_balanceManager(balanceManager)
{
}

void SpotMarketManager::setBroker(QSharedPointer<IBroker> newBroker)
{
    m_broker = newBroker;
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
    if(pair.quoteCurrency.type != CoinType::StableCoin)
        return;

    if(evaluations.contains(pair.baseCurrency))
    {
        const auto &oldEvaluation = evaluations[pair.baseCurrency];
        allMarketsCategorizedAndSorted[oldEvaluation.marketStatus][oldEvaluation.profitabilityIndex].remove(pair.baseCurrency);
        if(allMarketsCategorizedAndSorted[oldEvaluation.marketStatus][oldEvaluation.profitabilityIndex].isEmpty())
            allMarketsCategorizedAndSorted[oldEvaluation.marketStatus].remove(oldEvaluation.profitabilityIndex);
    }
    else
    {
        if(newEvaluation.marketStatus)
    }
    evaluations[pair.baseCurrency] = newEvaluation;
    allMarketsCategorizedAndSorted[newEvaluation.marketStatus][newEvaluation.profitabilityIndex].insert(pair.baseCurrency);
}

void SpotMarketManager::onBalanceAvailableChanged(Currency changedCurrency, double quantity)
{
    if(changedCurrency.type == CoinType::StableCoin)
    {
        QMapIterator<ReliableDouble, QSet<Currency> > i(allMarketsCategorizedAndSorted[MarketStatus::Rising]);
        i.toBack();
        while(i.hasPrevious()) {
            i.previous();
            const auto &profitabilityIndex = i.key();
            const auto &currencies = i.value();
            for(const auto &baseCurrency : std::as_const(currencies))
            {
                if(m_balanceManager.isInvestLimited(baseCurrency))
                {
                    double investLimit = m_balanceManager.investLimit(changedCurrency, baseCurrency);
                    double investedAmount = m_balanceManager.investedQuantity(baseCurrency) * m_balanceManager.price(baseCurrency, changedCurrency);
                    if(investedAmount > microBalanceRegulatorCoefficient * investLimit)
                        continue;
                    double permittableInvestAmount = investLimit - investedAmount;
                    if(quantity > permittableInvestAmount)
                    {
                        if(quoteToTradeableBases[changedCurrency].contains(baseCurrency))
                            emit createMarketBuyOrder(TradingPair {baseCurrency, changedCurrency}, permittableInvestAmount);
                        else
                            emit createMarketSellOrder(TradingPair {changedCurrency, m_referenceCurrency}, permittableInvestAmount);
                        quantity -= permittableInvestAmount;
                    }
                    else
                    {
                        if(quoteToTradeableBases[changedCurrency].contains(baseCurrency))
                            emit createMarketBuyOrder(TradingPair {baseCurrency, changedCurrency}, quantity);
                        else
                            emit createMarketSellOrder(TradingPair {changedCurrency, m_referenceCurrency}, quantity);
                        return;
                    }
                }
                else
                {
                    if(quoteToTradeableBases[changedCurrency].contains(baseCurrency))
                        emit createMarketBuyOrder(TradingPair {baseCurrency, changedCurrency}, quantity);
                    else
                        emit createMarketSellOrder(TradingPair {changedCurrency, m_referenceCurrency}, quantity);
                }
            }
        }
    }
    else
    {
        const auto &currentEvaluation = evaluations[changedCurrency];
        if(currentEvaluation.marketStatus == MarketStatus::Rising)
        {
            QMapIterator<ReliableDouble, QSet<Currency> > i(allMarketsCategorizedAndSorted[MarketStatus::Rising]);
            i.toBack();
            while(i.hasPrevious()) {
                i.previous();
                const auto &profitabilityIndex = i.key();
                if((profitabilityIndex-currentEvaluation.profitabilityIndex)/currentEvaluation.profitabilityIndex < m_switchThreshold)
                    return;
                const auto &currencies = i.value();
                for(const auto &baseCurrency : std::as_const(currencies))
                {
                    if(m_balanceManager.isInvestLimited(baseCurrency))
                    {
                        double investLimit = m_balanceManager.investLimit(changedCurrency, baseCurrency);
                        double investedAmount = m_balanceManager.investedQuantity(baseCurrency) * m_balanceManager.price(baseCurrency, changedCurrency);
                        if(investedAmount > microBalanceRegulatorCoefficient * investLimit)
                            continue;
                        double permittableInvestAmount = investLimit - investedAmount;
                        if(quantity > permittableInvestAmount)
                        {
                            emit createMarketBuyOrder(TradingPair {baseCurrency, changedCurrency}, permittableInvestAmount);
                            quantity -= permittableInvestAmount;
                        }
                        else
                        {
                            emit createMarketBuyOrder(TradingPair {baseCurrency, changedCurrency}, quantity);
                            return;
                        }
                    }
                    else
                    {
                        emit createMarketBuyOrder(TradingPair {baseCurrency, changedCurrency}, quantity);
                    }
                }
            }
        }
        else
        {
            emit createMarketSellOrder(TradingPair {changedCurrency, m_referenceCurrency}, quantity);
        }
    }
}
