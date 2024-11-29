#ifndef ENGULFINGCANDLESTICKAMODULE_H
#define ENGULFINGCANDLESTICKAMODULE_H

#include "ICandleStickaModule.h"

class EngulfingCandleStickaModule : public ICandleStickaModule
{
public:
    EngulfingCandleStickaModule();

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

#endif // ENGULFINGCANDLESTICKAMODULE_H
