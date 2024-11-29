#ifndef MARUBOZUCANDLESTICKAMODULE_H
#define MARUBOZUCANDLESTICKAMODULE_H

#include "ICandleStickaModule.h"

class MarubozuCandleStickaModule : public ICandleStickaModule
{
public:
    MarubozuCandleStickaModule();

    // ICandleStickaModule interface
public:
    CandleStickaModuleType::CandleStickaModuleTypeEnum moduleType() const;
    void checkPattern(const QMap<QDateTime, CandleData> &candlesToCheck);
    bool isPatternDetected() const;
    OrderSide::OrderSideEnum side() const;
    quint32 minRequiredCandles() const;

private:
    bool m_isDetectedOnLastCandle {false};
    OrderSide::OrderSideEnum m_side;
};

#endif // MARUBOZUCANDLESTICKAMODULE_H
