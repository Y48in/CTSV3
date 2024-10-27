#ifndef SPOTMARKETMANAGER_H
#define SPOTMARKETMANAGER_H

#include <QObject>
#include <QMetaObject>
#include <QSharedPointer>
#include <QWeakPointer>
#include <QSet>
#include <QMapIterator>

#include "logger.h"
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

    // priority set function. upon setting new priority, aside from updating strategyPriorities and strategyPrioritiesReverse, update lowestPriority and investedMarketsCategorizedAndSorted and investableMarketsCategorizedAndSorted and allProfitPlans
    inline void applyPriorityChanges(StrategyType::StrategyTypeEnum strategy, quint32 newPriority);
    void setPriority(StrategyType::StrategyTypeEnum strategy, quint32 newPriority);
    void removePriority(StrategyType::StrategyTypeEnum strategy);

    void onMarketPairProfitPlanSet(StrategyType::StrategyTypeEnum strategyType, TradingPair pair, QSharedPointer<ProfitPlan> profitPlan);
    void onBalanceAvailableChanged(Currency changedCurrency, double newQuantity);
    void onPriceAdded(const TradingPair &pair);

signals:
    void createMarketBuyOrder(TradingPair pair, double quoteQuantity);
    void createMarketSellOrder(TradingPair pair, double baseQuantity);

private slots:

private:
    inline void recordLog(const Logger::LogSeverity &severity, const Logger::LogCategory &category, const QString &message) const
    {
        Logger::recordLog(Logger::LogDetails {"spotMarketManager", severity, category, message});
    }
    QSharedPointer<PriceTracker> m_priceTracker;
    SpotBalanceManager &m_balanceManager;
    Currency m_referenceCurrency {CurrencyName::USDT};
    // this effectively limits martingle strategy steps. for example a value of 0.9 will limit martingle steps to 10% of total
    double microBalanceRegulatorCoefficient {0.9};

    inline quint32 getCurrentStrategyPriority(StrategyType::StrategyTypeEnum strategy);
    QHash<StrategyType::StrategyTypeEnum, quint32> strategyPriorities;
    QMap<quint32, QSet<StrategyType::StrategyTypeEnum> > strategyPrioritiesReverse;
    struct ActiveProfitPlan
    {
        StrategyType::StrategyTypeEnum strategy;
        QList<QMetaObject::Connection> connectionHandles;
    };
    QHash<Currency, QMap<quint32, QHash<StrategyType::StrategyTypeEnum, QSharedPointer<ProfitPlan> > > > allProfitPlans;
    QHash<Currency, ActiveProfitPlan> activeProfitPlans;
    // non-stablecoin currencies that are invested in but are without an active strategy upon them
    QHash<CoinType::CoinTypeEnum, QSet<Currency> > investedOrphanCurrencies;
    QHash<MarketStatus::MarketStatusEnum, QMap<quint32, QMap<ReliableDouble, QSet<Currency> > > > investedMarketsCategorizedAndSorted;
    QHash<MarketStatus::MarketStatusEnum, QMap<quint32, QMap<ReliableDouble, QSet<Currency> > > > investableMarketsCategorizedAndSorted;

    void connectSignalsAndReturnHandles(const Currency &baseCurrency, StrategyType::StrategyTypeEnum strategyType, QSharedPointer<ProfitPlan> profitPlan, QList<QMetaObject::Connection> &connectionHandles);
    inline void checkAndFillActivePlan(const Currency &baseCurrency, const StrategyType::StrategyTypeEnum &strategyType, const QSharedPointer<ProfitPlan> &profitPlan);
    inline bool attemptInvestment(const QSet<Currency> &baseCurrencies, const Currency &quoteCurrency, double &quoteQuantity);
    inline void attemptGlobalInvestment(StrategyType::StrategyTypeEnum strategyType, bool investOpportunityOpen, Currency baseCurrency, double rateToUse);
    bool switchToNextAvailableStrategyUponFinish {false};

    bool ignoreMinisculeAssetBalances {true};
    double minisculeAssetBalanceValueThreshold {1.0};
};

#endif // SPOTMARKETMANAGER_H
