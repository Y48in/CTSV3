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

quint32 ProfitPlan::priority() const
{
    return m_priority;
}

void ProfitPlan::setPriority(quint32 newPriority)
{
    if(m_priority == newPriority)
        return;
    auto oldPriority = m_priority;
    m_priority = newPriority;
    emit priorityChanged(oldPriority, m_priority);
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
