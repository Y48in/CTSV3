#ifndef MARKETEVALUATION_H
#define MARKETEVALUATION_H

#include "MarketStatus.h"
#include "ReliableDouble.h"

struct MarketEvaluation
{
    MarketStatus::MarketStatusEnum marketStatus;
    ReliableDouble profitabilityIndex;
};

#endif // MARKETEVALUATION_H
