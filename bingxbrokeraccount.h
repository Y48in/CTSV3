#ifndef BINGXBROKERACCOUNT_H
#define BINGXBROKERACCOUNT_H

#include <QObject>
#include <QWeakPointer>

#include "brokeraccountbase.h"
#include "bingx.h"

class BingXBrokerAccount : public QObject, public BrokerAccountBase
{
    Q_OBJECT
public:
    explicit BingXBrokerAccount(QObject *parent = nullptr);

    void setBrokerObject(QSharedPointer<IBroker> brokerSptr);
    void onMarketPairEvaluationSet(MarketType::MarketTypeEnum market, TradingPair pair, MarketEvaluation evaluation);

signals:

private:
    QWeakPointer<BingX> bingX;
};

#endif // BINGXBROKERACCOUNT_H
