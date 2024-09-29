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

void ProfitPlan::buyAsset(double investableBalanceRateToUse)
{
    emit buyAssetSignal(investableBalanceRateToUse);
}

void ProfitPlan::sellAsset(double availableAssetBalanceRateToSell)
{
    emit sellAssetSignal(availableAssetBalanceRateToSell);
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
