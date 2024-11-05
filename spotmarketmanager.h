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
    // inline void applyPriorityChanges(StrategyType::StrategyTypeEnum strategy, quint32 newPriority);
    void setPriority(StrategyType::StrategyTypeEnum strategy, quint32 newPriority);
    void removePriority(StrategyType::StrategyTypeEnum strategy);

    // useful for when we route a new strategy and no new profitplans are reported by that routed strategy yet and we want the old profitplan to end
    void forceEndLastActiveProfitPlan(StrategyType::StrategyTypeEnum strategyType, TradingPair pair);

public slots:
    void onMarketPairProfitPlanSet(StrategyType::StrategyTypeEnum strategyType, TradingPair pair, QSharedPointer<ProfitPlan> profitPlan);
    void onStrategySubscriptionStatusChanged(StrategyType::StrategyTypeEnum strategyType, TradingPair pair, bool subscribed);
    void onStrategyInitializationStatusChanged(StrategyType::StrategyTypeEnum strategyType, TradingPair pair, bool strategyInitialized);

signals:
    void createMarketBuyOrder(TradingPair pair, double quoteQuantity);
    void createMarketSellOrder(TradingPair pair, double baseQuantity);

private slots:
    void onBalanceAvailableChanged(Currency changedCurrency, double newQuantity);
    void onPriceAdded(const TradingPair &pair);

private:
    Logger *m_logger {Logger::instance()};
    inline void recordLog(const Logger::LogSeverity &severity, const Logger::LogCategory &category, const QString &message) const
    {
        m_logger->recordLog(Logger::LogDetails {"spotMarketManager", severity, category, message});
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
        QMetaObject::Connection finishHandle;
    };
    QHash<Currency, QMap<quint32, QHash<StrategyType::StrategyTypeEnum, QSharedPointer<ProfitPlan> > > > allProfitPlans;
    QHash<Currency, ActiveProfitPlan> activeProfitPlans;
    // non-stablecoin currencies that are invested in but are without an active strategy upon them
    QHash<CoinType::CoinTypeEnum, QSet<Currency> > investedOrphanCurrencies;
    QHash<MarketStatus::MarketStatusEnum, QMap<quint32, QMap<ReliableDouble, QSet<Currency> > > > investedMarketsCategorizedAndSorted;
    QHash<MarketStatus::MarketStatusEnum, QMap<quint32, QMap<ReliableDouble, QSet<Currency> > > > investableMarketsCategorizedAndSorted;

    void handleProfitPlanInvestOpportunityOpenChanged(const Currency &baseCurrency, StrategyType::StrategyTypeEnum strategyType, QWeakPointer<ProfitPlan> profitPlanWeakPtr, bool newInvestOpportunityOpen);
    void handleProfitPlanProfitabilityIndexChanged(const Currency &baseCurrency, StrategyType::StrategyTypeEnum strategyType, QWeakPointer<ProfitPlan> profitPlanWeakPtr, ReliableDouble oldProfitabilityIndex, ReliableDouble newProfitabilityIndex);
    void handleProfitPlanFinished(const Currency &baseCurrency, StrategyType::StrategyTypeEnum strategyType, QWeakPointer<ProfitPlan> profitPlanWeakPtr);
    void handlePullOutSignal(Currency baseCurrency, double availableAssetBalanceRateToSell);
    void connectSignalsAndReturnHandles(const Currency &baseCurrency, StrategyType::StrategyTypeEnum strategyType, QSharedPointer<ProfitPlan> profitPlan, QList<QMetaObject::Connection> &connectionHandles);
    inline void checkAndFillActivePlan(const Currency &baseCurrency, const StrategyType::StrategyTypeEnum &strategyType, const QSharedPointer<ProfitPlan> &profitPlan);
    inline bool attemptInvestment(const QSet<Currency> &baseCurrencies, const Currency &quoteCurrency, double &quoteQuantity);
    inline void attemptGlobalInvestment(StrategyType::StrategyTypeEnum strategyType, bool investOpportunityOpen, Currency baseCurrency, double rateToUse);
    bool switchToNextAvailableStrategyUponFinish {false};

    bool ignoreMinisculeAssetBalances {true};
    double minisculeAssetBalanceValueThreshold {1.0};

    QHash<Currency, QSet<StrategyType::StrategyTypeEnum> > subscribedStrategiesPerBaseCurrency;
    QHash<StrategyType::StrategyTypeEnum, QSet<Currency> > initializedBaseCurrencies;
};

#endif // SPOTMARKETMANAGER_H
