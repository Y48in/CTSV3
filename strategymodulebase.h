#ifndef STRATEGYMODULEBASE_H
#define STRATEGYMODULEBASE_H

#include <QObject>
#include <QSharedPointer>

#include "IBroker.h"
#include "profitplan.h"
#include "TimeFrame.h"

class StrategyModuleBase : public QObject
{
    Q_OBJECT
public:
    explicit StrategyModuleBase(QObject *parent);
    virtual ~StrategyModuleBase(){}
    void setBroker(QSharedPointer<IBroker> broker);
    void setEnvironment(BrokerEnvironment::BrokerEnvironmentEnum environment);
    void setMarket(MarketType::MarketTypeEnum market);
    void setPair(TradingPair pair);

signals:
    void newProfitPlan(QSharedPointer<ProfitPlan> profitPlan);

protected:
    QSharedPointer<IBroker> m_broker;
    BrokerEnvironment::BrokerEnvironmentEnum m_environment;
    MarketType::MarketTypeEnum m_market;
    TradingPair m_pair;

private:
};

#endif // STRATEGYMODULEBASE_H
