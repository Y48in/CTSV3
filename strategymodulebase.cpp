#include "strategymodulebase.h"

StrategyModuleBase::StrategyModuleBase(QObject *parent)
    : QObject{parent}
{
    QObject::connect(this, &StrategyModuleBase::initialized, this, &StrategyModuleBase::onInitialized);
}

void StrategyModuleBase::setBroker(QSharedPointer<IBroker> broker)
{
    m_broker = broker;
}

void StrategyModuleBase::setEnvironment(BrokerEnvironment::BrokerEnvironmentEnum environment)
{
    m_environment = environment;
}

void StrategyModuleBase::setMarket(MarketType::MarketTypeEnum market)
{
    m_market = market;
}

void StrategyModuleBase::setPair(TradingPair pair)
{
    m_pair = pair;
}

void StrategyModuleBase::setCustomDateTime(QSharedPointer<QDateTime> customDateTime)
{
    m_customDateTime = customDateTime;
}

bool StrategyModuleBase::isInitialized()
{
    return m_isInitialized;
}

void StrategyModuleBase::onInitialized()
{
    m_isInitialized = true;
}
