#ifndef NEWTRADEREPORT_H
#define NEWTRADEREPORT_H

#include "TradingPair.h"
#include "OrderSide.h"

struct NewTradeReport
{
    TradingPair tradingPair;
    double price;
    double volume;
    OrderSide::OrderSideEnum takerSide;
};

#endif // NEWTRADEREPORT_H
