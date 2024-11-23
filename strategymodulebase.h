#ifndef STRATEGYMODULEBASE_H
#define STRATEGYMODULEBASE_H

#include <QObject>
#include <QSharedPointer>
#include <QDateTime>

#include "IBroker.h"
#include "profitplan.h"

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
    void setCustomDateTime(QSharedPointer<QDateTime> customDateTime);
    // strategies that drive from this must emit this signal themselves whenever their initialization is completed
    bool isInitialized();

signals:
    void newProfitPlan(QSharedPointer<ProfitPlan> profitPlan);
    // NOTE: if upon initialization, you have a profitplan ready, only emit this AFTER emitting newProfitPlan, so that the profitPlan would hold the assets already in the account and prevent the initialization from selling any pair that doesn't have a strategy
    void initialized();

protected:
    QSharedPointer<IBroker> m_broker;
    BrokerEnvironment::BrokerEnvironmentEnum m_environment;
    MarketType::MarketTypeEnum m_market;
    TradingPair m_pair;
    QSharedPointer<QDateTime> m_customDateTime;

private slots:
    void onInitialized();

private:
    bool m_isInitialized {false};
};

#endif // STRATEGYMODULEBASE_H
