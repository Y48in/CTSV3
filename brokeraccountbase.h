#ifndef BROKERACCOUNTBASE_H
#define BROKERACCOUNTBASE_H

#include <QObject>
#include <QWeakPointer>
#include <QMap>
#include <QMutableMapIterator>
#include <QHash>
#include <QSharedPointer>
#include <QList>
#include <QSet>

#include "BrokerAccountCredentials.h"
#include "BrokerType.h"
#include "BrokerEnvironment.h"
#include "MarketType.h"
#include "TradingPair.h"
#include "MarketEvaluation.h"
#include "IBroker.h"
#include "spotbalancemanager.h"

class BrokerAccountBase : public QObject
{
    Q_OBJECT
public:
    explicit BrokerAccountBase(QObject *parent = nullptr);
    virtual ~BrokerAccountBase() {}

    BrokerAccountCredentials credentials() const;
    void setCredentials(const BrokerAccountCredentials &newCredentials);

    BrokerType::BrokerTypeEnum brokerType() const;
    void setBrokerType(const BrokerType::BrokerTypeEnum &newBrokerType);

    BrokerEnvironment::BrokerEnvironmentEnum environment() const;
    void setEnvironment(const BrokerEnvironment::BrokerEnvironmentEnum &newEnvironment);

    double switchThreshold() const;
    void setSwitchThreshold(double newSwitchThreshold);

    void setBrokerObject(QSharedPointer<IBroker> brokerSptr);

    void onMarketPairEvaluationSet(MarketType::MarketTypeEnum market, TradingPair pair, MarketEvaluation evaluation);
    void onBalanceChanged(MarketType::MarketTypeEnum market, Currency currency, double freeQuantity, double lockedQuantity);

signals:
    void investSpotSignal(TradingPair pair, double quoteQuantity);
    void pullOutSpotSignal(TradingPair pair);

protected:
    QWeakPointer<IBroker> broker;
    double m_switchThreshold {0.1};

private:
    BrokerAccountCredentials m_credentials;
    BrokerType::BrokerTypeEnum m_brokerType;
    BrokerEnvironment::BrokerEnvironmentEnum m_environment;
    // --------------------------------------------------------------------------------------------------------------------------------------------------------------------------
    Currency m_referenceCurrency {CurrencyName::USDT};
    double m_minTradeAmountInReferenceCurrency {0.01};
    // first Currency key is the quote currency (which in our case only USDT is accepted in our trades. This data type is written like this to accomodate for later needs)
    // second Currency key is base currency, which can be anything
    QHash<MarketType::MarketTypeEnum, QHash<Currency, QHash<Currency, MarketEvaluation> > > evaluations;
    QHash<MarketType::MarketTypeEnum, QHash<Currency, QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QSet<Currency> > > > > allMarketsCategorizedAndSorted;

    // key: base currency, value: quote currencies
    // the only use for this is filling spotInvestableMarkets with tradeable quote currencies upon un-saturating a currency
    QHash<Currency, QSet<Currency> > tradeablePairs;
    // key: base currency
    // value: different quote currencies used to invest
    QHash<Currency, QSet<Currency> > spotInvestedMarkets;
    QHash<Currency, QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QSet<Currency> > > > spotInvestedMarketsCategorizedAndSorted;
    QHash<Currency, QSet<Currency> > spotInvestableMarkets;
    QHash<Currency, QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QSet<Currency> > > > spotInvestableMarketsCategorizedAndSorted;
    // markets that have hit their limit of investing are listed here
    QSet<Currency> spotSaturatedMarketsSet;
    void spotCheckSwitchOpportunitiesAsHigh(const Currency &basisQuoteCurrency, const Currency &changedBaseCurrency, const MarketEvaluation &oldEvaluation, const MarketEvaluation &newEvaluation);
    void spotCheckSwitchOpportunitiesAsLow(const Currency &basisQuoteCurrency, const Currency &changedBaseCurrency, const MarketEvaluation &oldEvaluation, const MarketEvaluation &newEvaluation);
    void spotInvestInMarket(const Currency &quoteCurrency, const Currency &baseCurrency);
    void spotPullOutFromMarket(const Currency &quoteCurrency, const Currency &baseCurrency);
    SpotBalanceManager spotBalanceManager;
};

#endif // BROKERACCOUNTBASE_H
