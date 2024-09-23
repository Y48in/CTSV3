#ifndef SPOTMARKETMANAGER_H
#define SPOTMARKETMANAGER_H

#include <QObject>
#include <QSharedPointer>
#include <QSet>
#include <QMapIterator>

#include "TradingPair.h"
#include "MarketEvaluation.h"
#include "spotbalancemanager.h"
#include "StrategyType.h"
#include "profitplan.h"

class SpotMarketManager : public QObject
{
    Q_OBJECT
public:
    explicit SpotMarketManager(SpotBalanceManager &balanceManager, QObject *parent = nullptr);

    void setPriceTracker(QSharedPointer<PriceTracker> priceTracker);

    double switchThreshold() const;
    void setSwitchThreshold(double newSwitchThreshold);

    void onMarketPairEvaluationSet(StrategyType::StrategyTypeEnum strategyType, TradingPair pair, QSharedPointer<ProfitPlan> profitPlan);
    void onBalanceAvailableChanged(Currency changedCurrency, double newQuantity);
    void onPriceAdded(const TradingPair &pair);

signals:
    void createMarketBuyOrder(TradingPair pair, double quoteQuantity);
    void createMarketSellOrder(TradingPair pair, double baseQuantity);

private:
    QSharedPointer<PriceTracker> m_priceTracker;
    SpotBalanceManager &m_balanceManager;
    Currency m_referenceCurrency {CurrencyName::USDT};
    double microBalanceRegulatorCoefficient {0.9};
    // amount of difference in profitability, normalized to the lower profitability. when the normalized difference exceeds this amount, we will pull out from the lower market and invest in the higher market (switch)
    // e.g.: 0.2 equals 20% difference
    double m_switchThreshold {0.2};
    // we only evaluate market conditions if the quote currency is a stablecoin. right now we only use USDT, but it can be anything as long as it is a stablecoin
    // Currency m_referenceCurrency {CurrencyName::USDT};
    QHash<Currency, QSharedPointer<ProfitPlan> > profitPlans;
    QMap<quint32, QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QSet<Currency> > > > investableMarketsCategorizedAndSorted;
    QMap<quint32, QHash<MarketStatus::MarketStatusEnum, QMap<ReliableDouble, QSet<Currency> > > > notInvestableMarketsCategorizedAndSorted;

    inline bool attemptInvestment(const QSet<Currency> &baseCurrencies, const Currency &quoteCurrency, double &quoteQuantity);
    // TODO: fill this
    QHash<Currency, QSet<Currency> > quoteToTradeableBases;
};

#endif // SPOTMARKETMANAGER_H
