#ifndef IWAVESTRATEGY_H
#define IWAVESTRATEGY_H

#include "ITradeModule.h"
#include "MarketStatus.h"

struct WaveStrategyReport
{
    MarketStatus::MarketStatusEnum marketStatus;
    OrderSide::OrderSideEnum direction; // whether the price is moving up (buy) or down (sell)
    quint64 elapsedMS;
    double priceChangePercent; // for example, 0.001 for 0.1% change. this maye be more than the threshold for the wave, and may be a lot more if waves are chained together
    double priceChangeSlope; // equal to priceChangePercent/elapsedMS. provided for optimization later on
};

class IWaveStrategy : public ITradeModule
{
    Q_OBJECT
    Q_INTERFACES(ITradeModule)
public:
    explicit IWaveStrategy(QObject *parent) : ITradeModule{parent} {}
    virtual ~IWaveStrategy(){}
    virtual bool hasActiveWave() = 0;
    virtual WaveStrategyReport waveDetails() = 0;

signals:
    void waveUpdated(WaveStrategyReport wave); // also emitted whenever wave is started
    void waveEnded();
};
Q_DECLARE_INTERFACE(IWaveStrategy, "IWaveStrategy")

#endif // IWAVESTRATEGY_H
