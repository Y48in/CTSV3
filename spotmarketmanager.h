#ifndef SPOTMARKETMANAGER_H
#define SPOTMARKETMANAGER_H

#include <QObject>
#include <QWeakPointer>
#include <QSet>
#include <QMapIterator>

#include "IBroker.h"
#include "TradingPair.h"
#include "MarketEvaluation.h"
#include "spotbalancemanager.h"

class SpotMarketManager : public QObject
{
    Q_OBJECT
public:
    explicit SpotMarketManager(SpotBalanceManager &balanceManager, QObject *parent = nullptr);

    void setBroker(QSharedPointer<IBroker> newBroker);

    double switchThreshold() const;
    void setSwitchThreshold(double newSwitchThreshold);

    void onMarketPairEvaluationSet(TradingPair pair, MarketEvaluation evaluation);
    void onBalanceAvailableChanged(Currency changedCurrency, double newQuantity);
    void onPriceAdded(TradingPair pair);

signals:
    void createMarketBuyOrder(TradingPair pair, double quoteQuantity);
    void createMarketSellOrder(TradingPair pair, double baseQuantity);

private:
    SpotBalanceManager &m_balanceManager;
    QWeakPointer<IBroker> m_broker;
    Currency m_referenceCurrency {CurrencyName::USDT};
    double microBalanceRegulatorCoefficient {0.9};
    // amount of difference in profitability, normalized to the lower profitability. when the normalized difference exceeds this amount, we will pull out from the lower market and invest in the higher market (switch)
    // e.g.: 0.2 equals 20% difference
    double m_switchThreshold {0.2};
    // we only evaluate market conditions if the quote currency is a stablecoin. right now we only use USDT, but it can be anything as long as it is a stablecoin
    // Currency m_referenceCurrency {CurrencyName::USDT};
    QHash<Currency, MarketEvaluation> evaluations;
    QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QSet<Currency> > > allMarketsCategorizedAndSorted;

    inline void attemptInvestment(const QSet<Currency> &baseCurrencies, const Currency &quoteCurrency, double &quoteQuantity);
    // TODO: fill this
    QHash<Currency, QSet<Currency> > quoteToTradeableBases;
};

#endif // SPOTMARKETMANAGER_H
