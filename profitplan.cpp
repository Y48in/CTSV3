#include "profitplan.h"

ProfitPlan::ProfitPlan(QObject *parent)
    : QObject{parent}
{}

MarketStatus::MarketStatusEnum ProfitPlan::marketStatus() const
{
    return m_marketStatus;
}

void ProfitPlan::setMarketStatus(const MarketStatus::MarketStatusEnum &newMarketStatus)
{
    m_marketStatus = newMarketStatus;
}

ReliableDouble ProfitPlan::profitabilityIndex() const
{
    return m_profitabilityIndex;
}

void ProfitPlan::setProfitabilityIndex(const ReliableDouble &newProfitabilityIndex)
{
    if(m_profitabilityIndex == newProfitabilityIndex)
        return;
    auto oldProfitabilityIndex = m_profitabilityIndex;
    m_profitabilityIndex = newProfitabilityIndex;
    emit profitabilityIndexChanged(oldProfitabilityIndex, m_profitabilityIndex);
}

void ProfitPlan::finish()
{
    emit planFinished();
}

void ProfitPlan::invest(double investableBalanceRateToUse)
{
    investableBalanceRateToUse = std::min(investableBalanceRateToUse, 1.0 - m_currentTotalInvestmentRate);
    if(qFuzzyCompare(investableBalanceRateToUse, 0) || investableBalanceRateToUse <= 0)
        return;
    m_currentTotalInvestmentRate += investableBalanceRateToUse;
    emit investSignal(investableBalanceRateToUse);
}

void ProfitPlan::pullOut(double availableAssetBalanceRateToSell)
{
    availableAssetBalanceRateToSell = std::min(availableAssetBalanceRateToSell, m_currentTotalInvestmentRate - 0);
    if(qFuzzyCompare(availableAssetBalanceRateToSell, 0) || availableAssetBalanceRateToSell <= 0)
        return;
    m_currentTotalInvestmentRate -= availableAssetBalanceRateToSell;
    emit pullOutSignal(availableAssetBalanceRateToSell);
}

bool ProfitPlan::investOpportunityOpen() const
{
    return m_investOpportunityOpen;
}

void ProfitPlan::setInvestOpportunityOpen(bool newInvestOpportunityOpen)
{
    if(m_investOpportunityOpen == newInvestOpportunityOpen)
        return;
    m_investOpportunityOpen = newInvestOpportunityOpen;
    emit investOpportunityOpenChanged(m_investOpportunityOpen);
}

double ProfitPlan::currentTotalInvestmentRate() const
{
    return m_currentTotalInvestmentRate;
}

double ProfitPlan::currentPriceBeforeCommands() const
{
    return m_currentPriceBeforeCommands;
}

void ProfitPlan::setCurrentPriceBeforeCommands(double currentPrice)
{
    m_currentPriceBeforeCommands = currentPrice;
}

QDateTime ProfitPlan::currentTimeBeforeCommands() const
{
    return m_currentTimeBeforeCommands;
}

void ProfitPlan::setCurrentTimeBeforeCommands(const QDateTime &newCurrentTimeBeforeCommands)
{
    m_currentTimeBeforeCommands = newCurrentTimeBeforeCommands;
}
