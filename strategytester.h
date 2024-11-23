#ifndef STRATEGYTESTER_H
#define STRATEGYTESTER_H

#include <QObject>
#include <QQmlEngine>
#include <QVariant>
#include <QTimer>

#include "manager.h"
#include "planexecutiondetails.h"

class StrategyTester : public QObject, public ICandleHistoryDigest
{
    Q_OBJECT
    QML_SINGLETON
    QML_ELEMENT
public:
    explicit StrategyTester(QObject *parent = nullptr);
    void candleHistoryDataReceived(CandleID candleID, QMap<QDateTime, CandleData> data);

    // TODO: simulate trades either by 1m candles or close price of each candle. feed price first and then feed candle
    // setup simulation parameters, regardless of the selected strategy
    Q_INVOKABLE void startBankingCandles();
    Q_INVOKABLE void stopBankingCandles();
    // // simulation controls
    Q_INVOKABLE void startSimulation();
    Q_INVOKABLE void runToNextStop();
    Q_INVOKABLE void advanceByOneSmallestCandle();
    // // TODO: reset everything and set varaibles to their initial values, and remove strategy sptr
    // Q_INVOKABLE void endSimulation();

    BrokerType::BrokerTypeEnum broker() const;
    void setBroker(const BrokerType::BrokerTypeEnum &newBroker);

    BrokerEnvironment::BrokerEnvironmentEnum environment() const;
    void setEnvironment(const BrokerEnvironment::BrokerEnvironmentEnum &newEnvironment);

    MarketType::MarketTypeEnum market() const;
    void setMarket(const MarketType::MarketTypeEnum &newMarket);

    QVariant pair() const;
    void setPair(const QVariant &newPairVar);

    StrategyType::StrategyTypeEnum strategy() const;
    // void resetStrategy();
    void setStrategy(const StrategyType::StrategyTypeEnum &newStrategy);

    QDateTime simulationEarliestTime() const;
    void setSimulationEarliestTime(const QDateTime &newSimulationEarliestTime);

    QDateTime simulationEndTime() const;
    void setSimulationEndTime(const QDateTime &newSimulationEndTime);

    QDateTime simulationStartTime() const;
    void setSimulationStartTime(const QDateTime &newSimulationStartTime);

    QDateTime simulationNextStopTime() const;
    void setSimulationNextStopTime(const QDateTime &newSimulationNextStopTime);

    bool strategyInitialized() const;
    void setStrategyInitialized(bool newStrategyInitialized);

    qreal exchangeFeePercentPerTrade() const;
    void setExchangeFeePercentPerTrade(qreal newExchangeFeePercentPerTrade);

    QDateTime currentSimulationTime() const;
    void setCurrentSimulationTime(const QDateTime &newCurrentSimulationTime);

    qreal currentWalletFreeQuoteQuantity() const;
    void setCurrentWalletFreeQuoteQuantity(qreal newCurrentWalletFreeQuoteQuantity);

