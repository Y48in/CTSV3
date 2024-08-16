#ifndef TRADEREPORT_H
#define TRADEREPORT_H

#include <QtGlobal>
#include "BrokerEnvironment.h"
#include "MarketType.h"
#include "TradingPair.h"
#include "OrderSide.h"

struct TradeReport
{
    BrokerEnvironment::BrokerEnvironmentEnum environment;
    MarketType::MarketTypeEnum market;
    TradingPair tradingPair;
    double price;
    double volume;
    OrderSide::OrderSideEnum takerSide;
};

#endif // TRADEREPORT_H
