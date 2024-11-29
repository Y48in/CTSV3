#ifndef HARAMICROSSCANDLESTICKAMODULE_H
#define HARAMICROSSCANDLESTICKAMODULE_H

#include "ICandleStickaModule.h"

class HaramiCrossCandleStickaModule : public ICandleStickaModule
{
public:
    HaramiCrossCandleStickaModule();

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

#endif // HARAMICROSSCANDLESTICKAMODULE_H
