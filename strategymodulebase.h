#ifndef STRATEGYMODULEBASE_H
#define STRATEGYMODULEBASE_H

#include <QObject>

#include "MarketEvaluation.h"

class StrategyModuleBase : public QObject
{
    Q_OBJECT
public:
    explicit StrategyModuleBase(QObject *parent);
    virtual ~StrategyModuleBase(){}

signals:
    void newEvaluation(MarketEvaluation evaluation);

private:
};
Q_DECLARE_INTERFACE(StrategyModuleBase, "StrategyModuleBase")

#endif // STRATEGYMODULEBASE_H
