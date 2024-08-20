#ifndef STRATEGYMODULEBASE_H
#define STRATEGYMODULEBASE_H

#include "BrokerType.h"
#include "BrokerEnvironment.h"
#include "MarketType.h"
#include "TradingPair.h"

class StrategyModuleBase
{
public:
    StrategyModuleBase();

    BrokerType::BrokerTypeEnum brokerType() const;
    void setBrokerType(const BrokerType::BrokerTypeEnum &newBrokerType);

    BrokerEnvironment::BrokerEnvironmentEnum environment() const;
    void setEnvironment(const BrokerEnvironment::BrokerEnvironmentEnum &newEnvironment);

    MarketType::MarketTypeEnum marketType() const;
    void setMarketType(const MarketType::MarketTypeEnum &newMarketType);

    TradingPair tradingPair() const;
    void setTradingPair(const TradingPair &newTradingPair);

private:
    BrokerType::BrokerTypeEnum m_brokerType;
    BrokerEnvironment::BrokerEnvironmentEnum m_environment;
    MarketType::MarketTypeEnum m_marketType;
    TradingPair m_tradingPair;
};

#endif // STRATEGYMODULEBASE_H
