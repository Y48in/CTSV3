#ifndef CURRENCYBALANCESTATUS_H
#define CURRENCYBALANCESTATUS_H

#include "Currency.h"

struct CurrencyBalanceStatus {
    Currency currency;
    double free {0};
    double blocked {0};
};

#endif // CURRENCYBALANCESTATUS_H
