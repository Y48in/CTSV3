#ifndef NEWTRADEREPORT_H
#define NEWTRADEREPORT_H

#include <QDateTime>

#include "OrderSide.h"

struct NewTradeReport
{
    QDateTime time;
    double price;
    double volume;
    OrderSide::OrderSideEnum takerSide;
};

#endif // NEWTRADEREPORT_H
