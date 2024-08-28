#ifndef BINGXBROKERACCOUNT_H
#define BINGXBROKERACCOUNT_H

#include <QObject>
#include <QWeakPointer>
#include <QMap>
#include <QHash>
#include <QSharedPointer>

#include "brokeraccountbase.h"
#include "bingx.h"

class BingXBrokerAccount : public QObject, public BrokerAccountBase
{
    Q_OBJECT
public:
    explicit BingXBrokerAccount(QObject *parent = nullptr);

    void setBrokerObject(QSharedPointer<IBroker> brokerSptr);
    void onMarketPairEvaluationSet(MarketType::MarketTypeEnum market, TradingPair pair, MarketEvaluation evaluation);
    void onBalanceChanged(MarketType::MarketTypeEnum market, Currency currency, double freeQuantity, double lockedQuantity);
    // react to

signals:

private:
    Currency m_referenceCurrency {CurrencyName::USDT};
    QWeakPointer<BingX> bingX;
    // first Currency key is the quote currency (which in out case only USDT is accepted in our trades. This data type is written like this to accomodate for later needs)
    // second Currency key is base currency, which can be anything
    QHash<MarketType::MarketTypeEnum, QHash<Currency, QHash<Currency, MarketEvaluation> > > evaluations;
    QHash<MarketType::MarketTypeEnum, QHash<Currency, QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QHash<Currency, MarketEvaluation> > > > > categorizedAndSortedEvaluations;
};

#endif // BINGXBROKERACCOUNT_H
