#include "planexecutiondetails.h"

PlanExecutionDetails::PlanExecutionDetails(QObject *parent)
    : QObject{parent}
{}

void PlanExecutionDetails::handleInvestSignal(double investableBalanceRateToUse, QDateTime time, double price)
{
    m_simpleTradeDetailsList.append(SimpleTradeDetails {time, OrderSide::Buy, investableBalanceRateToUse, price});
}

void PlanExecutionDetails::handlePulloutSignal(double availableAssetBalanceRateToSell, QDateTime time, double price)
{
    m_simpleTradeDetailsList.append(SimpleTradeDetails {time, OrderSide::Sell, availableAssetBalanceRateToSell, price});
}

QDateTime PlanExecutionDetails::creationTime() const
{
    return m_creationTime;
}

void PlanExecutionDetails::setCreationTime(const QDateTime &newCreationTime)
{
    m_creationTime = newCreationTime;
}

QList<PlanExecutionDetails::SimpleTradeDetails> PlanExecutionDetails::simpleTradeDetailsList() const
{
    return m_simpleTradeDetailsList;
}

void PlanExecutionDetails::setPlanCompletionType(PlanCompletionType::PlanCompletionTypeEnum newPlanCompletionType)
{
    m_planCompletionType = newPlanCompletionType;
}

bool PlanExecutionDetails::isCompleted() const
{
    return m_isCompleted;
}

void PlanExecutionDetails::setIsCompleted(bool newIsCompleted)
{
    m_isCompleted = newIsCompleted;
}

QDateTime PlanExecutionDetails::completionTime() const
{
    return m_completionTime;
}

void PlanExecutionDetails::setCompletionTime(const QDateTime &newCompletionTime)
{
    m_completionTime = newCompletionTime;
}

PlanCompletionType::PlanCompletionTypeEnum PlanExecutionDetails::planCompletionType() const
{
    return m_planCompletionType;
}

qreal PlanExecutionDetails::balanceChangePercent() const
{
    return m_balanceChangePercent;
}

void PlanExecutionDetails::setBalanceChangePercent(qreal newBalanceChangePercent)
{
    m_balanceChangePercent = newBalanceChangePercent;
}
