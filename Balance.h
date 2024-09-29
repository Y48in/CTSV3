#ifndef BALANCE_H
#define BALANCE_H

#include <QHash>
#include <QtGlobal>
#include <QSet>
#include <QString>
#include "Currency.h"

struct Balance
{
    double initialInvestmentQuantity {0};
    double initialInvestmentValue {0}; // quantity * price of this currency in reference currency
    double freeQuantityReportedByExchange {0};
    double blockedQuantityReportedByExchange {0};

    double pendingWithdraw {0};
    QSet<QString> pendingWithdrawTransactions;

    double pendingDeposit {0};
    QSet<QString> pendingDepositTransactions;

    // either block for others (limit orders) or immediate use (market orders)
    double thisPendingAsQuote {0};
    QHash<Currency, QSet<QString> > thisPendingAsQuoteTransactions;

    double blockedAsQuote {0};
    QHash<Currency, QSet<QString> > thisBlockedAsQuoteForTheseCurrenciesTransactions;

    // other currencies blocked for this
    QHash<Currency, QSet<QString> > blockedQuoteCurrenciesForThisTransactions;
    // other currencies pending to be blocked/consumed to buy this currency
    // key: quote currency being used to buy this balance (either being blocked for a limit order or consumed for a market order)
    // value: set of transaction IDs that are involved
    QHash<Currency, QSet<QString> > pendingQuoteCurrenciesAsQuoteForThisTransactions;

    QSet<QString> relatedTransactions;
};

#endif // BALANCE_H
