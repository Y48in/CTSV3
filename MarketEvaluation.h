#ifndef MARKETEVALUATION_H
#define MARKETEVALUATION_H

#include "MarketStatus.h"
#include "ReliableDouble.h"

struct MarketEvaluation
{
    quint32 priority {1};
    MarketStatus::MarketStatusEnum marketStatus;
    ReliableDouble profitabilityIndex;
    bool investOpportunityOpen;

    bool operator==(const MarketEvaluation &other) const
    {
        return marketStatus == other.marketStatus
               && investOpportunityOpen == other.investOpportunityOpen
               && profitabilityIndex == other.profitabilityIndex;
    }
};

#endif // MARKETEVALUATION_H
