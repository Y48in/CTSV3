#ifndef SPOTMARKETMANAGER_H
#define SPOTMARKETMANAGER_H

#include <QObject>
#include <QMetaObject>
#include <QSharedPointer>
#include <QSet>
#include <QMapIterator>

#include "TradingPair.h"
#include "spotbalancemanager.h"
#include "StrategyType.h"
#include "profitplan.h"

class SpotMarketManager : public QObject
{
    Q_OBJECT
public:
    explicit SpotMarketManager(SpotBalanceManager &balanceManager, QObject *parent = nullptr);

    void setPriceTracker(QSharedPointer<PriceTracker> priceTracker);

    void setPriority(StrategyType::StrategyTypeEnum strategy, quint32 priority);

    void onMarketPairEvaluationSet(StrategyType::StrategyTypeEnum strategyType, TradingPair pair, QSharedPointer<ProfitPlan> profitPlan);
    void onBalanceAvailableChanged(Currency changedCurrency, double newQuantity);
    void onPriceAdded(const TradingPair &pair);

signals:
    void createMarketBuyOrder(TradingPair pair, double quoteQuantity);
    void createMarketSellOrder(TradingPair pair, double baseQuantity);

private slots:

private:
    QSharedPointer<PriceTracker> m_priceTracker;
    SpotBalanceManager &m_balanceManager;
    Currency m_referenceCurrency {CurrencyName::USDT};
    double microBalanceRegulatorCoefficient {0.9};

    quint32 lowestPriority {1};
    QHash<StrategyType::StrategyTypeEnum, quint32> strategyPriorities;
    QMap<quint32, QSet<StrategyType::StrategyTypeEnum> > strategyPrioritiesReverse;
    struct ConnectedProfitPlan
    {
        QSharedPointer<ProfitPlan> profitPlan;
        QList<QMetaObject::Connection> connectionHandles;
    };
    QHash<Currency, QHash<StrategyType::StrategyTypeEnum, ConnectedProfitPlan> > allProfitPlans;
    QHash<Currency, StrategyType::StrategyTypeEnum> activeProfitPlans;
    QHash<MarketStatus::MarketStatusEnum, QMap<quint32, QMap<ReliableDouble, QSet<Currency> > > > investedMarketsCategorizedAndSorted;
    QHash<MarketStatus::MarketStatusEnum, QMap<quint32, QMap<ReliableDouble, QSet<Currency> > > > investableMarketsCategorizedAndSorted;

    inline bool attemptInvestment(const QSet<Currency> &baseCurrencies, const Currency &quoteCurrency, double &quoteQuantity);
    // TODO: fill this
    QHash<Currency, QSet<Currency> > quoteToTradeableBases;
};

#endif // SPOTMARKETMANAGER_H
