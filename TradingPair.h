#ifndef TradingPair_H
#define TradingPair_H

#include "Currency.h"
#include <QString>
#include <QHash>

struct TradingPair {
    TradingPair() = default;
    TradingPair(Currency baseCurrency, Currency quoteCurrency)
        : baseCurrency(baseCurrency)
        , quoteCurrency(quoteCurrency)
    {}
    Currency baseCurrency; // e.g. BTC
    Currency quoteCurrency; // e.g. USDT

    QString toString() const
    {
        return QStringLiteral("%1-%2").arg(baseCurrency.nameString, quoteCurrency.nameString);
    }
};

inline bool operator==(const TradingPair &first, const TradingPair &second)
{
    return first.baseCurrency == second.baseCurrency
           && first.quoteCurrency == second.quoteCurrency;
}

inline size_t qHash(const TradingPair &key, size_t seed = 0)
{
    return qHashMulti(seed, key.baseCurrency, key.quoteCurrency);
}


#endif // TradingPair_H
