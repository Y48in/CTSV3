#ifndef MORNINGSTARCANDLESTICKAMODULE_H
#define MORNINGSTARCANDLESTICKAMODULE_H

#include "ICandleStickaModule.h"

class MorningStarCandleStickaModule : public ICandleStickaModule
{
public:
    MorningStarCandleStickaModule();

    // ICandleStickaModule interface
public:
    CandleStickaModuleType::CandleStickaModuleTypeEnum moduleType() const;
    void checkPattern(const QMap<QDateTime, CandleData> &candlesToCheck);
    bool isPatternDetected() const;
    OrderSide::OrderSideEnum side() const;
    quint32 minRequiredCandles() const;

private:
    bool m_isDetectedOnLastCandle {false};
    OrderSide::OrderSideEnum m_side {OrderSide::Buy};
};

#endif // MORNINGSTARCANDLESTICKAMODULE_H
