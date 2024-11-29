#ifndef HAMMERCANDLESTICKAMODULE_H
#define HAMMERCANDLESTICKAMODULE_H

#include "ICandleStickaModule.h"

class HammerCandleStickaModule : public ICandleStickaModule
{
public:
    HammerCandleStickaModule();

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

#endif // HAMMERCANDLESTICKAMODULE_H
