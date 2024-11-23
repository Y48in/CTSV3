#ifndef PLANEXECUTIONDETAILS_H
#define PLANEXECUTIONDETAILS_H

#include <QObject>
#include <QQmlEngine>
#include <QDateTime>
#include <QtGlobal>

#include "OrderSide.h"

class PlanCompletionType : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("")
public:
    enum PlanCompletionTypeEnum {
        TakeProfitReached,
        StopLossReached,
        PulledOutManually
    };
    Q_ENUM(PlanCompletionTypeEnum)
};

class PlanExecutionDetails : public QObject
{
    Q_OBJECT
    QML_ANONYMOUS
public:
    explicit PlanExecutionDetails(QObject *parent = nullptr);
    struct SimpleTradeDetails
    {
        QDateTime time;
        OrderSide::OrderSideEnum side;
        double rateToUse;
        double price;
    };

    void handleInvestSignal(double investableBalanceRateToUse, QDateTime time, double price);
    void handlePulloutSignal(double availableAssetBalanceRateToSell, QDateTime time, double price);

    QDateTime creationTime() const;
    void setCreationTime(const QDateTime &newCreationTime);

    QList<SimpleTradeDetails> simpleTradeDetailsList() const;

    bool isCompleted() const;
    void setIsCompleted(bool newIsCompleted);

    QDateTime completionTime() const;
    void setCompletionTime(const QDateTime &newCompletionTime);

    PlanCompletionType::PlanCompletionTypeEnum planCompletionType() const;
    void setPlanCompletionType(PlanCompletionType::PlanCompletionTypeEnum newPlanCompletionType);

    qreal balanceChangePercent() const;
    void setBalanceChangePercent(qreal newBalanceChangePercent);

signals:

private:
    QDateTime m_creationTime;
    QList<SimpleTradeDetails> m_simpleTradeDetailsList;
    bool m_isCompleted {false};
    QDateTime m_completionTime;
    PlanCompletionType::PlanCompletionTypeEnum m_planCompletionType;
    // profit/loss percent
    qreal m_balanceChangePercent {0};
};

#endif // PLANEXECUTIONDETAILS_H
