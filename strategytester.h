#ifndef STRATEGYTESTER_H
#define STRATEGYTESTER_H

#include <QObject>
#include <QQmlEngine>
#include <QVariant>
#include <QTimer>

#include "manager.h"

class StrategyTester : public QObject
{
    Q_OBJECT
    QML_ELEMENT
public:
    explicit StrategyTester(QObject *parent = nullptr);

    // set strategy to be simulated
    void setBroker(BrokerType::BrokerTypeEnum broker);
    void setEnvironment(BrokerEnvironment::BrokerEnvironmentEnum environment);
    void setMarket(MarketType::MarketTypeEnum market);
    void setTradingPair(QString baseCurrencyNameString, QString quoteCurrencyNameString);
    // TODO: simulate trades either by 1m candles or close price of each candle. feed price first and then feed candle
    // TODO: use strategy type to determine required candle timeframes and calculate their working candle count per timeframe
    Q_INVOKABLE void setStrategy(QVariant strategy);
    // setup simulation parameters, regardless of the selected strategy
    Q_INVOKABLE void setSimulationStartTime(QVariant startTime);
    Q_INVOKABLE void setSimulationEndTime(QVariant endTime);
    // simulation controls
    Q_INVOKABLE void setSimulationNextStopTime(QVariant nextStopTime);
    Q_INVOKABLE void startSimulation();
    Q_INVOKABLE void runToNextStop();
    Q_INVOKABLE void advanceByCandles(int count);
    // TODO: reset everything and set varaibles to their initial values, and remove strategy sptr
    Q_INVOKABLE void endSimulation();

signals:
    void simulationFinished();

private:
    QHash<BrokerType::BrokerTypeEnum, QSharedPointer<IBroker> > brokers;
    void initializeBrokers();
    struct CandleBank {
        // TODO: copy from observer implementation. should be qobject-driven and emit fetch signal, then tester should send the actual request
        QScopedPointer<QTimer> fetchTimer {new QTimer};
        QMap<QDateTime, CandleData> candles;
        quint32 m_totalWorkingCandleCount;
    };
    QHash<Timeframe::TimeframeEnum, CandleBank> bankedCandles;
    quint32 m_batchFetchCandleCount {1000};
};

#endif // STRATEGYTESTER_H
