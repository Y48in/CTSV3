#ifndef SPOTMARKETMANAGER_H
#define SPOTMARKETMANAGER_H

#include <QObject>
#include <QWeakPointer>

#include "IBroker.h"
#include "TradingPair.h"
#include "MarketEvaluation.h"
#include "spotbalancemanager.h"

class SpotMarketManager : public QObject
{
    Q_OBJECT
public:
    explicit SpotMarketManager(SpotBalanceManager &spotBalanceManager, QObject *parent = nullptr);

    void setBroker(QSharedPointer<IBroker> newBroker);

    double switchThreshold() const;
    void setSwitchThreshold(double newSwitchThreshold);

    void onMarketPairEvaluationSet(TradingPair pair, MarketEvaluation evaluation);
    // TODO: should react to all aspects of Balance changes

signals:
    // places market buy orders
    void createMarketBuyOrder(TradingPair pair, double quoteQuantity);
    void createMarketSellOrder(TradingPair pair, double quoteQuantity);
    // cancels stop loss orders and whatever orders that caused this currency to be blocked for other currencies
    void pullOut(Currency currency);

private:
    QWeakPointer<IBroker> m_broker;
    SpotBalanceManager &balanceManager;
    // amount of difference in profitability, normalized to the lower profitability. when the normalized difference exceeds this amount, we will pull out from the lower market and invest in the higher market (switch)
    // e.g.: 0.2 equals 20% difference
    double m_switchThreshold {0.2};
    Currency m_referenceCurrency {CurrencyName::USDT};
    double m_minTradeAmountInReferenceCurrency {0.01};
    // first Currency key is the quote currency (which in our case only USDT is accepted in our trades. This data type is written like this to accomodate for later needs)
    // second Currency key is base currency, which can be anything
    QHash<Currency, QHash<Currency, MarketEvaluation> > evaluations;
    QHash<Currency, QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QSet<Currency> > > > allMarketsCategorizedAndSorted;

    // key: base currency, value: quote currencies
    // the only use for this is filling spotInvestableMarkets with tradeable quote currencies upon un-saturating a currency
    QHash<Currency, QSet<Currency> > baseCurrencyToTradeableQuotes;
    // key: base currency
    // value: different quote currencies used to invest
    QHash<Currency, QSet<Currency> > investedMarkets;
    QHash<Currency, QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QSet<Currency> > > > investedMarketsCategorizedAndSorted;
    QHash<Currency, QSet<Currency> > investableMarkets;
    QHash<Currency, QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QSet<Currency> > > > investableMarketsCategorizedAndSorted;
    // markets that have hit their limit of investing are listed here
    // saturation only occurs when trying to invest and hitting limit (or seeing that the limit is already reached via external tampering with account).
    // saturation can only be lifted when amount held of that asset is updated and checked against limit. and individual orders relating and contributing to that asset's balance lift their pending and blocked status
    QSet<Currency> saturatedMarkets;
    void checkSwitchOpportunitiesAsHigh(const Currency &basisQuoteCurrency, const Currency &changedBaseCurrency, const MarketEvaluation &newEvaluation);
    void checkSwitchOpportunitiesAsLow(const Currency &basisQuoteCurrency, const Currency &changedBaseCurrency, const MarketEvaluation &newEvaluation);
    void investInMarket(const Currency &quoteCurrency, const Currency &baseCurrency);
    void pullOutFromMarket(const Currency &quoteCurrency, const Currency &baseCurrency);
};

#endif // SPOTMARKETMANAGER_H
