#include "strategymodulebase.h"

StrategyModuleBase::StrategyModuleBase() {}

BrokerType::BrokerTypeEnum StrategyModuleBase::brokerType() const
{
    return m_brokerType;
}

void StrategyModuleBase::setBrokerType(const BrokerType::BrokerTypeEnum &newBrokerType)
{
    m_brokerType = newBrokerType;
}

BrokerEnvironment::BrokerEnvironmentEnum StrategyModuleBase::environment() const
{
    return m_environment;
}

void StrategyModuleBase::setEnvironment(const BrokerEnvironment::BrokerEnvironmentEnum &newEnvironment)
{
    m_environment = newEnvironment;
}

MarketType::MarketTypeEnum StrategyModuleBase::marketType() const
{
    return m_marketType;
}

void StrategyModuleBase::setMarketType(const MarketType::MarketTypeEnum &newMarketType)
{
    m_marketType = newMarketType;
}

TradingPair StrategyModuleBase::tradingPair() const
{
    return m_tradingPair;
}

void StrategyModuleBase::setTradingPair(const TradingPair &newTradingPair)
{
    m_tradingPair = newTradingPair;
}
