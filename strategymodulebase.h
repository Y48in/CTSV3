#ifndef STRATEGYMODULEBASE_H
#define STRATEGYMODULEBASE_H

#include <QObject>

#include "IBroker.h"
#include "profitplan.h"

class StrategyModuleBase : public QObject
{
    Q_OBJECT
public:
    explicit StrategyModuleBase(QObject *parent);
    virtual ~StrategyModuleBase(){}
    virtual void setBroker(QSharedPointer<IBroker> broker) = 0;

signals:
    void newProfitPlan(QSharedPointer<ProfitPlan> profitPlan);

private:
};

#endif // STRATEGYMODULEBASE_H
