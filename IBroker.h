#ifndef IBROKER_H
#define IBROKER_H

#include <QObject>

#include "BrokerType.h"
#include "BrokerEnvironment.h"
#include "MarketType.h"
#include "BrokerAccountCredentials.h"
#include "Currency.h"
#include "CandleData.h"
#include "NewTradeReport.h"
#include "CandleID.h"
#include "CurrencyBalanceStatus.h"

class IBroker : public QObject
{
    Q_OBJECT
public:
    explicit IBroker(QObject *parent = nullptr)
        : QObject{parent}
    {}
    virtual ~IBroker(){}

    virtual BrokerType::BrokerTypeEnum brokerType() const = 0;
    // virtual void requestLatestCandleData(QObject *recipientContext, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID, quint32 limit) = 0;
    virtual void requestCandleData(QObject *recipientContext, BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID, QDateTime startTime, QDateTime endTime, quint32 limit) = 0;
    virtual quint32 candleDataRequestBatchMax(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market) = 0;
    virtual double takerFee(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market) = 0;

    // virtual QSet<TradingPair> tradeablePairs(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market) = 0;
    // virtual double minTradeabeBaseQuantity(const Currency &baseCurrency, const Currency &quoteCurrency) const = 0;

signals:
    void tradeablePairsUpdated(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, QSet<TradingPair> newTradeablePairs);
    void spotBalanceChanged(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, Currency currency, SpotCurrencyBalanceStatus balance);
    void spotBalancesFetched(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, QHash<Currency, SpotCurrencyBalanceStatus> balances);
    void newCandle(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID, QSharedPointer<CandleData> newCandleDataReport);
    void newTrade(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair, QSharedPointer<NewTradeReport> newTradeReport);

public slots:
    virtual void openPrivateStream(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, MarketType::MarketTypeEnum market) = 0;
    virtual void getPairInfos(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market) = 0;
    virtual void subscribeTrades(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair) = 0;
    virtual void unSubscribeTrades(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, TradingPair pair) = 0;
    virtual void subscribeCandles(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID) = 0;
    virtual void unSubscribeCandles(BrokerEnvironment::BrokerEnvironmentEnum environment, MarketType::MarketTypeEnum market, CandleID candleID) = 0;

    virtual void fetchAllBalances(BrokerEnvironment::BrokerEnvironmentEnum environment, BrokerAccountCredentials credentials, MarketType::MarketTypeEnum market) = 0;
};

#endif // IBROKER_H
