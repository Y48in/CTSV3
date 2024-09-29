#ifndef ITRADEMODULE_H
#define ITRADEMODULE_H

#include "NewTradeReport.h"

class ITradeModule
{
public:
    virtual ~ITradeModule(){}

    virtual void onNewTrade(QSharedPointer<NewTradeReport> newTrade) = 0;
};

#endif // ITRADEMODULE_H