    Q_PROPERTY(BrokerType::BrokerTypeEnum broker READ broker WRITE setBroker NOTIFY brokerChanged FINAL)
    Q_PROPERTY(BrokerEnvironment::BrokerEnvironmentEnum environment READ environment WRITE setEnvironment NOTIFY environmentChanged FINAL)
    Q_PROPERTY(MarketType::MarketTypeEnum market READ market WRITE setMarket NOTIFY marketChanged FINAL)
    Q_PROPERTY(QVariant pair READ pair WRITE setPair NOTIFY pairChanged FINAL)
    Q_PROPERTY(StrategyType::StrategyTypeEnum strategy READ strategy WRITE setStrategy/* RESET resetStrategy*/ NOTIFY strategyChanged FINAL)
    Q_PROPERTY(QDateTime simulationEarliestTime READ simulationEarliestTime WRITE setSimulationEarliestTime NOTIFY simulationEarliestTimeChanged FINAL)
    Q_PROPERTY(QDateTime simulationEndTime READ simulationEndTime WRITE setSimulationEndTime NOTIFY simulationEndTimeChanged FINAL)
    Q_PROPERTY(QDateTime simulationStartTime READ simulationStartTime WRITE setSimulationStartTime NOTIFY simulationStartTimeChanged FINAL)
    Q_PROPERTY(QDateTime simulationNextStopTime READ simulationNextStopTime WRITE setSimulationNextStopTime NOTIFY simulationNextStopTimeChanged FINAL)
    Q_PROPERTY(bool strategyInitialized READ strategyInitialized NOTIFY strategyInitializedChanged FINAL)
    Q_PROPERTY(qreal exchangeFeePercentPerTrade READ exchangeFeePercentPerTrade WRITE setExchangeFeePercentPerTrade NOTIFY exchangeFeePercentPerTradeChanged FINAL)
    Q_PROPERTY(QDateTime currentSimulationTime READ currentSimulationTime WRITE setCurrentSimulationTime NOTIFY currentSimulationTimeChanged FINAL)
    Q_PROPERTY(qreal currentWalletFreeQuoteQuantity READ currentWalletFreeQuoteQuantity WRITE setCurrentWalletFreeQuoteQuantity NOTIFY currentWalletFreeQuoteQuantityChanged FINAL)

signals:
    void brokerChanged();
    void environmentChanged();
    void marketChanged();
    void pairChanged();
    void strategyChanged();
    void simulationEarliestTimeChanged();
    void simulationEndTimeChanged();

    void bankingCandlesFinished();

    void simulationStartTimeChanged();
    void simulationNextStopTimeChanged();
    void strategyInitializedChanged();

    void exchangeFeePercentPerTradeChanged();
    void currentSimulationTimeChanged();
    void currentWalletFreeQuoteQuantityChanged();

    void simulationFinished();

private slots:
    void requestMissingCandleData(Timeframe::TimeframeEnum timeframe);
    // void handleInvestSignal(double investableBalanceRateToUse);
    // void handlePullOutSignal(double availableAssetBalanceRateToSell);
    void handlePlanFinished();

private:
    QHash<BrokerType::BrokerTypeEnum, QSharedPointer<IBroker> > brokers;
    void initializeBrokers();
    BrokerType::BrokerTypeEnum m_broker;
    BrokerEnvironment::BrokerEnvironmentEnum m_environment;
    MarketType::MarketTypeEnum m_market;
    TradingPair m_pair;
    StrategyType::StrategyTypeEnum m_strategy;
    QScopedPointer<StrategyModuleBase> m_strategyModule;
    struct CandleBank {
        // TODO: copy from observer implementation. should be qobject-driven and emit fetch signal, then tester should send the actual request
        QSharedPointer<QTimer> fetchTimer {new QTimer};
        QMap<QDateTime, CandleData> candles;
        QDateTime fetchTime;
        bool isInitialized {false};
        QMap<QDateTime, CandleData>::const_iterator currentIterator;
    };
    QMap<Timeframe::TimeframeEnum, CandleBank> bankedCandles;
    QDateTime m_simulationEarliestTime;
    QDateTime m_simulationEndTime;
    QSet<Timeframe::TimeframeEnum> timeframesRequiringCompletion;
    QDateTime m_simulationStartTime;
    QDateTime m_simulationNextStopTime;
    QSharedPointer<QDateTime> m_currentSimulationTime {new QDateTime};
    bool m_strategyInitialized {false};
    QSharedPointer<ProfitPlan> activeProfitPlan;
    qreal m_exchangeFeePercentPerTrade {0.001};
    qreal m_currentWalletFreeQuoteQuantity {1.00};
    // QSharedPointer<PlanExecutionDetails> activePlanExecutionDetails;

    // QDateTime m_currentCandleOpenTime;
    // CandleData m_currentCandleData;
    // Timeframe::TimeframeEnum m_currentCandleTimeframe;

    // QList<QSharedPointer<PlanExecutionDetails> > executedPlans;
    QTimer candleAdvanceTimer {this};
};

#endif // STRATEGYTESTER_H
