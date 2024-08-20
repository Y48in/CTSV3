#ifndef NEWTRADEREPORT_H
#define NEWTRADEREPORT_H

#include "OrderSide.h"

struct NewTradeReport
{
    double price;
    double volume;
    OrderSide::OrderSideEnum takerSide;
};

#endif // NEWTRADEREPORT_H
